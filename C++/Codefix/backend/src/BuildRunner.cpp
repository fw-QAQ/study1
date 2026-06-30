#include "codefix/BuildRunner.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <sys/wait.h>
#endif

namespace codefix {

namespace {

constexpr int kDefaultTimeoutSeconds = 60;

struct CommandResult {
    std::string command_text;
    int exit_code = -1;
    bool timed_out = false;
};

// shell_quote 负责把单个命令参数安全地渲染给 shell。
// 当前 MVP 仍用 system 执行命令，集中处理转义可以减少路径中空格、中文或单引号导致的命令拼接问题。
std::string shell_quote(const std::string& value) {
    std::string quoted = "'";
    for (const char ch : value) {
        if (ch == '\'') {
            quoted += "'\\''";
        } else {
            quoted.push_back(ch);
        }
    }
    quoted.push_back('\'');
    return quoted;
}

// render_command 把参数数组渲染成可记录、可执行的命令文本。
// BuildRunner 内部只接受拆分后的参数列表，是为了避免业务代码直接拼接整条 shell 命令。
std::string render_command(const std::vector<std::string>& args) {
    std::ostringstream command;
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (i > 0) {
            command << ' ';
        }
        command << shell_quote(args[i]);
    }
    return command.str();
}

// run_shell_command 封装 system 调用并返回真实进程退出码。
// 先集中在这里，是为了后续替换成 fork/exec、进程池或 Docker 沙箱时不用改业务流程。
int run_shell_command(const std::string& command) {
    const int status = std::system(command.c_str());
#if defined(__unix__) || defined(__APPLE__)
    // system 返回的是 wait status，不是直接的进程退出码。
    // 转换后报告里的 exit code 才和用户在终端看到的命令结果一致。
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
#endif
    return status;
}

// is_allowed_command 是 BuildRunner 的命令白名单。
// 当前只允许 cmake 和 g++，因为这两类命令覆盖 MVP 的标准构建和兜底构建路径。
bool is_allowed_command(const std::vector<std::string>& args) {
    if (args.empty()) {
        return false;
    }
    return args.front() == "cmake" || args.front() == "g++";
}

// command_available 用来探测 VM 或部署环境是否安装了指定工具。
// MVP 阶段允许降级到 g++ 直编，所以这里先判断能力，再决定构建路径。
bool command_available(const std::string& command) {
    // 远端开发机可能还没装完整工具链。这里做能力检测，让 MVP 可以给出
    // 可解释的降级行为，而不是在第一个缺失命令处直接中断。
    return run_shell_command("command -v " + shell_quote(command) + " > /dev/null 2>&1") == 0;
}

// collect_sources 为没有 CMake 的最小项目收集 C/C++ 源文件。
// 它是演示兜底方案，不承担复杂工程解析；复杂项目仍应该走 CMake 或后续更严格的构建适配器。
std::vector<std::filesystem::path> collect_sources(const std::filesystem::path& source_dir) {
    // g++ fallback 只用于开发机缺少 CMake 时保住演示闭环。
    // 它不追求覆盖复杂工程，只收集常见源文件后做一次直接编译。
    std::vector<std::filesystem::path> sources;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(source_dir)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        const auto ext = entry.path().extension().string();
        if (ext == ".c" || ext == ".cc" || ext == ".cpp" || ext == ".cxx") {
            sources.push_back(entry.path());
        }
    }
    return sources;
}

// run_whitelisted_command 是所有外部构建命令的统一出口。
// 它负责白名单检查、日志头、stdout/stderr 捕获和超时包装，让调用方只关心“执行哪个工具”。
CommandResult run_whitelisted_command(const std::vector<std::string>& args,
                                      const std::filesystem::path& log_path,
                                      int timeout_seconds) {
    CommandResult result;
    result.command_text = render_command(args);

    {
        std::ofstream log(log_path);
        log << "$ " << result.command_text << '\n';
        log << "timeout_seconds=" << timeout_seconds << "\n\n";
    }

    if (!is_allowed_command(args)) {
        std::ofstream log(log_path, std::ios::app);
        log << "command rejected by BuildRunner whitelist\n";
        result.exit_code = 126;
        return result;
    }

    const auto redirected_log = shell_quote(log_path.string());
#if defined(__unix__) || defined(__APPLE__)
    const auto timeout_command = "timeout " + std::to_string(timeout_seconds) + "s " +
                                 result.command_text + " >> " + redirected_log + " 2>&1";
    result.exit_code = run_shell_command(timeout_command);
    result.timed_out = result.exit_code == 124;
#else
    const auto command = result.command_text + " >> " + redirected_log + " 2>&1";
    result.exit_code = run_shell_command(command);
    result.timed_out = false;
#endif
    return result;
}

} // namespace

// run 在 project_workspace 下创建 build/logs，并执行 configure/build 两阶段构建。
// 把构建产物和用户源码目录隔离开，是为了方便任务归档、清理和未来沙箱化。
BuildResult BuildRunner::run(const std::filesystem::path& source_dir,
                             const std::filesystem::path& project_workspace) const {
    BuildResult result;
    result.timeout_seconds = kDefaultTimeoutSeconds;

    // 被诊断项目的构建产物、日志和报告全部写进独立 workspace。
    // 这样不会污染用户上传的 source 目录，也为后续 Docker 挂载和任务清理
    // 留出了清晰边界。
    const auto build_dir = project_workspace / "build";
    const auto log_dir = project_workspace / "logs";
    std::filesystem::create_directories(build_dir);
    std::filesystem::create_directories(log_dir);

    result.configure_log_path = (log_dir / "cmake-configure.log").string();
    result.build_log_path = (log_dir / "cmake-build.log").string();

    if (!command_available("cmake")) {
        result.builder = "g++";
        {
            // 即使降级，也要在 configure 日志中写明原因。
            // 报告读者可以知道这次不是标准 CMake 构建，避免误判验证结果。
            std::ofstream configure_log(result.configure_log_path);
            configure_log << "cmake was not found. Falling back to direct g++ compilation for the MVP loop.\n";
        }

        const auto sources = collect_sources(source_dir);
        std::vector<std::string> compile = {"g++", "-std=c++17"};
        const auto include_dir = source_dir / "include";
        if (std::filesystem::exists(include_dir)) {
            compile.push_back("-I");
            compile.push_back(include_dir.string());
        }
        for (const auto& source : sources) {
            compile.push_back(source.string());
        }
        compile.push_back("-o");
        compile.push_back((build_dir / "fallback_app").string());

        result.configure_exit_code = 0;
        const auto compile_result = run_whitelisted_command(
            compile,
            result.build_log_path,
            result.timeout_seconds);
        result.build_command = compile_result.command_text;
        result.build_exit_code = compile_result.exit_code;
        result.build_timed_out = compile_result.timed_out;
        result.success = result.build_exit_code == 0;
        return result;
    }

    result.builder = "cmake";

    // 标准路径：先 configure，再 build。分两段保存日志，是为了区分
    // CMake 配置错误和 C++ 编译/链接错误，它们的修复方向完全不同。
    const auto configure_result = run_whitelisted_command(
        {"cmake", "-S", source_dir.string(), "-B", build_dir.string()},
        result.configure_log_path,
        result.timeout_seconds);
    result.configure_command = configure_result.command_text;
    result.configure_exit_code = configure_result.exit_code;
    result.configure_timed_out = configure_result.timed_out;
    if (result.configure_exit_code != 0) {
        result.success = false;
        return result;
    }

    const auto build_result = run_whitelisted_command(
        {"cmake", "--build", build_dir.string()},
        result.build_log_path,
        result.timeout_seconds);
    result.build_command = build_result.command_text;
    result.build_exit_code = build_result.exit_code;
    result.build_timed_out = build_result.timed_out;
    result.success = result.build_exit_code == 0;
    return result;
}

} // namespace codefix

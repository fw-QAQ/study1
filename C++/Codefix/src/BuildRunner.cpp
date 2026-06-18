#include "codefix/BuildRunner.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

#if defined(__unix__) || defined(__APPLE__)
#include <sys/wait.h>
#endif

namespace codefix {

namespace {

std::string quote(const std::filesystem::path& path) {
    // 命令行路径统一加引号，避免项目目录中出现空格或中文路径时直接失败。
    // MVP 仍使用 system，是为了减少依赖；后续沙箱化时应替换为更可控的进程 API。
    return "'" + path.string() + "'";
}

int run_command(const std::string& command) {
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

bool command_available(const std::string& command) {
    // 远端开发机可能还没装完整工具链。这里做能力检测，让 MVP 可以给出
    // 可解释的降级行为，而不是在第一个缺失命令处直接中断。
    return run_command("command -v " + command + " > /dev/null 2>&1") == 0;
}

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

} // namespace

BuildResult BuildRunner::run(const std::filesystem::path& source_dir,
                             const std::filesystem::path& project_workspace) const {
    BuildResult result;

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
        {
            // 即使降级，也要在 configure 日志中写明原因。
            // 报告读者可以知道这次不是标准 CMake 构建，避免误判验证结果。
            std::ofstream configure_log(result.configure_log_path);
            configure_log << "cmake was not found. Falling back to direct g++ compilation for the MVP loop.\n";
        }

        const auto sources = collect_sources(source_dir);
        std::ostringstream compile;
        compile << "g++ -std=c++17";
        const auto include_dir = source_dir / "include";
        if (std::filesystem::exists(include_dir)) {
            compile << " -I " << quote(include_dir);
        }
        for (const auto& source : sources) {
            compile << " " << quote(source);
        }
        compile << " -o " << quote(build_dir / "fallback_app")
                << " > " << quote(result.build_log_path) << " 2>&1";

        result.configure_exit_code = 0;
        result.build_exit_code = run_command(compile.str());
        result.success = result.build_exit_code == 0;
        return result;
    }

    // 标准路径：先 configure，再 build。分两段保存日志，是为了区分
    // CMake 配置错误和 C++ 编译/链接错误，它们的修复方向完全不同。
    const auto configure = "cmake -S " + quote(source_dir) + " -B " + quote(build_dir) +
                           " > " + quote(result.configure_log_path) + " 2>&1";
    result.configure_exit_code = run_command(configure);
    if (result.configure_exit_code != 0) {
        result.success = false;
        return result;
    }

    const auto build = "cmake --build " + quote(build_dir) +
                       " > " + quote(result.build_log_path) + " 2>&1";
    result.build_exit_code = run_command(build);
    result.success = result.build_exit_code == 0;
    return result;
}

} // namespace codefix

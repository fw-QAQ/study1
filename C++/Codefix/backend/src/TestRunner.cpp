#include "codefix/TestRunner.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <regex>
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
};

// shell_quote 负责把命令参数安全渲染给 shell。
// TestRunner 需要记录可复现命令，同时处理路径空格；集中转义可以减少命令拼接风险。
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

// render_command 把参数数组转成日志里可见的命令文本。
// 运行器内部只接受拆分后的参数，是为了让 configure、build、ctest 都走同一套命令记录方式。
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

// run_shell_command 封装 system 并返回真实进程退出码。
// 这和 BuildRunner 保持同一层抽象，后续替换为 fork/exec 或容器执行时可以一起收敛。
int run_shell_command(const std::string& command) {
    const int status = std::system(command.c_str());
#if defined(__unix__) || defined(__APPLE__)
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
#endif
    return status;
}

// run_logged_command 执行外部测试命令并保存日志。
// TestRunner 的三段命令都需要日志证据，所以这里统一写入命令头、超时时间和 stdout/stderr。
CommandResult run_logged_command(const std::vector<std::string>& args,
                                 const std::filesystem::path& log_path,
                                 int timeout_seconds) {
    CommandResult result;
    result.command_text = render_command(args);

    {
        std::ofstream log(log_path);
        log << "$ " << result.command_text << '\n';
        log << "timeout_seconds=" << timeout_seconds << "\n\n";
    }

    const auto redirected_log = shell_quote(log_path.string());
#if defined(__unix__) || defined(__APPLE__)
    const auto command = "timeout " + std::to_string(timeout_seconds) + "s " +
                         result.command_text + " >> " + redirected_log + " 2>&1";
#else
    const auto command = result.command_text + " >> " + redirected_log + " 2>&1";
#endif
    result.exit_code = run_shell_command(command);
    return result;
}

// parse_ctest_summary 从 CTest 输出中提取总数、通过数和失败数。
// 运行器只解析稳定摘要行，避免把每个测试框架的详细输出都耦合进 MVP。
void parse_ctest_summary(const std::filesystem::path& ctest_log_path, TestRunResult& result) {
    std::ifstream input(ctest_log_path);
    if (!input) {
        return;
    }

    std::ostringstream buffer;
    buffer << input.rdbuf();
    const auto content = buffer.str();
    const std::regex summary_pattern(R"((\d+)% tests passed, (\d+) tests failed out of (\d+))");
    std::smatch match;
    if (!std::regex_search(content, match, summary_pattern)) {
        return;
    }

    result.failed_tests = std::stoi(match[2].str());
    result.total_tests = std::stoi(match[3].str());
    result.passed_tests = result.total_tests - result.failed_tests;
}

} // namespace

// run 在独立目录中构建并执行生成测试工程。
// 测试构建产物和日志都放在 project_workspace 下，是为了和源码、普通构建日志分开归档，便于后续报告展示。
TestRunResult TestRunner::run(const std::filesystem::path& test_project_dir,
                              const std::filesystem::path& project_workspace) const {
    TestRunResult result;
    const auto test_build_dir = project_workspace / "test-build";
    const auto test_log_dir = project_workspace / "test-logs";
    std::filesystem::create_directories(test_build_dir);
    std::filesystem::create_directories(test_log_dir);

    result.configure_log_path = (test_log_dir / "test-cmake-configure.log").string();
    result.build_log_path = (test_log_dir / "test-cmake-build.log").string();
    result.ctest_log_path = (test_log_dir / "ctest.log").string();

    const auto configure_result = run_logged_command(
        {"cmake", "-S", test_project_dir.string(), "-B", test_build_dir.string()},
        result.configure_log_path,
        kDefaultTimeoutSeconds);
    result.configure_command = configure_result.command_text;
    result.configure_exit_code = configure_result.exit_code;
    if (result.configure_exit_code != 0) {
        return result;
    }

    const auto build_result = run_logged_command(
        {"cmake", "--build", test_build_dir.string()},
        result.build_log_path,
        kDefaultTimeoutSeconds);
    result.build_command = build_result.command_text;
    result.build_exit_code = build_result.exit_code;
    if (result.build_exit_code != 0) {
        return result;
    }

    const auto ctest_result = run_logged_command(
        {"ctest", "--test-dir", test_build_dir.string(), "--output-on-failure"},
        result.ctest_log_path,
        kDefaultTimeoutSeconds);
    result.ctest_command = ctest_result.command_text;
    result.ctest_exit_code = ctest_result.exit_code;
    parse_ctest_summary(result.ctest_log_path, result);
    result.success = result.ctest_exit_code == 0 && result.total_tests > 0 && result.failed_tests == 0;
    return result;
}

} // namespace codefix

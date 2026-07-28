#include "codefix/BuildRunner.h"
#include "codefix/CodeContextReader.h"
#include "codefix/DiagnosisService.h"
#include "codefix/FileManager.h"
#include "codefix/LogParser.h"
#include "codefix/ProjectScanner.h"
#include "codefix/AgentService.h"
#include "codefix/ReportGenerator.h"
#include "codefix/TestGenerator.h"
#include "codefix/TestRunner.h"
#include "codefix/Version.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

// print_usage 只负责 CLI 帮助文本。
// 把它从 main 中拿出来，是为了让 main 更聚焦在命令分发和业务服务调用。
void print_usage(const char* program) {
    std::cerr << "Usage:\n"
              << "  " << program << " health\n"
              << "  " << program << " scan <source_dir>\n"
              << "  " << program << " build <source_dir> <project_workspace>\n"
              << "  " << program << " parse-log <log_path>\n"
              << "  " << program << " context <source_dir> <file> <line> [radius]\n"
              << "  " << program << " diagnose-error <error_type> [message]\n"
              << "  " << program << " report-demo <project_workspace>\n"
              << "  " << program << " generate-tests <source_dir> <project_workspace>\n"
              << "  " << program << " run-tests <test_project_dir> <project_workspace>\n"
              << "  " << program << " test-flow <source_dir> <project_workspace>\n"
              << "  " << program << " workspace <project_id> [workspace_root]\n"
              << "  " << program << " import-source <project_id> <source_dir> [workspace_root]\n"
              << "  " << program << " path-check <relative_path>\n"
              << "  " << program << " run <source_dir> <project_workspace>\n\n"
              << "Example:\n"
              << "  " << program << " health\n"
              << "  " << program << " scan sample_project\n"
              << "  " << program << " build sample_project workspace/projects/sample_001\n"
              << "  " << program << " parse-log workspace/projects/sample_001/logs/cmake-build.log\n"
              << "  " << program << " context sample_project src/main.cpp 9 2\n"
              << "  " << program << " diagnose-error syntax_error \"expected ';' before 'return'\"\n"
              << "  " << program << " report-demo workspace/projects/report_demo\n"
              << "  " << program << " generate-tests sample_project_ok workspace/projects/test_001\n"
              << "  " << program << " run-tests workspace/projects/test_001/generated-tests workspace/projects/test_001\n"
              << "  " << program << " test-flow sample_project_ok workspace/projects/test_001\n"
              << "  " << program << " workspace sample_001 workspace/projects\n"
              << "  " << program << " import-source sample_001 sample_project workspace/projects\n"
              << "  " << program << " path-check src/main.cpp\n"
              << "  " << program << " run sample_project workspace/projects/sample_001\n";
}

// print_list 用稳定的文本格式输出扫描列表。
// 这个格式既方便人阅读，也方便 CTest 用正则断言扫描器是否识别到了关键文件。
void print_list(const std::string& name, const std::vector<std::string>& values) {
    std::cout << name << "=[";
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) {
            std::cout << ",";
        }
        std::cout << values[i];
    }
    std::cout << "]\n";
}

// print_build_result 用稳定键值格式输出 BuildRunner 的结果。
// 这个输出既能给人看，也能让 CTest 针对 success、exit_code 和日志路径做轻量断言。
void print_build_result(const codefix::BuildResult& build) {
    std::cout << "builder=" << build.builder << '\n';
    std::cout << "timeout_seconds=" << build.timeout_seconds << '\n';
    std::cout << "configure_command=" << build.configure_command << '\n';
    std::cout << "build_command=" << build.build_command << '\n';
    std::cout << "configure_exit_code=" << build.configure_exit_code << '\n';
    std::cout << "build_exit_code=" << build.build_exit_code << '\n';
    std::cout << "configure_timed_out=" << (build.configure_timed_out ? "true" : "false") << '\n';
    std::cout << "build_timed_out=" << (build.build_timed_out ? "true" : "false") << '\n';
    std::cout << "success=" << (build.success ? "true" : "false") << '\n';
    std::cout << "configure_log=" << build.configure_log_path << '\n';
    std::cout << "build_log=" << build.build_log_path << '\n';
}

// print_parse_result 用稳定键值格式输出 LogParser 的结构化结果。
// 这样第 6 阶段可以独立验证日志解析器，而不必每次先运行完整构建。
void print_parse_result(const std::vector<codefix::BuildError>& errors) {
    std::cout << "error_count=" << errors.size() << '\n';
    for (std::size_t i = 0; i < errors.size(); ++i) {
        const auto& error = errors[i];
        std::cout << "error." << i << ".file=" << error.file << '\n';
        std::cout << "error." << i << ".line=" << error.line << '\n';
        std::cout << "error." << i << ".column=" << error.column << '\n';
        std::cout << "error." << i << ".level=" << error.level << '\n';
        std::cout << "error." << i << ".type=" << error.error_type << '\n';
        std::cout << "error." << i << ".message=" << error.message << '\n';
    }
}

// print_context_result 用稳定键值格式输出源码上下文读取结果。
// 第 7 阶段需要独立验证“正常读取”和“越界拒绝”，所以 CLI 不直接输出 Markdown。
void print_context_result(const codefix::CodeContext& context) {
    const bool has_content = !context.content.empty();
    std::cout << "has_content=" << (has_content ? "true" : "false") << '\n';
    std::cout << "file=" << context.file << '\n';
    std::cout << "start_line=" << context.start_line << '\n';
    std::cout << "end_line=" << context.end_line << '\n';
    if (has_content) {
        std::cout << "content_begin\n";
        std::cout << context.content;
        std::cout << "content_end\n";
    }
}

// print_diagnosis_result 用稳定键值格式输出 AgentService 的诊断结果。
// 这个入口用于第 8 阶段验证规则诊断，不依赖真实构建日志或报告生成。
void print_diagnosis_result(const codefix::Diagnosis& diagnosis) {
    std::cout << "reason=" << diagnosis.error_reason << '\n';
    std::cout << "impact=" << diagnosis.impact << '\n';
    std::cout << "fix_suggestion=" << diagnosis.fix_suggestion << '\n';
    std::cout << "suggested_code=" << diagnosis.suggested_code << '\n';
    std::cout << "test_suggestion=" << diagnosis.test_suggestion << '\n';
    std::cout << "confidence=" << diagnosis.confidence << '\n';
}

// print_test_generation_result 用稳定文本格式输出 TestGenerator 结果。
// 这样第十阶段可以单独验证“测试是否生成”，而不用同时依赖 CMake 编译和 CTest 执行。
void print_test_generation_result(const codefix::TestGenerationResult& generation) {
    std::cout << "test_generation_success=" << (generation.success ? "true" : "false") << '\n';
    std::cout << "test_project_dir=" << generation.test_project_dir << '\n';
    std::cout << "test_source=" << generation.test_source_path << '\n';
    std::cout << "test_cmake=" << generation.cmake_lists_path << '\n';
    std::cout << "test_message=" << generation.message << '\n';
    std::cout << "generated_function_count=" << generation.generated_functions.size() << '\n';
    for (std::size_t i = 0; i < generation.generated_functions.size(); ++i) {
        std::cout << "generated_function." << i << '=' << generation.generated_functions[i] << '\n';
    }
}

// print_test_run_result 用稳定文本格式输出 TestRunner 结果。
// 它保留 configure/build/ctest 三段证据，方便区分是测试工程生成问题、编译问题还是断言失败。
void print_test_run_result(const codefix::TestRunResult& run) {
    std::cout << "test_success=" << (run.success ? "true" : "false") << '\n';
    std::cout << "test_configure_exit_code=" << run.configure_exit_code << '\n';
    std::cout << "test_build_exit_code=" << run.build_exit_code << '\n';
    std::cout << "ctest_exit_code=" << run.ctest_exit_code << '\n';
    std::cout << "total_tests=" << run.total_tests << '\n';
    std::cout << "passed_tests=" << run.passed_tests << '\n';
    std::cout << "failed_tests=" << run.failed_tests << '\n';
    std::cout << "test_configure_log=" << run.configure_log_path << '\n';
    std::cout << "test_build_log=" << run.build_log_path << '\n';
    std::cout << "ctest_log=" << run.ctest_log_path << '\n';
}

// file_contains_text 是 report-demo 的轻量自检工具。
// 报告生成后立即检查关键章节，可以让 CTest 覆盖 ReportGenerator 的模板结构。
bool file_contains_text(const std::filesystem::path& path, const std::string& needle) {
    std::ifstream input(path);
    if (!input) {
        return false;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str().find(needle) != std::string::npos;
}

// make_demo_report 只为 ReportGenerator 生成一份固定样例报告。
// 它不执行构建，目的是让第 9 阶段可以独立验证报告模板和章节结构。
std::filesystem::path make_demo_report(const std::filesystem::path& project_workspace) {
    codefix::ProjectScan scan;
    scan.project_type = "cmake";
    scan.source_files = 1;
    scan.header_files = 1;
    scan.has_cmake = true;
    scan.has_main = true;
    scan.build_files = {"CMakeLists.txt"};
    scan.source_paths = {"src/main.cpp"};
    scan.header_paths = {"include/calculator.h"};
    scan.main_files = {"src/main.cpp"};

    codefix::BuildResult build;
    build.builder = "cmake";
    build.timeout_seconds = 60;
    build.configure_command = "'cmake' '-S' 'source' '-B' 'build'";
    build.build_command = "'cmake' '--build' 'build'";
    build.configure_exit_code = 0;
    build.build_exit_code = 2;
    build.success = false;
    build.configure_log_path = (project_workspace / "logs" / "cmake-configure.log").string();
    build.build_log_path = (project_workspace / "logs" / "cmake-build.log").string();

    codefix::BuildError error;
    error.file = "src/main.cpp";
    error.line = 9;
    error.column = 54;
    error.level = "error";
    error.error_type = "syntax_error";
    error.message = "expected ';' before 'return'";
    error.raw_snippet = "src/main.cpp:9:54: error: expected ';' before 'return'";

    codefix::CodeContext context;
    context.file = "src/main.cpp";
    context.start_line = 8;
    context.end_line = 10;
    context.content = "   8 | // demo\n   9 | std::cout << value\n  10 | return 0;\n";

    codefix::Diagnosis diagnosis;
    diagnosis.error_reason = "The compiler found invalid C/C++ syntax near the reported line.";
    diagnosis.impact = "The translation unit cannot be compiled, so the build stops before linking.";
    diagnosis.fix_suggestion = "Check the previous and current line for missing semicolons.";
    diagnosis.suggested_code = "Add ';' at the end of the statement.";
    diagnosis.test_suggestion = "Rebuild after the fix.";
    diagnosis.confidence = "high";

    const codefix::ReportGenerator report_generator;
    return report_generator.generate(project_workspace, scan, build, {error}, {context}, {diagnosis});
}

} // namespace

// main 是当前 MVP 的命令行入口。
// 它只处理参数、路径和退出码，真正的诊断流程交给 DiagnosisService，保证以后接 HTTP API 时不用复制业务逻辑。
int main(int argc, char** argv) {
    // health 是服务层的最小冒烟入口。后续接入 HTTP 框架时，可以把相同
    // 信息暴露为 GET /health，而无需依赖诊断任务或外部 C++ 项目。
    if (argc == 2 && std::string(argv[1]) == "health") {
        std::cout << "{\"status\":\"ok\",\"service\":\"codefix_mvp\",\"version\":\""
                  << codefix::kVersion << "\"}\n";
        return 0;
    }

    // scan 命令把 ProjectScanner 的结构化结果直接暴露出来。
    // 这样第 4 阶段可以独立验证扫描器，不必每次都跑完整构建诊断链路。
    if (argc == 3 && std::string(argv[1]) == "scan") {
        const std::filesystem::path source_dir = std::filesystem::absolute(argv[2]);
        if (!std::filesystem::exists(source_dir)) {
            std::cerr << "source_dir does not exist: " << source_dir << '\n';
            return 2;
        }

        const codefix::ProjectScanner scanner;
        const auto scan = scanner.scan(source_dir);
        std::cout << "project_type=" << scan.project_type << '\n';
        std::cout << "source_files=" << scan.source_files << '\n';
        std::cout << "header_files=" << scan.header_files << '\n';
        std::cout << "has_cmake=" << (scan.has_cmake ? "true" : "false") << '\n';
        std::cout << "has_makefile=" << (scan.has_makefile ? "true" : "false") << '\n';
        std::cout << "has_main=" << (scan.has_main ? "true" : "false") << '\n';
        std::cout << "has_tests=" << (scan.has_tests ? "true" : "false") << '\n';
        print_list("build_files", scan.build_files);
        print_list("source_paths", scan.source_paths);
        print_list("header_paths", scan.header_paths);
        print_list("main_files", scan.main_files);
        print_list("test_dirs", scan.test_dirs);
        return 0;
    }

    // build 命令只运行 BuildRunner，不做日志解析、诊断或报告生成。
    // 这样第 5 阶段可以独立验证构建命令边界和日志捕获，不必依赖完整诊断链路。
    if (argc == 4 && std::string(argv[1]) == "build") {
        const std::filesystem::path source_dir = std::filesystem::absolute(argv[2]);
        const std::filesystem::path project_workspace = std::filesystem::absolute(argv[3]);

        if (!std::filesystem::exists(source_dir)) {
            std::cerr << "source_dir does not exist: " << source_dir << '\n';
            return 2;
        }

        std::filesystem::create_directories(project_workspace);
        const codefix::BuildRunner build_runner;
        const auto build = build_runner.run(source_dir, project_workspace);
        print_build_result(build);
        return build.success ? 0 : 1;
    }

    // parse-log 命令只运行 LogParser。
    // 它把第 6 阶段的日志解析能力从完整诊断链路中拆出来，方便用 fixture 做快速回归测试。
    if (argc == 3 && std::string(argv[1]) == "parse-log") {
        const std::filesystem::path log_path = std::filesystem::absolute(argv[2]);
        if (!std::filesystem::exists(log_path)) {
            std::cerr << "log_path does not exist: " << log_path << '\n';
            return 2;
        }

        const codefix::LogParser log_parser;
        const auto errors = log_parser.parse(log_path);
        print_parse_result(errors);
        return errors.empty() ? 1 : 0;
    }

    // context 命令只运行 CodeContextReader。
    // 它用于验证错误文件路径是否被限制在 source_dir 内，以及行号窗口是否按 radius 截取。
    if ((argc == 5 || argc == 6) && std::string(argv[1]) == "context") {
        const std::filesystem::path source_dir = std::filesystem::absolute(argv[2]);
        if (!std::filesystem::exists(source_dir)) {
            std::cerr << "source_dir does not exist: " << source_dir << '\n';
            return 2;
        }

        codefix::BuildError error;
        error.file = argv[3];
        error.line = std::stoi(argv[4]);
        const int radius = argc == 6 ? std::stoi(argv[5]) : 8;

        const codefix::CodeContextReader context_reader;
        const auto context = context_reader.read(source_dir, error, radius);
        print_context_result(context);
        return context.content.empty() ? 1 : 0;
    }

    // diagnose-error 命令只运行 AgentService。
    // 它让第 8 阶段可以独立验证本地规则诊断，未来接入 AI Adapter 时也能保留同一输出契约。
    if ((argc == 3 || argc == 4) && std::string(argv[1]) == "diagnose-error") {
        codefix::BuildError error;
        error.error_type = argv[2];
        error.message = argc == 4 ? argv[3] : argv[2];

        codefix::ProjectScan scan;
        scan.has_cmake = true;
        scan.project_type = "cmake";

        const codefix::AgentService agent_service;
        const auto diagnosis = agent_service.diagnose(scan, error, {});
        print_diagnosis_result(diagnosis);
        return diagnosis.confidence == "low" ? 1 : 0;
    }

    // report-demo 命令只运行 ReportGenerator。
    // 它用固定数据生成报告并检查关键章节，保证报告模板改动可以被 CTest 捕获。
    if (argc == 3 && std::string(argv[1]) == "report-demo") {
        const std::filesystem::path project_workspace = std::filesystem::absolute(argv[2]);
        const auto report_path = make_demo_report(project_workspace);
        const bool ok = file_contains_text(report_path, "## Task Summary") &&
                        file_contains_text(report_path, "## Build Evidence") &&
                        file_contains_text(report_path, "## Error Index") &&
                        file_contains_text(report_path, "## Recommended Next Steps");
        std::cout << "report=" << report_path.string() << '\n';
        std::cout << "report_sections=" << (ok ? "ok" : "missing") << '\n';
        return ok ? 0 : 1;
    }

    // generate-tests 命令只运行 TestGenerator。
    // 它把测试工程生成从测试执行中拆出来，便于第十阶段单独观察函数识别、测试源码和 CMakeLists 生成是否正确。
    if (argc == 4 && std::string(argv[1]) == "generate-tests") {
        const std::filesystem::path source_dir = std::filesystem::absolute(argv[2]);
        const std::filesystem::path project_workspace = std::filesystem::absolute(argv[3]);
        const codefix::TestGenerator test_generator;
        const auto generation = test_generator.generate(source_dir, project_workspace);
        print_test_generation_result(generation);
        return generation.success ? 0 : 1;
    }

    // run-tests 命令只运行 TestRunner。
    // 这个入口让已有测试工程可以重复执行，后续前端也能把“重新运行测试”做成独立动作。
    if (argc == 4 && std::string(argv[1]) == "run-tests") {
        const std::filesystem::path test_project_dir = std::filesystem::absolute(argv[2]);
        const std::filesystem::path project_workspace = std::filesystem::absolute(argv[3]);
        const codefix::TestRunner test_runner;
        const auto run = test_runner.run(test_project_dir, project_workspace);
        print_test_run_result(run);
        return run.success ? 0 : 1;
    }

    // test-flow 命令串联 TestGenerator 和 TestRunner。
    // 它是第十阶段的最小端到端闭环：从源码生成测试，再编译运行测试，并输出 CTest 解析结果。
    if (argc == 4 && std::string(argv[1]) == "test-flow") {
        const std::filesystem::path source_dir = std::filesystem::absolute(argv[2]);
        const std::filesystem::path project_workspace = std::filesystem::absolute(argv[3]);
        const codefix::TestGenerator test_generator;
        const auto generation = test_generator.generate(source_dir, project_workspace);
        print_test_generation_result(generation);
        if (!generation.success) {
            return 1;
        }

        const codefix::TestRunner test_runner;
        const auto run = test_runner.run(generation.test_project_dir, project_workspace);
        print_test_run_result(run);
        return run.success ? 0 : 1;
    }

    // workspace 命令验证 FileManager 的目录约定。
    // 未来 Web 上传接口会先创建同样的目录，再把解压后的源码放入 source。
    if ((argc == 3 || argc == 4) && std::string(argv[1]) == "workspace") {
        const std::filesystem::path workspace_root =
            argc == 4 ? std::filesystem::path(argv[3]) : std::filesystem::path("workspace/projects");
        const codefix::FileManager file_manager(std::filesystem::absolute(workspace_root));
        const auto layout = file_manager.prepare_project(argv[2]);

        std::cout << "project_root=" << layout.project_root.string() << '\n';
        std::cout << "source_dir=" << layout.source_dir.string() << '\n';
        std::cout << "build_dir=" << layout.build_dir.string() << '\n';
        std::cout << "log_dir=" << layout.log_dir.string() << '\n';
        std::cout << "report_dir=" << layout.report_dir.string() << '\n';
        return 0;
    }

    // import-source 命令模拟 Web 上传后的“源码落入 workspace/source”步骤。
    // 它让文件管理阶段形成可验证闭环：先准备目录，再把源码安全复制进去，后续诊断直接读取 source。
    if ((argc == 4 || argc == 5) && std::string(argv[1]) == "import-source") {
        const std::filesystem::path workspace_root =
            argc == 5 ? std::filesystem::path(argv[4]) : std::filesystem::path("workspace/projects");
        const codefix::FileManager file_manager(std::filesystem::absolute(workspace_root));
        const auto layout = file_manager.import_source_tree(std::filesystem::absolute(argv[3]), argv[2]);

        std::cout << "project_root=" << layout.project_root.string() << '\n';
        std::cout << "source_dir=" << layout.source_dir.string() << '\n';
        return 0;
    }

    // path-check 是 zip/upload 安全规则的最小冒烟入口。
    // 它让 CTest 可以直接覆盖“正常相对路径通过、../ 路径被拒绝”这条安全边界。
    if (argc == 3 && std::string(argv[1]) == "path-check") {
        const codefix::FileManager file_manager;
        const bool safe = file_manager.is_safe_relative_path(argv[2]);
        std::cout << "safe=" << (safe ? "true" : "false") << '\n';
        return safe ? 0 : 1;
    }

    if (argc != 4 || std::string(argv[1]) != "run") {
        print_usage(argv[0]);
        return 2;
    }

    // 统一转成绝对路径，避免构建日志中出现相对路径后，CodeContextReader
    // 在不同工作目录下找不到源码。诊断系统最怕“日志能解析但源码读不到”。
    const std::filesystem::path source_dir = std::filesystem::absolute(argv[2]);
    const std::filesystem::path project_workspace = std::filesystem::absolute(argv[3]);

    if (!std::filesystem::exists(source_dir)) {
        std::cerr << "source_dir does not exist: " << source_dir << '\n';
        return 2;
    }

    std::filesystem::create_directories(project_workspace);

    // main 只处理命令行协议。完整诊断编排交给 DiagnosisService，使未来的
    // HTTP API、后台 Worker 和 CLI 都能复用同一个业务入口。
    const codefix::DiagnosisService diagnosis_service;
    const auto result = diagnosis_service.run(
        source_dir,
        project_workspace,
        [](int current, int total, const std::string& message) {
            std::cout << '[' << current << '/' << total << "] " << message << '\n';
        });

    std::cout << "build_success=" << (result.build.success ? "true" : "false") << '\n';
    std::cout << "builder=" << result.build.builder << '\n';
    std::cout << "build_exit_code=" << result.build.build_exit_code << '\n';
    std::cout << "build_timed_out=" << (result.build.build_timed_out ? "true" : "false") << '\n';
    std::cout << "parsed_errors=" << result.errors.size() << '\n';
    std::cout << "report=" << result.report_path.string() << '\n';

    // 保持和真实构建语义一致：被诊断项目构建失败时，MVP 命令也返回失败。
    // 调用方仍可通过 stdout 中的 report 路径找到诊断报告。
    return result.build.success ? 0 : 1;
}

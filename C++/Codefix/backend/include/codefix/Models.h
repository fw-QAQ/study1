#pragma once

#include <string>
#include <vector>

namespace codefix {

// 这些结构体是 MVP 阶段的“模块间契约”。
//
// 先用普通 struct 而不是数据库实体或复杂类，是为了让闭环尽快跑通：
// 扫描、构建、解析、诊断和报告之间只传递明确的数据，不把各模块绑死在
// SQLite、HTTP API 或某个前端展示格式上。后续接入数据库时，这些字段也
// 可以直接映射到 project_scans、tasks、build_errors、diagnoses 等表。
struct ProjectScan {
    std::string project_type = "unknown";
    int source_files = 0;
    int header_files = 0;
    bool has_cmake = false;
    bool has_makefile = false;
    bool has_main = false;
    bool has_tests = false;
    // 下面这些列表让扫描结果可追溯：报告和前端不只看到数量，还能展示具体文件。
    // 保留相对路径，是为了避免把不同机器上的绝对路径暴露到 API 或 Markdown 报告里。
    std::vector<std::string> build_files;
    std::vector<std::string> source_paths;
    std::vector<std::string> header_paths;
    std::vector<std::string> main_files;
    std::vector<std::string> test_dirs;
};

// BuildResult 同时保留退出码和日志路径。
// 原因是诊断系统不能只知道“失败了”：退出码用于判断任务状态，日志路径
// 用于后续 LogParser、报告生成和问题复盘。比赛材料也需要证明错误来自
// 真实构建过程，而不是手写示例。
struct BuildResult {
    std::string configure_log_path;
    std::string build_log_path;
    std::string configure_command;
    std::string build_command;
    std::string builder = "unknown";
    int configure_exit_code = -1;
    int build_exit_code = -1;
    int timeout_seconds = 60;
    bool configure_timed_out = false;
    bool build_timed_out = false;
    bool success = false;
};

// BuildError 是从原始构建日志中提取出的结构化错误。
// raw_snippet 必须保留，因为分类规则可能不完整；当自动解析不够准确时，
// 报告仍能展示原始证据，AI 诊断模块也可以基于原文重新判断。
struct BuildError {
    std::string file;
    int line = 0;
    int column = 0;
    std::string level;
    std::string error_type;
    std::string message;
    std::string raw_snippet;
};

// CodeContext 只保存错误附近的有限行数，而不是整份源码。
// 这样做既能让诊断具备上下文，又避免把大型工程或无关代码全部塞进报告、
// Prompt 或前端响应里。
struct CodeContext {
    std::string file;
    int start_line = 0;
    int end_line = 0;
    std::string content;
};

// Diagnosis 的字段刻意拆成 reason、impact、fix 和 test suggestion。
// 这让报告不仅说明“怎么改”，还说明“为什么错、影响什么、如何验证”，
// 符合项目要解决的工程诊断闭环，而不是只做一次性代码问答。
struct Diagnosis {
    std::string error_reason;
    std::string impact;
    std::string fix_suggestion;
    std::string suggested_code;
    std::string test_suggestion;
    std::string confidence = "medium";
};

// TestGenerationResult 记录一次自动生成测试工程的结果。
// 第十阶段把“生成测试”和“运行测试”拆开，是为了让报告和前端以后能分别说明：
// 是没有找到可测试函数、测试工程生成失败，还是测试工程生成后执行失败。
struct TestGenerationResult {
    std::string test_project_dir;
    std::string test_source_path;
    std::string cmake_lists_path;
    std::vector<std::string> generated_functions;
    std::string message;
    bool success = false;
};

// TestRunResult 保存测试工程的配置、编译和 CTest 执行证据。
// 它延续 BuildResult 的设计，把命令、退出码、日志路径和解析后的测试数量都保存下来，
// 这样第十阶段不仅能知道“测没测过”，还能复盘测试到底在哪一步失败。
struct TestRunResult {
    std::string configure_log_path;
    std::string build_log_path;
    std::string ctest_log_path;
    std::string configure_command;
    std::string build_command;
    std::string ctest_command;
    int configure_exit_code = -1;
    int build_exit_code = -1;
    int ctest_exit_code = -1;
    int total_tests = 0;
    int passed_tests = 0;
    int failed_tests = 0;
    bool success = false;
};

} // namespace codefix

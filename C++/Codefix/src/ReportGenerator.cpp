#include "codefix/ReportGenerator.h"

#include <fstream>

namespace codefix {

std::filesystem::path ReportGenerator::generate(const std::filesystem::path& project_workspace,
                                                const ProjectScan& scan,
                                                const BuildResult& build,
                                                const std::vector<BuildError>& errors,
                                                const std::vector<CodeContext>& contexts,
                                                const std::vector<Diagnosis>& diagnoses) const {
    // 报告也写入独立 workspace，和 build/logs 并列保存。
    // 这让一次诊断任务的输入、日志、结构化结果和输出报告可以被整体归档。
    const auto report_dir = project_workspace / "reports";
    std::filesystem::create_directories(report_dir);
    const auto report_path = report_dir / "diagnosis.md";

    std::ofstream out(report_path);
    // Markdown 是 MVP 的最低摩擦输出格式。
    // 后续前端可以直接渲染它，也可以由 ReportGenerator 扩展生成 HTML。
    out << "# CodeFix-Agent MVP Diagnosis Report\n\n";

    out << "## Project Scan\n\n";
    out << "- project_type: " << scan.project_type << '\n';
    out << "- source_files: " << scan.source_files << '\n';
    out << "- header_files: " << scan.header_files << '\n';
    out << "- has_cmake: " << (scan.has_cmake ? "true" : "false") << '\n';
    out << "- has_makefile: " << (scan.has_makefile ? "true" : "false") << '\n';
    out << "- has_main: " << (scan.has_main ? "true" : "false") << '\n';
    out << "- has_tests: " << (scan.has_tests ? "true" : "false") << "\n\n";

    out << "## Build Result\n\n";
    out << "- configure_exit_code: " << build.configure_exit_code << '\n';
    out << "- build_exit_code: " << build.build_exit_code << '\n';
    out << "- success: " << (build.success ? "true" : "false") << '\n';
    out << "- configure_log: " << build.configure_log_path << '\n';
    out << "- build_log: " << build.build_log_path << "\n\n";

    out << "## Errors\n\n";
    if (errors.empty()) {
        out << "No compiler errors were parsed.\n\n";
    }

    for (std::size_t i = 0; i < errors.size(); ++i) {
        const auto& error = errors[i];
        out << "### Error " << (i + 1) << "\n\n";
        out << "- file: " << error.file << '\n';
        out << "- line: " << error.line << '\n';
        out << "- column: " << error.column << '\n';
        out << "- level: " << error.level << '\n';
        out << "- type: " << error.error_type << '\n';
        out << "- message: " << error.message << "\n\n";
        out << "Raw snippet:\n\n```text\n" << error.raw_snippet << "\n```\n\n";

        if (i < contexts.size() && !contexts[i].content.empty()) {
            // 上下文不是必有字段：CMake 配置错误可能没有源码位置。
            // 条件输出可以避免报告出现空代码块，同时保留同一个模板。
            out << "Code context:\n\n```cpp\n" << contexts[i].content << "```\n\n";
        }

        if (i < diagnoses.size()) {
            const auto& diagnosis = diagnoses[i];
            out << "Diagnosis:\n\n";
            out << "- reason: " << diagnosis.error_reason << '\n';
            out << "- impact: " << diagnosis.impact << '\n';
            out << "- fix_suggestion: " << diagnosis.fix_suggestion << '\n';
            out << "- suggested_code: " << diagnosis.suggested_code << '\n';
            out << "- test_suggestion: " << diagnosis.test_suggestion << '\n';
            out << "- confidence: " << diagnosis.confidence << "\n\n";
        }
    }

    return report_path;
}

} // namespace codefix

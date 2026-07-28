#include "codefix/ReportGenerator.h"
#include "codefix/Version.h"

#include <fstream>
#include <string>

namespace codefix {

namespace {

// bool_text 统一布尔值在 Markdown 中的展示。
// 报告里所有 true/false 都保持小写，方便后续前端或脚本做简单解析。
std::string bool_text(bool value) {
    return value ? "true" : "false";
}

// write_list 用统一格式输出 ProjectScan 中的文件列表。
// 报告里保留列表，可以让读者直接确认扫描器看到了哪些文件，而不只看到数量。
void write_list(std::ofstream& out, const std::string& title, const std::vector<std::string>& values) {
    out << "- " << title << ":\n";
    if (values.empty()) {
        out << "  - <none>\n";
        return;
    }
    for (const auto& value : values) {
        out << "  - " << value << '\n';
    }
}

// write_table_of_contents 输出固定目录。
// Markdown 报告会越来越长，目录可以让评审者快速跳到构建证据、错误索引或诊断详情。
void write_table_of_contents(std::ofstream& out) {
    out << "## Table Of Contents\n\n";
    out << "- [Task Summary](#task-summary)\n";
    out << "- [Project Scan](#project-scan)\n";
    out << "- [Build Evidence](#build-evidence)\n";
    out << "- [Error Index](#error-index)\n";
    out << "- [Error Details](#error-details)\n";
    out << "- [Recommended Next Steps](#recommended-next-steps)\n\n";
}

// write_error_index 输出一屏可扫的错误摘要。
// 详细源码上下文仍放在 Error Details，中间索引用于快速判断错误数量、类型和置信度。
void write_error_index(std::ofstream& out,
                       const std::vector<BuildError>& errors,
                       const std::vector<Diagnosis>& diagnoses) {
    out << "## Error Index\n\n";
    if (errors.empty()) {
        out << "No parsed build errors.\n\n";
        return;
    }

    out << "| # | Type | Location | Confidence | Message |\n";
    out << "|---|------|----------|------------|---------|\n";
    for (std::size_t i = 0; i < errors.size(); ++i) {
        const auto& error = errors[i];
        const auto confidence = i < diagnoses.size() ? diagnoses[i].confidence : "unknown";
        const auto location = error.file.empty()
                                  ? "<none>"
                                  : error.file + ":" + std::to_string(error.line);
        out << "| " << (i + 1)
            << " | " << error.error_type
            << " | " << location
            << " | " << confidence
            << " | " << error.message
            << " |\n";
    }
    out << '\n';
}

// write_next_steps 根据构建结果和解析结果输出报告级建议。
// 它不替代单个错误的诊断，只给阅读报告的人一个下一步操作顺序。
void write_next_steps(std::ofstream& out,
                      const BuildResult& build,
                      const std::vector<BuildError>& errors) {
    out << "## Recommended Next Steps\n\n";
    if (build.success) {
        out << "- Build succeeded. Run tests or add generated tests for changed code.\n";
        out << "- Review the build logs if unexpected warnings appeared.\n";
    } else if (!errors.empty()) {
        out << "- Fix the first high-confidence compiler error before addressing cascading errors.\n";
        out << "- Re-run the build command recorded in Build Evidence after applying the fix.\n";
        out << "- Use the raw log path if the summarized error is not enough.\n";
    } else {
        out << "- Inspect configure/build logs directly because no structured errors were parsed.\n";
        out << "- Add a new LogParser fixture if this is a recurring unparsed format.\n";
    }
    out << '\n';
}

} // namespace

// generate 把一次诊断任务的所有中间结果写成 Markdown。
// 它不重新计算任何结论，只负责把证据链串起来，方便用户、前端和比赛材料共同复用。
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
    out << "## Task Summary\n\n";
    out << "- report_version: " << kVersion << '\n';
    out << "- workspace: " << project_workspace.string() << '\n';
    out << "- build_success: " << bool_text(build.success) << '\n';
    out << "- parsed_errors: " << errors.size() << '\n';
    out << "- diagnoses: " << diagnoses.size() << '\n';
    out << "- primary_log: " << (build.configure_exit_code == 0 ? build.build_log_path : build.configure_log_path) << "\n\n";

    write_table_of_contents(out);

    out << "## Project Scan\n\n";
    out << "- project_type: " << scan.project_type << '\n';
    out << "- source_files: " << scan.source_files << '\n';
    out << "- header_files: " << scan.header_files << '\n';
    out << "- has_cmake: " << bool_text(scan.has_cmake) << '\n';
    out << "- has_makefile: " << bool_text(scan.has_makefile) << '\n';
    out << "- has_main: " << bool_text(scan.has_main) << '\n';
    out << "- has_tests: " << bool_text(scan.has_tests) << '\n';
    write_list(out, "build_files", scan.build_files);
    write_list(out, "source_paths", scan.source_paths);
    write_list(out, "header_paths", scan.header_paths);
    write_list(out, "main_files", scan.main_files);
    write_list(out, "test_dirs", scan.test_dirs);
    out << '\n';

    out << "## Build Evidence\n\n";
    out << "- builder: " << build.builder << '\n';
    out << "- timeout_seconds: " << build.timeout_seconds << '\n';
    out << "- configure_command: " << build.configure_command << '\n';
    out << "- build_command: " << build.build_command << '\n';
    out << "- configure_exit_code: " << build.configure_exit_code << '\n';
    out << "- build_exit_code: " << build.build_exit_code << '\n';
    out << "- configure_timed_out: " << bool_text(build.configure_timed_out) << '\n';
    out << "- build_timed_out: " << bool_text(build.build_timed_out) << '\n';
    out << "- success: " << bool_text(build.success) << '\n';
    out << "- configure_log: " << build.configure_log_path << '\n';
    out << "- build_log: " << build.build_log_path << "\n\n";

    write_error_index(out, errors, diagnoses);

    out << "## Error Details\n\n";
    if (errors.empty()) {
        out << "No compiler errors were parsed.\n\n";
    }

    for (std::size_t i = 0; i < errors.size(); ++i) {
        const auto& error = errors[i];
        out << "### Error " << (i + 1) << ": " << error.error_type << "\n\n";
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

    write_next_steps(out, build, errors);

    return report_path;
}

} // namespace codefix

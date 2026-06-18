#include "codefix/DiagnosisService.h"

#include <filesystem>
#include <iostream>
#include <string>

namespace {

void print_usage(const char* program) {
    std::cerr << "Usage:\n"
              << "  " << program << " health\n"
              << "  " << program << " run <source_dir> <project_workspace>\n\n"
              << "Example:\n"
              << "  " << program << " health\n"
              << "  " << program << " run sample_project workspace/projects/sample_001\n";
}

} // namespace

int main(int argc, char** argv) {
    // health 是服务层的最小冒烟入口。后续接入 HTTP 框架时，可以把相同
    // 信息暴露为 GET /health，而无需依赖诊断任务或外部 C++ 项目。
    if (argc == 2 && std::string(argv[1]) == "health") {
        std::cout << "{\"status\":\"ok\",\"service\":\"codefix_mvp\",\"version\":\"0.2.0\"}\n";
        return 0;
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
    std::cout << "parsed_errors=" << result.errors.size() << '\n';
    std::cout << "report=" << result.report_path.string() << '\n';

    // 保持和真实构建语义一致：被诊断项目构建失败时，MVP 命令也返回失败。
    // 调用方仍可通过 stdout 中的 report 路径找到诊断报告。
    return result.build.success ? 0 : 1;
}

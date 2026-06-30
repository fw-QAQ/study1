#include "codefix/DiagnosisService.h"

#include <utility>

namespace codefix {

namespace {

// notify 是进度回调的小封装。
// 这样 run 的主流程可以保持“先做什么、再做什么”的线性阅读体验，同时允许调用方不传回调。
void notify(const DiagnosisService::ProgressCallback& callback,
            int current,
            int total,
            const std::string& message) {
    if (callback) {
        callback(current, total, message);
    }
}

} // namespace

// run 只负责编排，不把具体扫描、构建、解析规则写在这里。
// 这种设计让每个子模块都可以单独测试和替换，也让服务层成为未来 HTTP API 的稳定业务入口。
DiagnosisRunResult DiagnosisService::run(const std::filesystem::path& source_dir,
                                          const std::filesystem::path& project_workspace,
                                          ProgressCallback on_progress) const {
    DiagnosisRunResult result;

    notify(on_progress, 1, 5, "scanning project");
    result.scan = scanner_.scan(source_dir);

    notify(on_progress, 2, 5, "running cmake build");
    result.build = build_runner_.run(source_dir, project_workspace);

    notify(on_progress, 3, 5, "parsing build log");
    const auto log_path = result.build.configure_exit_code == 0
                              ? result.build.build_log_path
                              : result.build.configure_log_path;
    result.errors = log_parser_.parse(log_path);

    notify(on_progress, 4, 5, "generating diagnoses");
    for (const auto& error : result.errors) {
        auto context = context_reader_.read(source_dir, error);
        auto diagnosis = agent_service_.diagnose(result.scan, error, context);
        result.contexts.push_back(std::move(context));
        result.diagnoses.push_back(std::move(diagnosis));
    }

    notify(on_progress, 5, 5, "writing report");
    result.report_path = report_generator_.generate(
        project_workspace,
        result.scan,
        result.build,
        result.errors,
        result.contexts,
        result.diagnoses);

    return result;
}

} // namespace codefix

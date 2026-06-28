#include "codefix/DiagnosisService.h"

#include <utility>

namespace codefix {

namespace {

void notify(const DiagnosisService::ProgressCallback& callback,
            int current,
            int total,
            const std::string& message) {
    if (callback) {
        callback(current, total, message);
    }
}

} // namespace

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

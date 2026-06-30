#pragma once

#include "codefix/AgentService.h"
#include "codefix/BuildRunner.h"
#include "codefix/CodeContextReader.h"
#include "codefix/LogParser.h"
#include "codefix/ProjectScanner.h"
#include "codefix/ReportGenerator.h"

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace codefix {

// DiagnosisRunResult 是一次完整诊断任务的返回值。
// CLI、未来的 HTTP 控制器和后台任务都只依赖这个服务结果，不需要各自
// 重复调用扫描、构建、解析和报告模块。
struct DiagnosisRunResult {
    ProjectScan scan;
    BuildResult build;
    std::vector<BuildError> errors;
    std::vector<CodeContext> contexts;
    std::vector<Diagnosis> diagnoses;
    std::filesystem::path report_path;
};

class DiagnosisService {
public:
    // ProgressCallback 用来把长任务阶段通知给 CLI 或未来的 HTTP/WebSocket 层。
    // 诊断服务本身不直接打印日志，是为了保持业务层可复用。
    using ProgressCallback = std::function<void(int, int, const std::string&)>;

    // run 是当前后端最核心的编排函数：scan -> build -> parse -> context -> diagnose -> report。
    // 设计成一个服务入口，是为了让 CLI、未来 Web API 和后台任务复用同一条诊断链路，
    // 避免每个入口都手写一遍流程导致行为不一致。
    DiagnosisRunResult run(const std::filesystem::path& source_dir,
                           const std::filesystem::path& project_workspace,
                           ProgressCallback on_progress = {}) const;

private:
    ProjectScanner scanner_;
    BuildRunner build_runner_;
    LogParser log_parser_;
    CodeContextReader context_reader_;
    AgentService agent_service_;
    ReportGenerator report_generator_;
};

} // namespace codefix

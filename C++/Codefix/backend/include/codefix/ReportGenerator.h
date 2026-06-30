#pragma once

#include "codefix/Models.h"

#include <filesystem>
#include <vector>

namespace codefix {

// ReportGenerator 汇总前面所有阶段的证据。
// 第一版选择 Markdown，是因为它方便阅读、提交比赛材料、转 HTML，也便于
// 在没有前端页面时验证后端闭环是否真实跑通。
class ReportGenerator {
public:
    // generate 汇总扫描、构建、错误、上下文和诊断结果，生成一次任务的 Markdown 报告。
    // 它只负责展示层输出，不重新分析错误；这样报告内容可以追溯到前面每个模块的结果。
    std::filesystem::path generate(const std::filesystem::path& project_workspace,
                                   const ProjectScan& scan,
                                   const BuildResult& build,
                                   const std::vector<BuildError>& errors,
                                   const std::vector<CodeContext>& contexts,
                                   const std::vector<Diagnosis>& diagnoses) const;
};

} // namespace codefix

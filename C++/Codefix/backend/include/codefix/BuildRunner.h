#pragma once

#include "codefix/Models.h"

#include <filesystem>

namespace codefix {

// BuildRunner 是和外部工具链交互的边界。
// 把 cmake/g++ 调用集中在这里，是为了以后加入超时、Docker 沙箱、
// 命令白名单和资源限制时，只需要收紧这一层，而不影响扫描、诊断和报告。
class BuildRunner {
public:
    // run 负责在独立 workspace 中执行真实构建，并把退出码和日志路径返回给上层。
    // 构建命令集中在这里，是为了后续统一接入超时、沙箱和命令白名单，而不是让
    // CLI、HTTP 控制器或诊断服务各自直接调用系统命令。
    BuildResult run(const std::filesystem::path& source_dir,
                    const std::filesystem::path& project_workspace) const;
};

} // namespace codefix

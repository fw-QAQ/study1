#pragma once

#include "codefix/Models.h"

#include <filesystem>

namespace codefix {

// BuildRunner 是和外部工具链交互的边界。
// 把 cmake/g++ 调用集中在这里，是为了以后加入超时、Docker 沙箱、
// 命令白名单和资源限制时，只需要收紧这一层，而不影响扫描、诊断和报告。
class BuildRunner {
public:
    BuildResult run(const std::filesystem::path& source_dir,
                    const std::filesystem::path& project_workspace) const;
};

} // namespace codefix

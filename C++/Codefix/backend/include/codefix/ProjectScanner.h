#pragma once

#include "codefix/Models.h"

#include <filesystem>

namespace codefix {

// ProjectScanner 只负责“识别工程形态”，不执行构建。
// 这样后续可以在用户刚上传项目时就快速返回结构摘要，并让 BuildRunner
// 专注于高风险的命令执行逻辑。
class ProjectScanner {
public:
    ProjectScan scan(const std::filesystem::path& source_dir) const;
};

} // namespace codefix

#pragma once

#include "codefix/Models.h"

#include <filesystem>

namespace codefix {

// ProjectScanner 只负责“识别工程形态”，不执行构建。
// 这样后续可以在用户刚上传项目时就快速返回结构摘要，并让 BuildRunner
// 专注于高风险的命令执行逻辑。
class ProjectScanner {
public:
    // scan 负责读取一个源码目录的“工程画像”：构建系统、源码/头文件数量、
    // main 函数和测试目录等。它不做构建，是为了让扫描阶段保持轻量、无副作用，
    // 后续 Web 上传后也能先快速展示项目摘要。
    ProjectScan scan(const std::filesystem::path& source_dir) const;
};

} // namespace codefix

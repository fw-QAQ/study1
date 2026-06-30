#pragma once

#include "codefix/Models.h"

#include <filesystem>

namespace codefix {

// CodeContextReader 根据结构化错误回到源码中截取上下文。
// 这个模块单独存在，是因为“定位错误”与“解释错误”是两件事：前者要求
// 可靠地读文件和控制范围，后者才交给 AgentService。
class CodeContextReader {
public:
    // read 根据 BuildError 中的文件和行号截取附近源码。
    // 单独抽出这个函数，是为了把“安全、稳定地读源码上下文”和“解释错误原因”
    // 分开处理；radius 用来限制上下文长度，避免报告或 Prompt 过大。
    CodeContext read(const std::filesystem::path& source_dir,
                     const BuildError& error,
                     int radius = 8) const;
};

} // namespace codefix

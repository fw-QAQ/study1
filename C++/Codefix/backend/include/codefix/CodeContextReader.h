#pragma once

#include "codefix/Models.h"

#include <filesystem>

namespace codefix {

// CodeContextReader 根据结构化错误回到源码中截取上下文。
// 这个模块单独存在，是因为“定位错误”与“解释错误”是两件事：前者要求
// 可靠地读文件和控制范围，后者才交给 AgentService。
class CodeContextReader {
public:
    CodeContext read(const std::filesystem::path& source_dir,
                     const BuildError& error,
                     int radius = 8) const;
};

} // namespace codefix

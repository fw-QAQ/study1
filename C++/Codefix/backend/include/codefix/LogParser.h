#pragma once

#include "codefix/Models.h"

#include <filesystem>
#include <vector>

namespace codefix {

// LogParser 把不可控的编译器文本日志转换为稳定的数据结构。
// MVP 先覆盖 g++/clang++ 和 CMake 的常见格式；未知错误仍保留原始日志，
// 是为了保证“能复盘”，而不是为了追求第一版就解析所有 C++ 模板长报错。
class LogParser {
public:
    // parse 负责把编译器/CMake 的文本日志转成 BuildError 列表。
    // 上层只依赖结构化错误，不直接解析日志文本，这样报告生成、AI 诊断和前端
    // 展示可以复用同一份错误数据。
    std::vector<BuildError> parse(const std::filesystem::path& log_path) const;

    // classify 用少量可解释规则给错误打类型标签。
    // 第一版优先可读和可调试，未知情况保留为 unknown_error，避免伪造过度确定的结论。
    std::string classify(const std::string& message) const;
};

} // namespace codefix

#include "codefix/LogParser.h"

#include <fstream>
#include <regex>
#include <string>
#include <utility>

namespace codefix {

namespace {

// make_error 用统一方式构造 BuildError。
// 日志格式很多，集中构造可以保证 raw_snippet、level 和 error_type 的写法一致。
BuildError make_error(const LogParser& parser,
                      std::string file,
                      int line,
                      int column,
                      std::string level,
                      std::string message,
                      std::string raw_snippet) {
    BuildError error;
    error.file = std::move(file);
    error.line = line;
    error.column = column;
    error.level = std::move(level);
    error.message = std::move(message);
    error.error_type = parser.classify(error.message);
    error.raw_snippet = std::move(raw_snippet);
    return error;
}

// make_cmake_error 负责把 CMake 配置错误转成结构化错误。
// CMake 错误通常没有 C++ 源码位置，但仍然应该进入报告，否则用户会误以为没有解析到错误。
BuildError make_cmake_error(std::string file, int line, std::string raw_snippet) {
    BuildError error;
    error.file = std::move(file);
    error.line = line;
    error.column = 0;
    error.level = "error";
    error.error_type = "cmake_error";
    error.message = raw_snippet;
    error.raw_snippet = std::move(raw_snippet);
    return error;
}

} // namespace

// parse 逐行读取日志并提取当前 MVP 支持的错误格式。
// 它不尝试“理解所有日志”，而是先把高频错误稳定结构化，无法覆盖的内容仍保留 raw_snippet。
std::vector<BuildError> LogParser::parse(const std::filesystem::path& log_path) const {
    std::vector<BuildError> errors;
    std::ifstream input(log_path);
    if (!input) {
        return errors;
    }

    // g++/clang++ 的常见错误格式是 file:line:column: level: message。
    // 也有部分链接/配置日志没有列号或源码行，所以这里按“从精确到宽泛”的顺序解析。
    const std::regex compiler_error_with_column(
        R"(^(.+):([0-9]+):([0-9]+):\s+(fatal error|error|warning|note):\s+(.+)$)");
    const std::regex compiler_error_without_column(
        R"(^(.+):([0-9]+):\s+(fatal error|error|warning|note):\s+(.+)$)");
    const std::regex cmake_error_with_location(R"(^CMake Error at (.+):([0-9]+).*)");
    const std::regex cmake_error(R"(^CMake Error.*)");
    const std::regex linker_reference_error(R"(^.*(undefined reference to|multiple definition of).*$)");
    std::string line;

    while (std::getline(input, line)) {
        std::smatch match;
        if (std::regex_match(line, match, compiler_error_with_column)) {
            errors.push_back(make_error(
                *this,
                match[1].str(),
                std::stoi(match[2].str()),
                std::stoi(match[3].str()),
                match[4].str(),
                match[5].str(),
                line));
        } else if (std::regex_match(line, match, compiler_error_without_column)) {
            errors.push_back(make_error(
                *this,
                match[1].str(),
                std::stoi(match[2].str()),
                0,
                match[3].str(),
                match[4].str(),
                line));
        } else if (std::regex_match(line, match, cmake_error_with_location)) {
            errors.push_back(make_cmake_error(match[1].str(), std::stoi(match[2].str()), line));
        } else if (std::regex_match(line, cmake_error)) {
            errors.push_back(make_cmake_error("", 0, line));
        } else if (std::regex_match(line, linker_reference_error)) {
            errors.push_back(make_error(*this, "", 0, 0, "error", line, line));
        }
    }

    return errors;
}

// classify 根据错误消息打粗粒度类型标签。
// 这些标签会驱动 AgentService 选择解释模板，也会成为后续前端筛选和统计的基础字段。
std::string LogParser::classify(const std::string& message) const {
    // 分类规则先保持可解释，而不是追求复杂。
    // 这些字符串能覆盖 MVP 验收中的常见错误类型；不确定的情况归为
    // unknown_error，并保留 raw_snippet 交给人工或后续 AI 模型判断。
    if (message.find("No such file or directory") != std::string::npos) {
        return "missing_header";
    }
    if (message.find("not declared") != std::string::npos ||
        message.find("was not declared") != std::string::npos) {
        return "undeclared_identifier";
    }
    if (message.find("undefined reference") != std::string::npos) {
        return "undefined_reference";
    }
    if (message.find("multiple definition") != std::string::npos) {
        return "multiple_definition";
    }
    if (message.find("no matching function") != std::string::npos ||
        message.find("cannot convert") != std::string::npos) {
        return "type_error";
    }
    if (message.find("expected") != std::string::npos ||
        message.find("before") != std::string::npos) {
        return "syntax_error";
    }
    return "unknown_error";
}

} // namespace codefix

#include "codefix/LogParser.h"

#include <fstream>
#include <regex>

namespace codefix {

std::vector<BuildError> LogParser::parse(const std::filesystem::path& log_path) const {
    std::vector<BuildError> errors;
    std::ifstream input(log_path);
    if (!input) {
        return errors;
    }

    // g++/clang++ 的常见错误格式是 file:line:column: level: message。
    // 先稳定吃掉这种高频格式，就可以覆盖多数教学项目和 CMake C++ Demo。
    const std::regex compiler_error(R"(^(.+):([0-9]+):([0-9]+):\s+(fatal error|error|warning):\s+(.+)$)");
    const std::regex cmake_error(R"(^CMake Error.*)");
    std::string line;

    while (std::getline(input, line)) {
        std::smatch match;
        if (std::regex_match(line, match, compiler_error)) {
            BuildError error;
            error.file = match[1].str();
            error.line = std::stoi(match[2].str());
            error.column = std::stoi(match[3].str());
            error.level = match[4].str();
            error.message = match[5].str();
            error.error_type = classify(error.message);
            error.raw_snippet = line;
            errors.push_back(error);
        } else if (std::regex_match(line, cmake_error)) {
            // CMake 错误没有稳定的源码行列格式，但仍要结构化进入报告。
            // 这样配置错误不会被当成“没有解析出错误”而丢失。
            BuildError error;
            error.level = "error";
            error.error_type = "cmake_error";
            error.message = line;
            error.raw_snippet = line;
            errors.push_back(error);
        }
    }

    return errors;
}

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

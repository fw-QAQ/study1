#include "codefix/TestGenerator.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

namespace codefix {

namespace {

struct TestCandidate {
    std::string name;
    std::string include_path;
};

// is_source_file 把 C/C++ 源文件扩展名判断收敛在生成器内部。
// 生成测试工程时只编译实现文件，集中判断可以避免 CMakeLists 生成逻辑里散落字符串比较。
bool is_source_file(const std::filesystem::path& path) {
    const auto ext = path.extension().string();
    return ext == ".c" || ext == ".cc" || ext == ".cpp" || ext == ".cxx";
}

// is_header_file 把可扫描声明的头文件范围限制在常见 C/C++ 头文件上。
// 第十阶段先从头文件声明中找函数，是因为声明比实现更接近公开 API，也更适合生成测试入口。
bool is_header_file(const std::filesystem::path& path) {
    const auto ext = path.extension().string();
    return ext == ".h" || ext == ".hpp" || ext == ".hh" || ext == ".hxx";
}

// read_text 读取小型源码文件内容，供正则扫描和 main 函数排除使用。
// 这里不做流式解析，是因为 MVP 只处理小样例工程；以后接 AST 分析时可以替换这一层。
std::string read_text(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        return {};
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

// path_inside 判断 candidate 是否位于 base 目录下。
// 生成 include 路径时需要知道头文件是不是在 include/ 目录内，从而输出更自然的 #include。
bool path_inside(const std::filesystem::path& candidate, const std::filesystem::path& base) {
    const auto candidate_text = std::filesystem::weakly_canonical(candidate).generic_string();
    auto base_text = std::filesystem::weakly_canonical(base).generic_string();
    if (!base_text.empty() && base_text.back() != '/') {
        base_text.push_back('/');
    }
    return candidate_text.rfind(base_text, 0) == 0;
}

// cmake_string 把文件系统路径渲染成 CMake 字符串。
// CMakeLists 由程序生成，统一转义能避免路径里出现反斜杠或双引号时破坏测试工程。
std::string cmake_string(const std::filesystem::path& path) {
    std::string value = path.generic_string();
    std::string escaped;
    for (const char ch : value) {
        if (ch == '"') {
            escaped += "\\\"";
        } else {
            escaped.push_back(ch);
        }
    }
    return "\"" + escaped + "\"";
}

// include_text 计算 generated_tests.cpp 应该写入的 include 文本。
// 优先使用 include/ 下的相对路径，是为了让生成测试更接近人工编写的单元测试风格。
std::string include_text(const std::filesystem::path& source_dir,
                         const std::filesystem::path& header_path) {
    const auto include_dir = source_dir / "include";
    if (std::filesystem::exists(include_dir) && path_inside(header_path, include_dir)) {
        return std::filesystem::relative(header_path, include_dir).generic_string();
    }
    return std::filesystem::relative(header_path, source_dir).generic_string();
}

// make_identifier_suffix 把函数名转成可放进 TEST 宏名称的后缀。
// 这一步单独存在，是为了后续支持 operator 或命名空间函数时仍能集中处理命名规则。
std::string make_identifier_suffix(const std::string& name) {
    std::string suffix;
    bool capitalize_next = true;
    for (const unsigned char ch : name) {
        if (std::isalnum(ch)) {
            suffix.push_back(capitalize_next ? static_cast<char>(std::toupper(ch)) : static_cast<char>(ch));
            capitalize_next = false;
        } else {
            capitalize_next = true;
        }
    }
    return suffix.empty() ? "Function" : suffix;
}

// discover_candidates 用轻量正则寻找第十阶段支持的函数边界。
// 当前只识别 int f(int,int);，是为了让自动生成测试先有一个可靠闭环，而不是过早引入完整 C++ 语法解析器。
std::vector<TestCandidate> discover_candidates(const std::filesystem::path& source_dir) {
    std::vector<TestCandidate> candidates;
    const std::regex binary_int_function(
        R"(\bint\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(\s*int\s+[A-Za-z_][A-Za-z0-9_]*\s*,\s*int\s+[A-Za-z_][A-Za-z0-9_]*\s*\)\s*;)");

    for (const auto& entry : std::filesystem::recursive_directory_iterator(source_dir)) {
        if (!entry.is_regular_file() || !is_header_file(entry.path())) {
            continue;
        }

        const auto content = read_text(entry.path());
        for (std::sregex_iterator it(content.begin(), content.end(), binary_int_function), end; it != end; ++it) {
            const auto function_name = (*it)[1].str();
            if (function_name == "main") {
                continue;
            }
            candidates.push_back({function_name, include_text(source_dir, entry.path())});
        }
    }

    std::sort(candidates.begin(), candidates.end(), [](const auto& left, const auto& right) {
        if (left.include_path == right.include_path) {
            return left.name < right.name;
        }
        return left.include_path < right.include_path;
    });
    candidates.erase(
        std::unique(candidates.begin(), candidates.end(), [](const auto& left, const auto& right) {
            return left.name == right.name && left.include_path == right.include_path;
        }),
        candidates.end());
    return candidates;
}

// collect_test_sources 收集测试工程需要链接的用户实现文件。
// 带 main 的文件会被排除，因为生成测试自己提供 main；否则会和用户程序入口发生重复定义。
std::vector<std::filesystem::path> collect_test_sources(const std::filesystem::path& source_dir) {
    std::vector<std::filesystem::path> sources;
    const std::regex main_pattern(R"(\bmain\s*\()");
    for (const auto& entry : std::filesystem::recursive_directory_iterator(source_dir)) {
        if (!entry.is_regular_file() || !is_source_file(entry.path())) {
            continue;
        }

        const auto content = read_text(entry.path());
        if (std::regex_search(content, main_pattern)) {
            continue;
        }
        sources.push_back(std::filesystem::absolute(entry.path()));
    }

    std::sort(sources.begin(), sources.end());
    return sources;
}

// write_mini_gtest_header 写出一个最小 GoogleTest 风格兼容层。
// 这样第十阶段不用下载依赖也能学习 TEST/EXPECT_EQ/CTest 的关系；后续接入真实 GoogleTest 时只需替换这个生成物。
void write_mini_gtest_header(const std::filesystem::path& header_path) {
    std::filesystem::create_directories(header_path.parent_path());
    std::ofstream out(header_path);
    out << R"(#pragma once

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace testing {

struct TestCase {
    std::string suite;
    std::string name;
    void (*body)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const char* suite, const char* name, void (*body)()) {
        registry().push_back({suite, name, body});
    }
};

template <typename Expected, typename Actual>
void ExpectEq(const Expected& expected,
              const Actual& actual,
              const char* expected_text,
              const char* actual_text,
              const char* file,
              int line) {
    if (!(expected == actual)) {
        std::ostringstream message;
        message << file << ':' << line << ": EXPECT_EQ failed: "
                << expected_text << " != " << actual_text
                << " (" << expected << " vs " << actual << ')';
        throw std::runtime_error(message.str());
    }
}

inline int RunAllTests() {
    int failed = 0;
    for (const auto& test : registry()) {
        try {
            test.body();
            std::cout << "[       OK ] " << test.suite << "." << test.name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cerr << "[  FAILED  ] " << test.suite << "." << test.name
                      << " - " << error.what() << '\n';
        }
    }

    std::cout << "[==========] " << registry().size() << " generated tests ran.\n";
    if (failed == 0) {
        std::cout << "[  PASSED  ] all generated tests.\n";
        return 0;
    }
    std::cout << "[  FAILED  ] " << failed << " generated tests.\n";
    return 1;
}

} // namespace testing

#define TEST(SUITE, NAME) \
    void SUITE##_##NAME##_Body(); \
    static ::testing::Registrar SUITE##_##NAME##_registrar(#SUITE, #NAME, &SUITE##_##NAME##_Body); \
    void SUITE##_##NAME##_Body()

#define EXPECT_EQ(EXPECTED, ACTUAL) \
    ::testing::ExpectEq((EXPECTED), (ACTUAL), #EXPECTED, #ACTUAL, __FILE__, __LINE__)

#define RUN_ALL_TESTS() ::testing::RunAllTests()
)";
}

// write_generated_tests 根据候选函数写出 GoogleTest 风格测试源码。
// add 函数使用有语义的样例断言；其它 int f(int,int) 先生成可编译、可链接的调用测试，保证闭环可扩展。
void write_generated_tests(const std::filesystem::path& test_source_path,
                           const std::vector<TestCandidate>& candidates) {
    std::ofstream out(test_source_path);
    out << "#include <gtest/gtest.h>\n\n";

    std::vector<std::string> includes;
    for (const auto& candidate : candidates) {
        includes.push_back(candidate.include_path);
    }
    std::sort(includes.begin(), includes.end());
    includes.erase(std::unique(includes.begin(), includes.end()), includes.end());
    for (const auto& include : includes) {
        out << "#include \"" << include << "\"\n";
    }
    out << '\n';

    for (const auto& candidate : candidates) {
        const auto suffix = make_identifier_suffix(candidate.name);
        if (candidate.name == "add") {
            out << "TEST(Generated" << suffix << "Test, AddsPositiveNumbers) {\n";
            out << "    EXPECT_EQ(3, " << candidate.name << "(1, 2));\n";
            out << "}\n\n";
            out << "TEST(Generated" << suffix << "Test, HandlesZero) {\n";
            out << "    EXPECT_EQ(0, " << candidate.name << "(0, 0));\n";
            out << "}\n\n";
            out << "TEST(Generated" << suffix << "Test, HandlesNegativeInput) {\n";
            out << "    EXPECT_EQ(3, " << candidate.name << "(-2, 5));\n";
            out << "}\n\n";
        } else {
            out << "TEST(Generated" << suffix << "Test, IsCallableWithIntegers) {\n";
            out << "    const auto first = " << candidate.name << "(1, 2);\n";
            out << "    const auto second = " << candidate.name << "(1, 2);\n";
            out << "    EXPECT_EQ(first, second);\n";
            out << "}\n\n";
        }
    }

    out << "int main() {\n";
    out << "    return RUN_ALL_TESTS();\n";
    out << "}\n";
}

// write_generated_cmake 写出独立测试工程的 CMakeLists。
// 使用独立工程而不是改写用户原项目，是为了避免污染上传源码，也方便把测试产物整体归档到 workspace。
void write_generated_cmake(const std::filesystem::path& cmake_path,
                           const std::filesystem::path& source_dir,
                           const std::vector<std::filesystem::path>& sources) {
    std::ofstream out(cmake_path);
    out << "cmake_minimum_required(VERSION 3.16)\n\n";
    out << "project(CodeFixGeneratedTests LANGUAGES CXX)\n\n";
    out << "set(CMAKE_CXX_STANDARD 17)\n";
    out << "set(CMAKE_CXX_STANDARD_REQUIRED ON)\n";
    out << "set(CMAKE_CXX_EXTENSIONS OFF)\n\n";
    out << "add_executable(generated_unit_tests\n";
    out << "    generated_tests.cpp\n";
    for (const auto& source : sources) {
        out << "    " << cmake_string(source) << '\n';
    }
    out << ")\n\n";
    out << "target_include_directories(generated_unit_tests PRIVATE\n";
    out << "    " << cmake_string(source_dir / "include") << '\n';
    out << "    " << cmake_string(source_dir) << '\n';
    out << "    ${CMAKE_CURRENT_SOURCE_DIR}/third_party\n";
    out << ")\n\n";
    out << "enable_testing()\n";
    out << "add_test(NAME generated_unit_tests COMMAND generated_unit_tests)\n";
}

} // namespace

// generate 在 workspace/generated-tests 下生成独立测试工程。
// 它只写入任务工作区，不修改用户源码目录；这是为了让自动测试成为可回滚的诊断产物，而不是直接侵入用户项目。
TestGenerationResult TestGenerator::generate(const std::filesystem::path& source_dir,
                                             const std::filesystem::path& project_workspace) const {
    TestGenerationResult result;
    const auto test_project_dir = project_workspace / "generated-tests";
    result.test_project_dir = test_project_dir.string();
    result.test_source_path = (test_project_dir / "generated_tests.cpp").string();
    result.cmake_lists_path = (test_project_dir / "CMakeLists.txt").string();

    if (!std::filesystem::exists(source_dir) || !std::filesystem::is_directory(source_dir)) {
        result.message = "source_dir must be an existing directory";
        return result;
    }

    const auto candidates = discover_candidates(source_dir);
    if (candidates.empty()) {
        result.message = "no supported int f(int,int) declarations were found";
        return result;
    }

    const auto sources = collect_test_sources(source_dir);
    if (sources.empty()) {
        result.message = "no implementation source files without main were found";
        return result;
    }

    std::filesystem::create_directories(test_project_dir);
    write_mini_gtest_header(test_project_dir / "third_party" / "gtest" / "gtest.h");
    write_generated_tests(test_project_dir / "generated_tests.cpp", candidates);
    write_generated_cmake(test_project_dir / "CMakeLists.txt", std::filesystem::absolute(source_dir), sources);

    for (const auto& candidate : candidates) {
        result.generated_functions.push_back(candidate.name);
    }
    result.message = "generated CTest-compatible GoogleTest-style project";
    result.success = true;
    return result;
}

} // namespace codefix

#pragma once

#include "codefix/Models.h"

#include <filesystem>

namespace codefix {

// TestGenerator 从用户源码中提取最小可测试目标，并写出一个独立的 CMake 测试工程。
// 生成职责放在独立模块里，是为了避免 DiagnosisService 直接拼接测试文件；后续换成
// libclang、AI 生成测试或真实 GoogleTest 依赖时，只需要替换这个边界。
class TestGenerator {
public:
    // generate 为 source_dir 生成一个可被 CTest 执行的测试工程。
    // 它当前只覆盖“头文件里声明的 int f(int,int)”这类简单函数，先用稳定边界验证
    // 自动测试闭环，再逐步扩展到更复杂的类、模板和多文件工程。
    TestGenerationResult generate(const std::filesystem::path& source_dir,
                                  const std::filesystem::path& project_workspace) const;
};

} // namespace codefix

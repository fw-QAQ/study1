#pragma once

#include "codefix/Models.h"

#include <filesystem>

namespace codefix {

// TestRunner 专门负责运行 TestGenerator 产出的测试工程。
// 把执行逻辑单独放在这里，是因为测试运行和普通项目构建虽然都调用 CMake，
// 但它还需要执行 CTest 并解析测试统计，不应该塞进 BuildRunner 的编译诊断职责里。
class TestRunner {
public:
    // run 依次执行 configure、build 和 ctest，并把三段日志与解析结果返回给上层。
    // 这个接口让 CLI、未来的 HTTP Worker 和报告生成器都能复用同一套测试执行证据。
    TestRunResult run(const std::filesystem::path& test_project_dir,
                      const std::filesystem::path& project_workspace) const;
};

} // namespace codefix

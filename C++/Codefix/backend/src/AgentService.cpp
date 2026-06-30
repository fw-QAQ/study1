#include "codefix/AgentService.h"

namespace codefix {

// diagnose 根据错误类型生成可读解释、影响范围、修复建议和验证建议。
// 当前函数刻意保持规则化，是为了先保证离线可运行；后续接入模型时也可以保留它作为兜底。
Diagnosis AgentService::diagnose(const ProjectScan&, const BuildError& error, const CodeContext&) const {
    Diagnosis diagnosis;

    // 当前 AgentService 是规则兜底实现。
    // 这样设计的原因是比赛演示和本地开发不能完全依赖外部大模型可用性；
    // 即使 AI 服务离线，系统仍能把常见错误转成可读诊断，证明闭环成立。
    if (error.error_type == "syntax_error") {
        diagnosis.error_reason = "The compiler found invalid C/C++ syntax near the reported line.";
        diagnosis.impact = "The translation unit cannot be compiled, so the build stops before linking.";
        diagnosis.fix_suggestion = "Check the previous and current line for missing semicolons, braces, parentheses, or commas.";
        diagnosis.suggested_code = "For the sample case, add ';' at the end of the std::cout statement.";
        diagnosis.test_suggestion = "Rebuild the project after the syntax fix, then add a basic test for the touched function.";
        diagnosis.confidence = "high";
    } else if (error.error_type == "missing_header") {
        diagnosis.error_reason = "A referenced header file cannot be found by the compiler include paths.";
        diagnosis.impact = "Compilation cannot continue because declarations from that header are unavailable.";
        diagnosis.fix_suggestion = "Verify the include path, file name spelling, and CMake target_include_directories configuration.";
        diagnosis.suggested_code = "target_include_directories(your_target PRIVATE include)";
        diagnosis.test_suggestion = "Re-run CMake configure and build after fixing include directories.";
        diagnosis.confidence = "high";
    } else if (error.error_type == "undeclared_identifier") {
        diagnosis.error_reason = "The code references a name that is not visible at this point.";
        diagnosis.impact = "The compiler cannot resolve the symbol and fails this source file.";
        diagnosis.fix_suggestion = "Check missing includes, namespace qualifiers, spelling, or declaration order.";
        diagnosis.suggested_code = "Include the header that declares the missing symbol.";
        diagnosis.test_suggestion = "Add a small compile-time or unit test that covers the referenced function.";
        diagnosis.confidence = "medium";
    } else if (error.error_type == "undefined_reference") {
        diagnosis.error_reason = "The compiler found a declaration, but the linker cannot find the implementation.";
        diagnosis.impact = "Compilation may succeed, but final executable or library linking fails.";
        diagnosis.fix_suggestion = "Add the missing source file or library to the CMake target.";
        diagnosis.suggested_code = "target_sources(your_target PRIVATE src/missing_file.cpp)";
        diagnosis.test_suggestion = "Rebuild from a clean build directory and run ctest.";
        diagnosis.confidence = "medium";
    } else if (error.error_type == "cmake_error") {
        diagnosis.error_reason = "CMake failed while configuring the project.";
        diagnosis.impact = "No build files were generated, so compilation did not start.";
        diagnosis.fix_suggestion = "Read the CMake error block and verify project paths, commands, and required packages.";
        diagnosis.suggested_code = "Check CMakeLists.txt near the command mentioned in the log.";
        diagnosis.test_suggestion = "Run cmake -S source -B build again after the fix.";
        diagnosis.confidence = "medium";
    } else {
        // 未分类错误不强行编造修复方案。
        // 诊断系统宁可明确说明置信度低，也不能给出看似确定但没有依据的建议。
        diagnosis.error_reason = "The current rule-based MVP could not classify this error precisely.";
        diagnosis.impact = "The build failed and needs manual inspection or a stronger AI diagnosis adapter.";
        diagnosis.fix_suggestion = "Inspect the raw log snippet and nearby source code.";
        diagnosis.suggested_code = "No concrete code patch is available in this MVP.";
        diagnosis.test_suggestion = "Rebuild after applying the manual fix.";
        diagnosis.confidence = "low";
    }

    return diagnosis;
}

} // namespace codefix

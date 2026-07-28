#include "codefix/AgentService.h"

#include <string>

namespace codefix {

namespace {

// make_diagnosis 用统一方式填充 Diagnosis。
// 规则诊断分支较多，集中构造可以避免每个分支漏掉 confidence 或 test_suggestion 字段。
Diagnosis make_diagnosis(const std::string& reason,
                         const std::string& impact,
                         const std::string& fix,
                         const std::string& suggested_code,
                         const std::string& test,
                         const std::string& confidence) {
    Diagnosis diagnosis;
    diagnosis.error_reason = reason;
    diagnosis.impact = impact;
    diagnosis.fix_suggestion = fix;
    diagnosis.suggested_code = suggested_code;
    diagnosis.test_suggestion = test;
    diagnosis.confidence = confidence;
    return diagnosis;
}

// has_context 判断当前诊断是否拿到了源码上下文。
// 有上下文时可以给出更具体的行级建议；没有上下文时则保持保守，避免编造代码补丁。
bool has_context(const CodeContext& context) {
    return !context.content.empty();
}

} // namespace

// diagnose 根据错误类型生成可读解释、影响范围、修复建议和验证建议。
// 当前函数刻意保持规则化，是为了先保证离线可运行；后续接入模型时也可以保留它作为兜底。
Diagnosis AgentService::diagnose(const ProjectScan& scan, const BuildError& error, const CodeContext& context) const {
    // 当前 AgentService 是规则兜底实现。
    // 这样设计的原因是比赛演示和本地开发不能完全依赖外部大模型可用性；
    // 即使 AI 服务离线，系统仍能把常见错误转成可读诊断，证明闭环成立。
    if (error.error_type == "syntax_error") {
        const auto suggested_code = has_context(context)
                                        ? "Inspect the highlighted line and add the missing token, such as ';', '}', ')' or ','."
                                        : "For the sample case, add ';' at the end of the std::cout statement.";
        return make_diagnosis(
            "The compiler found invalid C/C++ syntax near the reported line.",
            "The translation unit cannot be compiled, so the build stops before linking.",
            "Check the previous and current line for missing semicolons, braces, parentheses, or commas.",
            suggested_code,
            "Rebuild the project after the syntax fix, then add a basic test for the touched function.",
            "high");
    }

    if (error.error_type == "missing_header") {
        return make_diagnosis(
            "A referenced header file cannot be found by the compiler include paths.",
            "Compilation cannot continue because declarations from that header are unavailable.",
            "Verify the include path, file name spelling, and CMake target_include_directories configuration.",
            "target_include_directories(your_target PRIVATE include)",
            "Re-run CMake configure and build after fixing include directories.",
            "high");
    }

    if (error.error_type == "undeclared_identifier") {
        return make_diagnosis(
            "The code references a name that is not visible at this point.",
            "The compiler cannot resolve the symbol and fails this source file.",
            "Check missing includes, namespace qualifiers, spelling, or declaration order.",
            "Include the header that declares the missing symbol, or qualify it with the correct namespace.",
            "Add a small compile-time or unit test that covers the referenced function.",
            "medium");
    }

    if (error.error_type == "type_error") {
        return make_diagnosis(
            "The expression type does not match the function, assignment, or conversion expected by the compiler.",
            "The affected source file cannot be compiled until the incompatible type usage is corrected.",
            "Compare the expected type with the actual expression type, then adjust the argument, overload, cast, or API call.",
            "Prefer changing the value or function signature over adding an unsafe cast.",
            "Add a small test that exercises the corrected call with representative values.",
            "medium");
    }

    if (error.error_type == "undefined_reference") {
        return make_diagnosis(
            "The compiler found a declaration, but the linker cannot find the implementation.",
            "Compilation may succeed, but final executable or library linking fails.",
            "Add the missing source file or linked library to the CMake target.",
            "target_sources(your_target PRIVATE src/missing_file.cpp)",
            "Rebuild from a clean build directory and run ctest.",
            "medium");
    }

    if (error.error_type == "multiple_definition") {
        return make_diagnosis(
            "The linker found the same symbol implemented in more than one translation unit.",
            "Object files cannot be linked into one executable while duplicate global definitions exist.",
            "Move the definition into a single .cpp file, mark header-only definitions inline, or change globals to declarations with extern.",
            "In headers, prefer 'inline' for small functions or 'extern' declarations for global variables.",
            "Rebuild the project and add a link-level smoke test for the affected target.",
            "medium");
    }

    if (error.error_type == "cmake_error") {
        const auto project_hint = scan.has_cmake ? "The project has CMakeLists.txt, so inspect the command and paths mentioned by CMake." :
                                                   "No CMakeLists.txt was detected during scanning; verify the project root.";
        return make_diagnosis(
            "CMake failed while configuring the project.",
            "No build files were generated, so compilation did not start.",
            project_hint,
            "Check CMakeLists.txt near the command mentioned in the log.",
            "Run cmake -S source -B build again after the fix.",
            "medium");
    }

    // 未分类错误不强行编造修复方案。
    // 诊断系统宁可明确说明置信度低，也不能给出看似确定但没有依据的建议。
    return make_diagnosis(
        "The current rule-based MVP could not classify this error precisely.",
        "The build failed and needs manual inspection or a stronger AI diagnosis adapter.",
        "Inspect the raw log snippet and nearby source code.",
        "No concrete code patch is available in this MVP.",
        "Rebuild after applying the manual fix.",
        "low");
}

} // namespace codefix

#include "codefix/ProjectScanner.h"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace codefix {

namespace {

bool has_extension(const std::filesystem::path& path, const std::vector<std::string>& exts) {
    const auto ext = path.extension().string();
    return std::find(exts.begin(), exts.end(), ext) != exts.end();
}

bool file_contains(const std::filesystem::path& path, const std::string& needle) {
    // MVP 用简单文本扫描识别 main 函数。
    // 这里没有引入 libclang，是为了避免第一版依赖过重；后续需要准确识别
    // 函数、类和测试候选时，再替换为 AST 级分析。
    std::ifstream input(path);
    if (!input) {
        return false;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str().find(needle) != std::string::npos;
}

} // namespace

ProjectScan ProjectScanner::scan(const std::filesystem::path& source_dir) const {
    ProjectScan result;
    // 先判断工程入口文件，让前端和后续构建模块知道应该走哪种工具链。
    // 当前 BuildRunner 优先支持 CMake，Makefile 只记录为扩展点。
    result.has_cmake = std::filesystem::exists(source_dir / "CMakeLists.txt");
    result.has_makefile = std::filesystem::exists(source_dir / "Makefile");
    result.has_tests = std::filesystem::exists(source_dir / "test") ||
                       std::filesystem::exists(source_dir / "tests");

    if (result.has_cmake) {
        result.project_type = "cmake";
    } else if (result.has_makefile) {
        result.project_type = "makefile";
    }

    if (!std::filesystem::exists(source_dir)) {
        return result;
    }

    const std::vector<std::string> source_exts = {".c", ".cc", ".cpp", ".cxx"};
    const std::vector<std::string> header_exts = {".h", ".hpp", ".hh", ".hxx"};

    // 统计源文件和头文件数量不是为了精确度本身，而是为诊断报告提供
    // “这是一个怎样的工程”的上下文。AI 解释和用户理解都需要这层摘要。
    for (const auto& entry : std::filesystem::recursive_directory_iterator(source_dir)) {
        if (!entry.is_regular_file()) {
            continue;
        }

        const auto path = entry.path();
        if (has_extension(path, source_exts)) {
            ++result.source_files;
            if (!result.has_main && file_contains(path, "int main(")) {
                result.has_main = true;
            }
        } else if (has_extension(path, header_exts)) {
            ++result.header_files;
        }
    }

    return result;
}

} // namespace codefix

#include "codefix/ProjectScanner.h"

#include <algorithm>
#include <fstream>
#include <regex>
#include <sstream>
#include <vector>

namespace codefix {

namespace {

// has_extension 把扩展名判断集中起来，避免扫描循环里散落多组字符串比较。
bool has_extension(const std::filesystem::path& path, const std::vector<std::string>& exts) {
    const auto ext = path.extension().string();
    return std::find(exts.begin(), exts.end(), ext) != exts.end();
}

// file_contains 用于 MVP 阶段的轻量文本匹配。
// 它不是完整语法分析器，只回答“这个文件是否大概率包含某个入口特征”。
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

// contains_main_function 用正则识别常见 main 函数入口。
// 这里仍然是轻量扫描，不做 AST 解析；设计目标是给后续报告和前端提供入口线索。
bool contains_main_function(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        return false;
    }

    std::ostringstream buffer;
    buffer << input.rdbuf();
    const std::regex main_pattern(R"(\bmain\s*\()");
    return std::regex_search(buffer.str(), main_pattern);
}

// relative_path_text 把扫描结果统一保存为相对路径，并使用 / 作为分隔符。
// 这样 CLI、报告和未来 JSON API 在 Windows/Ubuntu 上都能展示一致的路径格式。
std::string relative_path_text(const std::filesystem::path& source_dir,
                               const std::filesystem::path& path) {
    return std::filesystem::relative(path, source_dir).generic_string();
}

} // namespace

// scan 遍历源码目录并生成 ProjectScan。
// 这一步先给后续构建和诊断提供项目背景，不修改文件，也不执行任何外部命令。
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
        result.build_files.push_back("CMakeLists.txt");
    } else if (result.has_makefile) {
        result.project_type = "makefile";
        result.build_files.push_back("Makefile");
    }

    if (!std::filesystem::exists(source_dir)) {
        return result;
    }

    const std::vector<std::string> source_exts = {".c", ".cc", ".cpp", ".cxx"};
    const std::vector<std::string> header_exts = {".h", ".hpp", ".hh", ".hxx"};

    // 统计源文件和头文件数量不是为了精确度本身，而是为诊断报告提供
    // “这是一个怎样的工程”的上下文。AI 解释和用户理解都需要这层摘要。
    for (const auto& entry : std::filesystem::recursive_directory_iterator(source_dir)) {
        if (entry.is_directory()) {
            const auto name = entry.path().filename().string();
            if (name == "test" || name == "tests") {
                result.has_tests = true;
                result.test_dirs.push_back(relative_path_text(source_dir, entry.path()));
            }
            continue;
        }

        if (!entry.is_regular_file()) {
            continue;
        }

        const auto path = entry.path();
        if (has_extension(path, source_exts)) {
            ++result.source_files;
            const auto relative_path = relative_path_text(source_dir, path);
            result.source_paths.push_back(relative_path);
            if (file_contains(path, "int main(") || contains_main_function(path)) {
                result.has_main = true;
                result.main_files.push_back(relative_path);
            }
        } else if (has_extension(path, header_exts)) {
            ++result.header_files;
            result.header_paths.push_back(relative_path_text(source_dir, path));
        }
    }

    std::sort(result.build_files.begin(), result.build_files.end());
    std::sort(result.source_paths.begin(), result.source_paths.end());
    std::sort(result.header_paths.begin(), result.header_paths.end());
    std::sort(result.main_files.begin(), result.main_files.end());
    std::sort(result.test_dirs.begin(), result.test_dirs.end());

    return result;
}

} // namespace codefix

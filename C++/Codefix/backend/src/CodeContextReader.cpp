#include "codefix/CodeContextReader.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace codefix {

namespace {

// has_path_prefix 判断 candidate 是否仍位于 base 目录内部。
// 不能只用简单字符串包含关系，否则 /tmp/a 和 /tmp/abc 这类路径会被误判。
bool has_path_prefix(const std::filesystem::path& candidate, const std::filesystem::path& base) {
    const auto candidate_text = candidate.generic_string();
    auto base_text = base.generic_string();
    if (!base_text.empty() && base_text.back() != '/') {
        base_text.push_back('/');
    }
    return candidate_text == base.generic_string() ||
           candidate_text.rfind(base_text, 0) == 0;
}

// is_safe_relative_path 拒绝相对路径中的 .. 和根路径。
// 编译日志可能来自用户上传项目，先过滤路径形态可以防止上下文读取逃出 source 根目录。
bool is_safe_relative_path(const std::filesystem::path& relative_path) {
    if (relative_path.empty() || relative_path.is_absolute() || relative_path.has_root_path()) {
        return false;
    }
    for (const auto& part : relative_path) {
        if (part == ".." || part.empty()) {
            return false;
        }
    }
    return true;
}

// resolve_source_file 把日志中的文件路径解析为 source_dir 内部的真实文件。
// 它同时处理绝对路径、普通相对路径和按文件名兜底查找，但所有结果都必须留在 source_dir 内。
std::filesystem::path resolve_source_file(const std::filesystem::path& source_dir,
                                          const std::filesystem::path& logged_file) {
    if (!std::filesystem::exists(source_dir)) {
        return {};
    }

    const auto source_root = std::filesystem::weakly_canonical(source_dir);
    std::filesystem::path candidate;

    if (logged_file.is_absolute()) {
        candidate = std::filesystem::weakly_canonical(logged_file);
    } else {
        if (!is_safe_relative_path(logged_file)) {
            return {};
        }
        candidate = std::filesystem::weakly_canonical(source_root / logged_file);
    }

    if (std::filesystem::exists(candidate) &&
        std::filesystem::is_regular_file(candidate) &&
        has_path_prefix(candidate, source_root)) {
        return candidate;
    }

    if (!logged_file.is_absolute() && is_safe_relative_path(logged_file)) {
        const auto filename_only = logged_file.filename();
        for (const auto& entry : std::filesystem::recursive_directory_iterator(source_root)) {
            if (!entry.is_regular_file()) {
                continue;
            }
            const auto fallback = std::filesystem::weakly_canonical(entry.path());
            if (entry.path().filename() == filename_only && has_path_prefix(fallback, source_root)) {
                return fallback;
            }
        }
    }

    return {};
}

} // namespace

// read 从错误位置附近截取源码片段，并附带行号。
// 设计上它只返回有限上下文：足够解释错误，又不会把整份源码塞进报告或 AI 输入。
CodeContext CodeContextReader::read(const std::filesystem::path& source_dir,
                                    const BuildError& error,
                                    int radius) const {
    CodeContext context;
    context.file = error.file;

    // 没有文件或行号的错误通常来自 CMake 配置阶段或非标准日志。
    // 此时返回空上下文比猜一个错误文件更安全，报告仍会保留原始日志片段。
    if (error.file.empty() || error.line <= 0) {
        return context;
    }

    const auto file_path = resolve_source_file(source_dir, error.file);
    if (file_path.empty()) {
        return context;
    }
    context.file = file_path.string();

    std::ifstream input(file_path);
    if (!input) {
        return context;
    }

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(input, line)) {
        lines.push_back(line);
    }

    if (lines.empty() || error.line > static_cast<int>(lines.size())) {
        return context;
    }

    const int safe_radius = std::max(0, radius);
    context.start_line = std::max(1, error.line - safe_radius);
    context.end_line = std::min(static_cast<int>(lines.size()), error.line + safe_radius);

    // 给源码上下文加行号，报告读者和 AI 模型都能直接引用具体行。
    // radius 控制上下文规模，避免大型文件把报告撑得过长。
    std::ostringstream output;
    for (int current = context.start_line; current <= context.end_line; ++current) {
        output << std::setw(4) << current << " | " << lines[current - 1] << '\n';
    }
    context.content = output.str();
    return context;
}

} // namespace codefix

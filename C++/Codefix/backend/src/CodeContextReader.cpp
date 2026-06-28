#include "codefix/CodeContextReader.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <vector>

namespace codefix {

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

    std::filesystem::path file_path = error.file;
    if (file_path.is_relative()) {
        file_path = source_dir / file_path;
        if (!std::filesystem::exists(file_path)) {
            // 不同构建方式会在日志里输出不同形式的相对路径。
            // 这里做一次按文件名兜底查找，是为了提高 MVP 在演示环境中的鲁棒性；
            // 后续可改成 compile_commands.json 或 CMake File API 来精确定位。
            const auto filename_only = std::filesystem::path(error.file).filename();
            for (const auto& entry : std::filesystem::recursive_directory_iterator(source_dir)) {
                if (entry.is_regular_file() && entry.path().filename() == filename_only) {
                    file_path = entry.path();
                    break;
                }
            }
        }
    }

    std::ifstream input(file_path);
    if (!input) {
        return context;
    }

    std::vector<std::string> lines;
    std::string line;
    while (std::getline(input, line)) {
        lines.push_back(line);
    }

    context.start_line = std::max(1, error.line - radius);
    context.end_line = std::min(static_cast<int>(lines.size()), error.line + radius);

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

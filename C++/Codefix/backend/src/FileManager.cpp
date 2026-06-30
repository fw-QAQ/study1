#include "codefix/FileManager.h"

#include <cctype>
#include <stdexcept>
#include <utility>

namespace codefix {

namespace {

// has_path_prefix 用于确认候选路径仍位于 base 内部。
// 只做字符串 starts_with 容易把 /tmp/a 和 /tmp/abc 混淆，所以先补目录分隔符再比较。
bool has_path_prefix(const std::filesystem::path& candidate, const std::filesystem::path& base) {
    const auto candidate_text = candidate.generic_string();
    auto base_text = base.generic_string();
    if (!base_text.empty() && base_text.back() != '/') {
        base_text.push_back('/');
    }
    return candidate_text == base.generic_string() ||
           candidate_text.rfind(base_text, 0) == 0;
}

} // namespace

FileManager::FileManager(std::filesystem::path workspace_root)
    : workspace_root_(std::move(workspace_root)) {}

// normalize_project_id 把外部传入的项目编号收敛成目录名。
// 这样 HTTP 参数、CLI 参数或上传表单里的特殊字符不会直接影响文件系统层级。
std::string FileManager::normalize_project_id(const std::string& project_id) const {
    std::string normalized;
    for (const unsigned char ch : project_id) {
        if (std::isalnum(ch) || ch == '-' || ch == '_') {
            normalized.push_back(static_cast<char>(ch));
        } else {
            normalized.push_back('_');
        }
    }
    return normalized.empty() ? "project" : normalized;
}

WorkspaceLayout FileManager::prepare_project(const std::string& project_id) const {
    WorkspaceLayout layout;
    layout.project_root = workspace_root_ / normalize_project_id(project_id);
    layout.source_dir = layout.project_root / "source";
    layout.build_dir = layout.project_root / "build";
    layout.log_dir = layout.project_root / "logs";
    layout.report_dir = layout.project_root / "reports";

    std::filesystem::create_directories(layout.source_dir);
    std::filesystem::create_directories(layout.build_dir);
    std::filesystem::create_directories(layout.log_dir);
    std::filesystem::create_directories(layout.report_dir);

    return layout;
}

// import_source_tree 用于模拟“上传项目后落盘”的核心动作。
// 这里先支持目录导入而不是直接解 zip，是为了不引入外部依赖；安全规则与未来 zip entry 写入保持一致。
WorkspaceLayout FileManager::import_source_tree(const std::filesystem::path& source_dir,
                                                const std::string& project_id) const {
    if (!std::filesystem::exists(source_dir) || !std::filesystem::is_directory(source_dir)) {
        throw std::invalid_argument("source_dir must be an existing directory: " + source_dir.string());
    }

    const auto source_root = std::filesystem::weakly_canonical(source_dir);
    const auto layout = prepare_project(project_id);
    const auto target_root = std::filesystem::weakly_canonical(layout.source_dir);

    for (const auto& entry : std::filesystem::recursive_directory_iterator(source_root)) {
        if (entry.is_symlink()) {
            throw std::invalid_argument("symlinks are not supported during source import: " +
                                        entry.path().string());
        }

        const auto relative_path = std::filesystem::relative(entry.path(), source_root);
        const auto target_path = resolve_under(target_root, relative_path);

        if (entry.is_directory()) {
            std::filesystem::create_directories(target_path);
        } else if (entry.is_regular_file()) {
            std::filesystem::create_directories(target_path.parent_path());
            std::filesystem::copy_file(
                entry.path(),
                target_path,
                std::filesystem::copy_options::overwrite_existing);
        }
    }

    return layout;
}

bool FileManager::is_safe_relative_path(const std::filesystem::path& relative_path) const {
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

std::filesystem::path FileManager::resolve_under(const std::filesystem::path& base_dir,
                                                 const std::filesystem::path& relative_path) const {
    if (!is_safe_relative_path(relative_path)) {
        throw std::invalid_argument("unsafe relative path: " + relative_path.string());
    }

    const auto base = std::filesystem::weakly_canonical(base_dir);
    const auto candidate = std::filesystem::weakly_canonical(base / relative_path);
    if (!has_path_prefix(candidate, base)) {
        throw std::invalid_argument("path escapes workspace: " + relative_path.string());
    }
    return candidate;
}

} // namespace codefix

#pragma once

#include <filesystem>
#include <string>

namespace codefix {

// WorkspaceLayout 是一次项目任务在磁盘上的标准目录结构。
// 把 source/build/logs/reports 固定下来，后续上传、构建、报告和清理才能按同一套规则协作。
struct WorkspaceLayout {
    std::filesystem::path project_root;
    std::filesystem::path source_dir;
    std::filesystem::path build_dir;
    std::filesystem::path log_dir;
    std::filesystem::path report_dir;
};

// FileManager 负责 workspace 目录和路径安全，不负责构建或诊断。
// 这样设计是为了把“文件系统边界”集中管理：未来 zip 解压、HTTP 上传和任务清理都应复用这一层。
class FileManager {
public:
    explicit FileManager(std::filesystem::path workspace_root = "workspace/projects");

    // prepare_project 根据 project_id 创建标准目录结构。
    // project_id 会被规范化，避免用户输入直接变成危险路径。
    WorkspaceLayout prepare_project(const std::string& project_id) const;

    // import_source_tree 把一个本地源码目录导入到 workspace/<project_id>/source。
    // 它会复用安全路径解析，保证复制目标始终留在 source 目录内；后续 zip 解压也应遵守同样规则。
    WorkspaceLayout import_source_tree(const std::filesystem::path& source_dir,
                                       const std::string& project_id) const;

    // is_safe_relative_path 判断一个归档条目或上传文件名是否能安全写入 workspace。
    // 它拒绝绝对路径和 '..'，这是防止 zip 路径穿越的第一道规则。
    bool is_safe_relative_path(const std::filesystem::path& relative_path) const;

    // resolve_under 把安全相对路径解析到 base_dir 下。
    // 如果路径不安全或解析后逃出 base_dir，会抛出 std::invalid_argument。
    std::filesystem::path resolve_under(const std::filesystem::path& base_dir,
                                        const std::filesystem::path& relative_path) const;

private:
    std::filesystem::path workspace_root_;

    std::string normalize_project_id(const std::string& project_id) const;
};

} // namespace codefix

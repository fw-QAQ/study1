# 第 3 阶段：Workspace 与文件管理

## 学习目标

这一阶段开始处理“用户项目放在哪里、构建产物放在哪里、哪些路径允许写入”。

这件事看起来不像 AI，也不像编译器，但它是后续上传 zip、运行构建、保存报告的基础。如果路径边界不清楚，后面很容易出现两个问题：

- 构建产物污染用户源码目录。
- 恶意 zip 条目通过 `../` 写到 workspace 外部。

## 本阶段新增模块

```text
backend/include/codefix/FileManager.h
backend/src/FileManager.cpp
```

`FileManager` 只负责文件系统边界：

```text
创建 workspace 目录
规范化 project_id
判断上传/归档路径是否安全
把安全相对路径解析到指定目录下
```

它不负责：

```text
构建项目
解析编译日志
生成诊断报告
调用 AI
```

这样设计是为了让文件管理成为独立边界。未来 CLI、HTTP 上传接口、后台任务都应该复用这一层，而不是各自拼路径。

## 新增源码导入能力

本阶段补充了：

```cpp
WorkspaceLayout FileManager::import_source_tree(...);
```

它做的事是：

```text
读取一个本地源码目录
创建 workspace/projects/<project_id>/source
逐个复制目录和普通文件
每个目标路径都经过 resolve_under 检查
拒绝符号链接
```

为什么先做目录导入，而不是马上做 zip 解压：

```text
1. C++ 标准库没有内置 zip 解压。
2. 目录导入能先验证最核心的文件落盘规则。
3. 后续接 zip 时，每个 zip entry 仍然可以复用同样的路径安全检查。
```

## 标准 workspace 结构

一次项目任务使用如下目录：

```text
workspace/projects/<project_id>/
  source/   上传或解压后的源码
  build/    CMake/g++ 构建产物
  logs/     configure/build 日志
  reports/ 诊断报告
```

当前 `BuildRunner` 和 `ReportGenerator` 已经分别使用 `build/`、`logs/`、`reports/`。本阶段补上 `source/`，为后续上传和解压做准备。

## 新增 CLI 命令

创建 workspace：

```bash
./build/codefix_mvp workspace sample_001 workspace/projects
```

预期会输出：

```text
project_root=...
source_dir=...
build_dir=...
log_dir=...
report_dir=...
```

导入源码目录：

```bash
./build/codefix_mvp import-source sample_001 sample_project workspace/projects
```

预期会把当前项目的 `sample_project` 复制到：

```text
workspace/projects/sample_001/source
```

导入后可以直接对 workspace 中的源码运行诊断：

```bash
./build/codefix_mvp run \
  workspace/projects/sample_001/source \
  workspace/projects/sample_001
```

检查安全路径：

```bash
./build/codefix_mvp path-check src/main.cpp
```

预期：

```text
safe=true
```

检查路径穿越：

```bash
./build/codefix_mvp path-check ../escape.cpp
```

预期：

```text
safe=false
```

并且命令返回非零退出码。

## 为什么先做 path-check

zip 文件里的每个条目本质上也是一个路径，例如：

```text
src/main.cpp
include/calculator.h
../escape.cpp
```

前两个应该允许写入项目目录，第三个必须拒绝。否则解压时可能把文件写到 workspace 外部。

本阶段还没有引入 zip 解压库，因为我们先要把安全规则固定下来。下一步接入真正上传/解压时，每个 zip entry 都应该先经过 `FileManager::is_safe_relative_path`。

## CTest 验证

CMake 新增了三个文件管理相关测试：

```text
filemanager_accept_safe_path
filemanager_reject_traversal_path
filemanager_prepare_workspace
filemanager_import_source
```

其中 `filemanager_reject_traversal_path` 使用 `WILL_FAIL TRUE`，意思是：这个命令失败才代表测试通过，因为危险路径本来就应该被拒绝。

## 本阶段完成标准

```text
1. codefix_core 能成功编译 FileManager。
2. workspace 命令能创建标准目录。
3. import-source 能把 sample_project 导入 workspace/source。
4. path-check 能接受正常相对路径。
5. path-check 能拒绝 ../ 路径。
6. CTest 全部通过。
```

## 下一阶段方向

第 3 阶段完成后，可以继续把文件管理扩展成真实上传流程：

```text
上传 zip
列出 zip entries
逐个检查路径安全
解压到 workspace/projects/<project_id>/source
再调用 DiagnosisService 运行诊断
```

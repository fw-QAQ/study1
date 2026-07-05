# 第 4 阶段：ProjectScanner 项目扫描器

## 学习目标

这一阶段让 `ProjectScanner` 从“只统计数量”升级为“输出可复用的项目结构”。

为什么这一步重要：

```text
构建前需要知道项目大概是什么类型
报告需要告诉用户扫描到了哪些文件
前端需要展示源码、头文件、入口文件
AI 诊断需要项目背景，而不是只看单条错误
```

扫描器仍然不执行构建，也不调用 AI。它只做轻量、无副作用的文件系统遍历。

## 本阶段新增输出

`ProjectScan` 现在除了原有字段：

```text
project_type
source_files
header_files
has_cmake
has_makefile
has_main
has_tests
```

还新增：

```text
build_files   构建入口文件，例如 CMakeLists.txt
source_paths  源文件相对路径列表
header_paths  头文件相对路径列表
main_files    可能包含 main 函数的文件
test_dirs     测试目录列表
```

这些路径统一保存为相对路径，并使用 `/` 作为分隔符。这样 Ubuntu 和 Windows 的输出更一致，后续 JSON API 和前端展示也更稳定。

## 新增 CLI 命令

```bash
./build/codefix_mvp scan sample_project
```

预期输出类似：

```text
project_type=cmake
source_files=2
header_files=1
has_cmake=true
has_makefile=false
has_main=true
has_tests=false
build_files=[CMakeLists.txt]
source_paths=[src/calculator.cpp,src/main.cpp]
header_paths=[include/calculator.h]
main_files=[src/main.cpp]
test_dirs=[]
```

这个命令只验证扫描器，不运行 CMake，也不生成诊断报告。

## 为什么不用 libclang

当前阶段只需要工程结构摘要，不需要精确 C++ AST。

所以先使用：

```text
std::filesystem 递归遍历目录
扩展名判断源文件和头文件
文本/正则轻量识别 main 函数
目录名识别 test/tests
```

这样实现的好处是依赖少、容易理解、在本地 VM 上可以快速验证。

局限也很明确：

```text
不能准确识别所有函数
不能理解宏展开
不能区分注释里的 main
不能完整分析 CMake target
```

这些局限可以在后续阶段用 `compile_commands.json`、CMake File API 或 libclang 逐步增强。

## 和前面阶段的关系

第 3 阶段已经能把源码导入到：

```text
workspace/projects/<project_id>/source
```

第 4 阶段现在可以直接扫描这个目录：

```bash
./build/codefix_mvp scan workspace/projects/sample_004/source
```

然后再进入诊断：

```bash
./build/codefix_mvp run \
  workspace/projects/sample_004/source \
  workspace/projects/sample_004
```

这说明当前链路已经变成：

```text
导入源码 -> 扫描项目结构 -> 构建 -> 解析错误 -> 生成报告
```

## CTest 验证

CMake 新增：

```text
projectscanner_scan_sample
```

它运行：

```bash
codefix_mvp scan sample_project
```

并断言输出中包含：

```text
project_type=cmake
```

手工验证时还要确认 `source_paths`、`header_paths`、`main_files` 是否符合样例项目。

## 本阶段完成标准

```text
1. scan 命令可独立运行。
2. sample_project 被识别为 cmake 项目。
3. 扫描结果包含 2 个源文件、1 个头文件。
4. main_files 能识别 src/main.cpp。
5. 诊断报告中的 Project Scan 区域包含文件列表。
6. CTest 全部通过。
```

## 下一阶段

下一阶段进入第 5 阶段：Build Runner。

重点会从“扫描项目”转向“更可靠地执行构建”：

```text
命令执行边界
日志捕获
退出码
超时
命令白名单
```

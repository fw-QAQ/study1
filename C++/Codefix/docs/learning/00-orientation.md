# 第 0 阶段 - 项目定向

## 阶段目标

理解当前 CodeFix-Agent 仓库的实际状态，确认已经存在的代码和文档，并确定下一步项目式学习的推进方向。

## 仓库结构

```text
.
├── CMakeLists.txt
├── README.md
├── README_DEV.md
├── 第一版架构.md
├── 系统架构设计.md
├── backend/
│   ├── include/codefix/
│   │   ├── AgentService.h
│   │   ├── BuildRunner.h
│   │   ├── CodeContextReader.h
│   │   ├── LogParser.h
│   │   ├── Models.h
│   │   ├── ProjectScanner.h
│   │   └── ReportGenerator.h
│   └── src/
│       ├── AgentService.cpp
│       ├── BuildRunner.cpp
│       ├── CodeContextReader.cpp
│       ├── LogParser.cpp
│       ├── ProjectScanner.cpp
│       ├── ReportGenerator.cpp
│       └── main.cpp
├── sample_project/
│   ├── CMakeLists.txt
│   ├── include/calculator.h
│   └── src/
│       ├── calculator.cpp
│       └── main.cpp
├── scripts/
│   └── build_mvp.sh
└── .codex/skills/project-based-codefix/
```

## 当前 MVP 流程

当前后端已经具备一个命令行版 MVP 闭环：

```text
扫描项目
  -> 执行 CMake 构建
  -> 解析编译错误
  -> 读取错误代码上下文
  -> 生成规则兜底诊断
  -> 写出 Markdown 报告
```

命令行入口是：

```text
codefix_mvp run <source_dir> <project_workspace>
```

## 预期运行命令

标准 CMake 构建流程：

```bash
cmake -S . -B build
cmake --build build
```

运行 MVP 诊断闭环：

```bash
./build/codefix_mvp run sample_project workspace/projects/sample_001
```

Linux-like 环境下的 g++ 兜底构建方式：

```bash
scripts/build_mvp.sh
```

## 当前环境检查

在当前 Windows PowerShell 环境中，以下工具没有出现在 `PATH` 中：

```text
cmake
g++
clang++
bash
cl
```

因此，第 0 阶段无法在当前环境里实际编译和运行 MVP。

## 后续开发环境约定

具体代码开发、编译和运行可以通过 VS Code Remote SSH 连接本地虚拟机完成：

```text
虚拟机名称：ubuntu-vm
开发方式：VS Code SSH 远程连接虚拟机
主要用途：C++ 编译、CMake 构建、运行 MVP、执行后续测试
```

学习记录继续保存在当前本地项目目录：

```text
docs/learning/
```

这样做的好处是：

```text
1. Linux 虚拟机更适合当前 BuildRunner 的 Unix shell 实现。
2. 本地 Windows 目录继续保留学习笔记、架构文档和阶段总结。
3. 后续每个阶段都可以明确区分“在哪里运行代码”和“在哪里沉淀学习记录”。
```

## 关键技术提示

当前 `BuildRunner.cpp` 里存在一些 Unix shell 假设：

```text
command -v
单引号路径
shell 重定向
```

这些写法适合 Linux / WSL 环境，但不能直接在普通 Windows PowerShell 中稳定运行。后续如果要在本机 Windows 原生运行，需要把进程执行逻辑改成跨平台实现；如果以 Linux / WSL 作为 MVP 运行环境，则可以先保持当前实现。

## 下一阶段

当前确认的下一阶段是：

```text
第 1 阶段 - CMake 与项目骨架
```

不过仓库已经有基础 CMake 骨架，所以下一轮学习和构建的重点应放在：

```text
1. 使用 VS Code SSH 连接 ubuntu-vm。
2. 确认 ubuntu-vm 中已安装 cmake、g++、git 等基础工具。
3. 在 ubuntu-vm 中运行 CMake 构建命令。
4. 修复可能出现的编译问题。
5. 运行 sample_project 的诊断闭环。
```

# 第 1 阶段 - CMake 与项目骨架

## 阶段目标

这一阶段的目标是把当前 CodeFix-Agent MVP 在 Linux 虚拟机 `ubuntu-vm` 中编译起来，并确认项目骨架可以支撑后续开发。

本阶段不急着新增业务功能，重点是理解：

```text
1. 顶层 CMakeLists.txt 做了什么
2. codefix_mvp 可执行程序由哪些源码组成
3. backend/include 为什么作为头文件目录
4. sample_project 为什么要故意构建失败
5. 后续开发为什么优先在 ubuntu-vm 里运行
```

## 当前 CMake 骨架

顶层文件：

```text
CMakeLists.txt
```

它当前做了几件事：

```text
1. 要求 CMake 最低版本为 3.16。
2. 定义项目名 CodeFixAgentMvp。
3. 使用 C++17。
4. 创建 codefix_mvp 可执行程序。
5. 把 backend/src 下的各个模块编译进 codefix_mvp。
6. 把 backend/include 加入头文件搜索路径。
```

核心目标是：

```cmake
add_executable(codefix_mvp ...)
```

这表示当前项目先生成一个命令行程序，而不是 Web 服务。这样可以先验证核心诊断闭环，避免一开始就被前端、数据库、HTTP 框架分散注意力。

## 为什么当前阶段适合在 ubuntu-vm 中运行

当前 `BuildRunner.cpp` 使用了 Linux / Unix shell 风格的命令：

```text
command -v
单引号路径
shell 重定向
```

这些写法在普通 Windows PowerShell 中不能稳定运行，但在 Ubuntu 虚拟机中是合理的。因此当前项目的实际开发和运行环境暂定为：

```text
开发运行环境：ubuntu-vm
连接方式：VS Code Remote SSH
学习记录位置：本地 docs/learning/
```

## 我这边当前遇到的连接问题

在当前 Codex shell 中执行：

```bash
ssh ubuntu-vm "hostname"
```

结果是无法解析 `ubuntu-vm`：

```text
ssh: Could not resolve hostname ubuntu-vm
```

这说明当前 shell 没有可用的 `Host ubuntu-vm` SSH alias，或者该 alias 只存在于 VS Code 的连接配置里。

## ubuntu-vm 工具链确认结果

用户已在 `ubuntu-vm` 的 VS Code SSH 终端中完成基础工具链检查。截图显示：

```text
hostname: zhilin-VMware-Virtual-Platform
pwd: /home/zhilin/projects
kernel: Linux 6.17.0-29-generic x86_64 GNU/Linux
cmake: /usr/bin/cmake
g++: /usr/bin/g++
git: /usr/bin/git
```

结论：

```text
ubuntu-vm 已具备当前 C++ MVP 所需的基础构建工具。
```

下一步需要确认 CodeFix-Agent 项目是否已经位于虚拟机的 `/home/zhilin/projects` 下。

## 你需要在 VS Code SSH 终端里执行的检查命令

请先用 VS Code 连接到 `ubuntu-vm`，打开远程终端，然后执行：

```bash
hostname
pwd
uname -a
command -v cmake || echo "cmake not found"
command -v g++ || echo "g++ not found"
command -v git || echo "git not found"
```

期望至少能看到：

```text
cmake 有路径
g++ 有路径
git 有路径
```

如果缺工具，可以在 Ubuntu 中安装：

```bash
sudo apt update
sudo apt install -y build-essential cmake git
```

## 把项目放到 ubuntu-vm 的建议方式

任选一种：

```text
方式一：用 VS Code 打开本地项目后，通过 Remote SSH 在虚拟机中 clone / copy 一份。
方式二：在 ubuntu-vm 中用 git 管理项目。
方式三：手动把当前目录同步到 ubuntu-vm 的工作目录。
```

建议虚拟机中的路径类似：

```text
~/code/codeFix
```

## 在 ubuntu-vm 中构建项目

进入项目目录后执行：

```bash
cmake -S . -B build
cmake --build build
```

如果构建成功，应该生成：

```text
build/codefix_mvp
```

## 本次 CMake 构建结果

用户已在 `ubuntu-vm` 中进入项目目录：

```text
/home/zhilin/projects/codefix-agent
```

并执行：

```bash
cmake -S . -B build
cmake --build build
```

截图显示配置阶段成功：

```text
The CXX compiler identification is GNU 13.3.0
Detecting CXX compile features - done
Configuring done
Generating done
Build files have been written to: /home/zhilin/projects/codefix-agent/build
```

截图显示编译阶段成功：

```text
Building CXX object ...
Linking CXX executable codefix_mvp
Built target codefix_mvp
```

结论：

```text
1. CMake 成功识别了 g++ 编译器。
2. CMake 成功生成了构建系统文件。
3. 项目中的多个 .cpp 文件已被分别编译成 .o 目标文件。
4. 最终链接生成了 codefix_mvp 可执行程序。
5. 第 1 阶段的 CMake 项目骨架验证已经通过。
```

## 运行 MVP 诊断闭环

继续执行：

```bash
./build/codefix_mvp run sample_project workspace/projects/sample_001
```

因为 `sample_project/src/main.cpp` 故意少了分号，所以这个命令预期会返回失败退出码。但这不是坏事，本项目就是要诊断构建失败。

重点看输出里是否包含：

```text
build_success=false
parsed_errors=1
report=<某个 diagnosis.md 路径>
```

然后查看报告：

```bash
cat workspace/projects/sample_001/reports/diagnosis.md
```

## 本次 MVP 运行结果

用户已在 `ubuntu-vm` 中执行：

```bash
./build/codefix_mvp run sample_project workspace/projects/sample_001
```

终端输出：

```text
[1/5] scanning project
[2/5] running cmake build
[3/5] parsing build log
[4/5] generating diagnoses
[5/5] writing report
build_success=false
parsed_errors=1
report=/home/zhilin/projects/codefix-agent/workspace/projects/sample_001/reports/diagnosis.md
```

这说明 CodeFix-Agent MVP 自身运行成功，并完成了完整诊断流程：

```text
1. 成功扫描 sample_project。
2. 成功执行 sample_project 的 CMake 构建。
3. 构建结果为失败，这是预期行为，因为 sample_project 故意少了分号。
4. 成功从构建日志中解析出 1 个错误。
5. 成功生成 Markdown 诊断报告。
```

这里的 `build_success=false` 不是 CodeFix-Agent 失败，而是被诊断项目 `sample_project` 构建失败。对于这个系统来说，构建失败正是要分析的输入。

下一步需要查看报告：

```bash
cat workspace/projects/sample_001/reports/diagnosis.md
```

## 本次诊断报告验证结果

用户已查看：

```bash
cat workspace/projects/sample_001/reports/diagnosis.md
```

报告内容包含以下部分：

```text
1. Project Scan
2. Build Result
3. Errors
4. Code context
5. Diagnosis
```

报告中的项目扫描结果：

```text
project_type: cmake
source_files: 2
header_files: 1
has_cmake: true
has_makefile: false
has_main: true
has_tests: false
```

报告中的构建结果：

```text
configure_exit_code: 0
build_exit_code: 2
success: false
```

含义：

```text
1. CMake 配置阶段成功。
2. 编译阶段失败。
3. 失败来自 sample_project 的源码错误，而不是 CodeFix-Agent 自身崩溃。
```

报告解析出的错误：

```text
file: /home/zhilin/projects/codefix-agent/sample_project/src/main.cpp
line: 9
column: 54
level: error
type: syntax_error
message: expected ';' before 'return'
```

报告中的源码上下文成功定位到：

```cpp
std::cout << "1 + 2 = " << add(1, 2) << std::endl
return 0;
```

诊断建议指出：

```text
在 std::cout 语句末尾添加分号。
```

结论：

```text
第 1 阶段已完成。当前 MVP 可以在 ubuntu-vm 中完成：
项目扫描 -> 构建执行 -> 日志解析 -> 上下文读取 -> 诊断生成 -> 报告输出。
```

## 本阶段完成标准

第 1 阶段完成时，应满足：

```text
1. ubuntu-vm 能进入项目目录。
2. cmake、g++、git 可用。
3. cmake -S . -B build 成功。
4. cmake --build build 成功生成 codefix_mvp。
5. codefix_mvp 能运行 sample_project。
6. workspace/projects/sample_001/reports/diagnosis.md 被生成。
```

## 下一步

请把你在 `ubuntu-vm` 中执行这些命令后的输出发给我。下一轮我会根据实际输出带你：

```text
1. 解释 CMake configure 阶段输出。
2. 解释 CMake build 阶段输出。
3. 如果编译失败，逐条定位原因。
4. 如果编译成功，继续分析 MVP 运行结果和生成的报告。
```

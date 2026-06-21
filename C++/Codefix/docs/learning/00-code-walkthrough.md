# 第 0 阶段代码导读

## 这批代码解决了什么问题

第 0 阶段代码先做了一个最小命令行闭环。它还不是完整 Web 平台，也没有数据库和真实 AI 模型，但已经把 CodeFix-Agent 最核心的业务流程串起来了：

```text
拿到一个 C/C++ 项目
  -> 判断它大概是什么工程
  -> 尝试构建它
  -> 保存构建日志
  -> 从日志里提取错误
  -> 根据错误位置读取源码上下文
  -> 生成一条可读诊断
  -> 写出 Markdown 报告
```

这一步的价值是先证明“诊断闭环可行”。后续 Web API、前端页面、数据库、任务队列都可以围绕这个闭环扩展。

## 程序入口

入口文件是：

```text
backend/src/main.cpp
```

它只支持一个命令：

```bash
codefix_mvp run <source_dir> <project_workspace>
```

例如：

```bash
./build/codefix_mvp run sample_project workspace/projects/sample_001
```

这里的两个参数含义是：

```text
source_dir：要诊断的 C/C++ 项目目录
project_workspace：本次诊断任务的工作目录，用来放 build、logs、reports
```

## main.cpp 的执行顺序

`main.cpp` 做的是“编排”，也就是把各个模块按顺序串起来：

```text
1. ProjectScanner 扫描项目结构
2. BuildRunner 执行构建并保存日志
3. LogParser 解析构建日志
4. CodeContextReader 读取错误附近代码
5. AgentService 生成诊断建议
6. ReportGenerator 生成 Markdown 报告
```

它自己不负责具体业务细节。这样设计是为了以后改成 Web API 时，可以复用这条链路，而不是重写一遍。

## Models.h：模块之间传什么数据

文件：

```text
backend/include/codefix/Models.h
```

这里定义了几个普通结构体，是模块之间传递数据的“合同”：

```text
ProjectScan：项目扫描结果
BuildResult：构建结果
BuildError：结构化编译错误
CodeContext：错误附近代码上下文
Diagnosis：诊断结果
```

为什么先用普通 `struct`？

```text
1. MVP 阶段简单直接。
2. 不提前绑定数据库或 Web 框架。
3. 后续要保存到 SQLite 时，这些字段可以直接映射成表字段。
```

## ProjectScanner：先看项目长什么样

文件：

```text
backend/src/ProjectScanner.cpp
backend/include/codefix/ProjectScanner.h
```

它负责扫描上传项目的结构，例如：

```text
是否有 CMakeLists.txt
是否有 Makefile
有多少 .cpp / .c / .cc / .cxx 文件
有多少 .h / .hpp 文件
是否有 main 函数
是否有 test / tests 目录
```

它不执行构建，只做轻量扫描。

这样设计的原因是：用户上传项目后，系统可以先快速展示“项目概况”，不必立刻运行高风险的构建命令。

## BuildRunner：真正执行构建

文件：

```text
backend/src/BuildRunner.cpp
backend/include/codefix/BuildRunner.h
```

它负责调用外部工具链：

```text
cmake -S source -B build
cmake --build build
```

并把日志写入：

```text
workspace/projects/<id>/logs/cmake-configure.log
workspace/projects/<id>/logs/cmake-build.log
```

如果找不到 `cmake`，当前代码会尝试用 `g++` 做兜底编译。

需要注意：当前实现偏 Linux / WSL 环境，使用了：

```text
command -v
单引号路径
shell 重定向
```

所以它更适合在 `ubuntu-vm` 中运行。

## LogParser：把日志变成结构化错误

文件：

```text
backend/src/LogParser.cpp
backend/include/codefix/LogParser.h
```

编译器日志通常是长文本，不适合直接给前端或报告使用。`LogParser` 做的事情是从文本中提取：

```text
错误文件
行号
列号
错误级别
错误类型
错误信息
原始日志片段
```

它目前主要识别这种格式：

```text
file.cpp:12:35: error: expected ';' before 'return'
```

然后根据错误消息做简单分类，例如：

```text
syntax_error
missing_header
undeclared_identifier
undefined_reference
multiple_definition
type_error
cmake_error
unknown_error
```

## CodeContextReader：读取错误附近的代码

文件：

```text
backend/src/CodeContextReader.cpp
backend/include/codefix/CodeContextReader.h
```

只知道错误日志还不够。用户和 AI 诊断都需要看到错误附近的源码。

这个模块根据 `BuildError` 里的文件和行号，读取前后若干行代码，并加上行号：

```text
  10 | int main() {
  11 |   std::cout << add(1, 2) << std::endl
  12 |   return 0;
```

如果错误来自 CMake 配置阶段，没有具体源码文件，它就返回空上下文。

## AgentService：当前是规则兜底诊断

文件：

```text
backend/src/AgentService.cpp
backend/include/codefix/AgentService.h
```

这个模块未来会接入真实大模型。但第 0 阶段先写成规则版本。

例如：

```text
如果 error_type 是 syntax_error
  -> 解释为语法错误
  -> 建议检查分号、括号、花括号、逗号
  -> 对 sample_project 给出“补分号”的建议
```

这样做的原因是：即使没有网络、没有模型 API，也能让完整诊断流程跑通。

## ReportGenerator：生成 Markdown 报告

文件：

```text
backend/src/ReportGenerator.cpp
backend/include/codefix/ReportGenerator.h
```

它把前面所有结果汇总成：

```text
workspace/projects/<id>/reports/diagnosis.md
```

报告内容包括：

```text
项目扫描结果
构建结果
错误列表
原始错误片段
代码上下文
诊断解释
修复建议
测试建议
```

这就是 MVP 阶段的最终输出。

## sample_project 是干什么的

目录：

```text
sample_project/
```

它是一个故意写错的 CMake C++ 项目。错误在：

```text
sample_project/src/main.cpp
```

问题是这一行末尾故意少了分号：

```cpp
std::cout << "1 + 2 = " << add(1, 2) << std::endl
```

这个错误用于稳定测试：

```text
构建失败是否能被捕获
错误日志是否能被解析
代码上下文是否能读出来
诊断报告是否能生成
```

## 你现在需要理解的主线

先不用纠结所有 C++ 细节，先抓住这条主线：

```text
main.cpp 是总指挥
Models.h 定义数据结构
ProjectScanner 看项目结构
BuildRunner 运行构建
LogParser 解析错误
CodeContextReader 找源码上下文
AgentService 生成解释和建议
ReportGenerator 写报告
sample_project 用来测试整个闭环
```

下一阶段我们会在 `ubuntu-vm` 里真正运行这条链路，然后边跑边解释每一步产生了什么文件、为什么这样设计。

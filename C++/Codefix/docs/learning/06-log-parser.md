# 第 6 阶段：LogParser 日志解析器

## 学习目标

第 5 阶段已经能把构建日志保存下来。第 6 阶段要做的是：把日志文本变成结构化错误。

也就是说，从：

```text
/path/main.cpp:9:54: error: expected ';' before 'return'
```

变成：

```text
file=/path/main.cpp
line=9
column=54
level=error
type=syntax_error
message=expected ';' before 'return'
```

这样后续模块才能继续工作：

```text
CodeContextReader 根据 file/line 读取源码上下文
AgentService 根据 type 生成诊断建议
ReportGenerator 把错误稳定展示出来
前端可以按错误类型筛选
```

## 本阶段新增 CLI 命令

```bash
./build/codefix_mvp parse-log fixtures/logs/syntax_error.log
```

输出类似：

```text
error_count=1
error.0.file=/workspace/sample/src/main.cpp
error.0.line=9
error.0.column=54
error.0.level=error
error.0.type=syntax_error
error.0.message=expected ';' before 'return'
```

这个命令只运行 `LogParser`，不执行构建、不生成报告。

## 本阶段覆盖的日志类型

新增 fixture：

```text
fixtures/logs/syntax_error.log
fixtures/logs/missing_header.log
fixtures/logs/undeclared_identifier.log
fixtures/logs/type_error.log
fixtures/logs/undefined_reference.log
fixtures/logs/cmake_error.log
fixtures/logs/multiple_definition.log
```

对应错误类型：

```text
syntax_error
missing_header
undeclared_identifier
type_error
undefined_reference
cmake_error
multiple_definition
```

## 解析规则

当前 `LogParser` 支持几类格式：

```text
file:line:column: level: message
file:line: level: message
CMake Error at file:line (...)
包含 undefined reference to 的链接错误
包含 multiple definition of 的链接错误
```

这还不是完整编译器日志解析器，但已经覆盖了 MVP 诊断链路中最常见的错误。

## 为什么用 fixture

构建日志来自外部工具，格式很容易因为编译器、CMake 版本、平台而变化。

fixture 的作用是固定几个关键样本：

```text
如果以后改 LogParser，至少不能破坏这些基础格式
如果以后接 clang++，可以继续新增 fixture
如果报告解析错了，可以先用 parse-log 单独定位
```

## CTest 验证

新增测试：

```text
logparser_syntax_error
logparser_missing_header
logparser_undeclared_identifier
logparser_type_error
logparser_undefined_reference
logparser_cmake_error
logparser_multiple_definition
```

每个测试都会运行：

```bash
codefix_mvp parse-log <fixture>
```

并断言输出中包含对应的：

```text
error.0.type=...
```

## 本阶段完成标准

```text
1. parse-log 命令可以独立运行。
2. 至少五种常见错误类型能被分类。
3. CMake Error 能被结构化为 cmake_error。
4. 链接错误能识别 undefined_reference 和 multiple_definition。
5. 原有 sample_project 诊断链路仍能生成报告。
6. CTest 全部通过。
```

## 下一阶段

下一阶段进入第 7 阶段：Code Context Reader。

重点会从“识别错误”转向“安全地读取错误附近源码”：

```text
路径是否属于 workspace/source
行号范围
上下文窗口大小
外部路径拒绝
```

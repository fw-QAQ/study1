# 第 8 阶段：Diagnosis Service 诊断服务

## 学习目标

前面阶段已经形成了这条链路：

```text
扫描项目 -> 执行构建 -> 解析日志 -> 读取源码上下文
```

第 8 阶段要做的是：把结构化错误和源码上下文转换成用户能理解的诊断建议。

也就是说，从：

```text
type=syntax_error
message=expected ';' before 'return'
context=第 9 行附近源码
```

生成：

```text
reason          为什么错
impact          这个错误影响什么
fix_suggestion  应该怎么修
suggested_code  代码或 CMake 修改方向
test_suggestion 修完后怎么验证
confidence      诊断置信度
```

## 为什么先做规则诊断

未来这个模块可以接 AI，但当前阶段先做本地规则兜底。

原因是：

```text
1. 本地开发和演示不能依赖外部模型一定可用。
2. 常见编译错误有稳定解释模板。
3. 规则输出可以作为未来 AI Adapter 的 fallback。
4. 先固定输出结构，后面接 HTTP API 和前端更容易。
```

## 本阶段增强的错误类型

`AgentService` 现在覆盖：

```text
syntax_error
missing_header
undeclared_identifier
type_error
undefined_reference
multiple_definition
cmake_error
unknown_error
```

其中第 8 阶段重点补强：

```text
type_error
multiple_definition
cmake_error 的项目扫描提示
```

## 新增 CLI 命令

```bash
./build/codefix_mvp diagnose-error syntax_error
```

输出类似：

```text
reason=...
impact=...
fix_suggestion=...
suggested_code=...
test_suggestion=...
confidence=high
```

这个命令只运行 `AgentService`，不执行构建，也不读取源码。

它的作用是让第 8 阶段可以独立验证诊断规则。

## 和完整链路的关系

完整诊断流程中，`DiagnosisService` 会这样调用：

```text
ProjectScanner::scan
BuildRunner::run
LogParser::parse
CodeContextReader::read
AgentService::diagnose
ReportGenerator::generate
```

第 8 阶段强化的是：

```text
AgentService::diagnose
```

它不关心命令怎么执行，也不关心日志怎么解析，只关心：

```text
输入：ProjectScan + BuildError + CodeContext
输出：Diagnosis
```

## 输出结构

当前 `Diagnosis` 结构是：

```text
error_reason
impact
fix_suggestion
suggested_code
test_suggestion
confidence
```

这种字段拆分比只返回一段自然语言更适合工程系统：

```text
报告可以分块展示
前端可以做固定布局
AI Adapter 可以按 schema 输出
测试可以断言某个字段是否稳定
```

## CTest 验证

新增测试：

```text
agentservice_syntax_error
agentservice_missing_header
agentservice_undeclared_identifier
agentservice_type_error
agentservice_undefined_reference
agentservice_multiple_definition
agentservice_cmake_error
```

每个测试都会运行：

```bash
codefix_mvp diagnose-error <error_type>
```

并断言输出包含关键建议或置信度。

## 本阶段完成标准

```text
1. diagnose-error 命令可以独立运行。
2. syntax_error 输出 high 置信度。
3. missing_header 输出 include path/CMake 建议。
4. undeclared_identifier 输出 namespace/include/declaration 建议。
5. type_error 输出类型不兼容建议。
6. undefined_reference 输出 target_sources 或链接建议。
7. multiple_definition 输出重复定义建议。
8. 完整诊断报告仍能生成 Diagnosis 区域。
9. CTest 全部通过。
```

## 下一阶段

下一阶段进入第 9 阶段：Report Generator。

重点会从“生成诊断内容”转向“把诊断内容组织成更可读、更可追溯的报告”：

```text
报告模板
项目扫描摘要
构建命令和日志路径
错误列表
源码上下文
诊断建议
```

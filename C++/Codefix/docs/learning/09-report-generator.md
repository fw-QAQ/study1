# 第 9 阶段：ReportGenerator 诊断报告生成器

## 学习目标

前面阶段已经能得到这些结构化结果：

```text
ProjectScan      项目结构
BuildResult      构建命令、日志和退出码
BuildError       结构化错误
CodeContext      错误附近源码
Diagnosis        诊断建议
```

第 9 阶段要做的是：把这些结果组织成一份可阅读、可复盘、可提交的 Markdown 报告。

报告不是简单把字段堆出来，而是要回答：

```text
这次任务总体结果是什么
项目长什么样
执行了什么构建命令
错误有哪些
每个错误的源码上下文是什么
系统建议怎么修
下一步应该先做什么
```

## 本阶段报告结构

报告现在包含：

```text
Task Summary
Table Of Contents
Project Scan
Build Evidence
Error Index
Error Details
Recommended Next Steps
```

### Task Summary

用于快速判断：

```text
report_version
workspace
build_success
parsed_errors
diagnoses
primary_log
```

### Build Evidence

用于保留构建证据：

```text
builder
timeout_seconds
configure_command
build_command
configure_exit_code
build_exit_code
configure_log
build_log
```

这些字段让报告读者知道系统真实执行了什么命令，而不是只看到一句“构建失败”。

### Error Index

错误索引是一张表：

```text
# | Type | Location | Confidence | Message
```

它的作用是让用户快速扫一眼：

```text
有几个错误
分别是什么类型
在哪里
诊断置信度如何
```

详细源码和诊断仍放在 `Error Details`。

### Recommended Next Steps

报告末尾给出任务级下一步建议：

```text
构建成功时：继续跑测试或检查 warning
构建失败且有错误时：先修第一个高置信度错误
构建失败但没有结构化错误时：直接看原始日志，并补 LogParser fixture
```

## 新增 CLI 命令

```bash
./build/codefix_mvp report-demo workspace/projects/report_demo
```

这个命令只运行 `ReportGenerator`，使用固定的样例数据生成报告。

输出类似：

```text
report=.../reports/diagnosis.md
report_sections=ok
```

它不执行构建、不解析日志。存在这个命令的原因是让报告模板可以单独测试。

## 为什么仍然使用 Markdown

当前阶段选择 Markdown，而不是直接做 HTML 或前端页面。

原因是：

```text
Markdown 易读
可以直接提交比赛材料
可以被前端渲染
可以很容易转 HTML
可以用文本测试检查章节
```

后续进入前端阶段时，既可以继续渲染 Markdown，也可以把同一批结构化数据改成 JSON API。

## CTest 验证

新增测试：

```text
reportgenerator_demo
```

它会运行：

```bash
codefix_mvp report-demo <workspace>
```

并断言输出包含：

```text
report_sections=ok
```

这代表报告中至少包含关键章节：

```text
Task Summary
Build Evidence
Error Index
Recommended Next Steps
```

## 本阶段完成标准

```text
1. report-demo 命令可以独立生成报告。
2. 报告包含任务摘要和目录。
3. 报告包含构建证据和日志路径。
4. 报告包含错误索引。
5. 报告包含错误详情、源码上下文和诊断建议。
6. 报告包含推荐下一步。
7. 完整诊断链路仍能生成新格式报告。
8. CTest 全部通过。
```

## 下一阶段

下一阶段进入第 10 阶段：Test Generation And Execution。

重点会从“报告诊断结果”进入“生成并执行基础测试”：

```text
识别简单函数
生成测试样例
接入 CTest
解析测试结果
把测试建议写回报告
```

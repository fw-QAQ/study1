# 00.5 阶段：产品边界重构与多 Agent 架构补充

## 本阶段目标

这一阶段不是继续写功能代码，而是先把项目边界重新讲清楚。

前面的阶段把 CodeFix-Agent 做成了一个可以运行的 C/C++ 构建诊断平台：它能导入项目、扫描目录、执行构建、解析日志、读取源码上下文、生成诊断报告，并补充测试流转接口。

现在你的新目标扩大了：

```text
用户输入一个故障
  ↓
系统识别故障类型
  ↓
检索知识库中的排查经验
  ↓
Agent 规划排查步骤
  ↓
调用只读工具收集证据
  ↓
汇总证据链
  ↓
生成诊断报告
```

所以 CodeFix-Agent 不再只是“修语法报错的工具”，而是要演进成一个“工程故障诊断 Agent 平台”。

## 新旧定位对比

| 维度 | 原来的定位 | 重构后的定位 |
| --- | --- | --- |
| 输入 | C/C++ 项目路径 | 项目路径、故障描述、告警事件 |
| 场景 | 编译失败、测试生成 | Redis OOM、接口 5xx、数据库慢查询、构建失败 |
| 核心能力 | 构建日志解析 + 代码上下文诊断 | RAG 检索 + Agent 规划 + 只读工具取证 + 证据链报告 |
| 架构形态 | C++ 模块化单体 | 先保持模块化单体，再逐步拆出任务、Skill、RAG、工具执行、证据服务 |
| 当前成果 | code_build_diagnosis | 作为第一个诊断 Skill 保留 |

这里最重要的一点是：前面做的 C/C++ 构建诊断没有废掉，它会变成第一个正式诊断域：

```text
code_build_diagnosis
```

以后 Redis OOM、接口 5xx、数据库慢查询会按同样的框架扩展成新的诊断域。

## 参考的多 Agent 思路

你提到的 `mutil-rag-agent` 属于 AIOps / RAG / Multi-Agent 故障诊断项目，它的核心思想可以概括为：

```text
故障输入
  ↓
Skill Router 选择诊断技能
  ↓
Planner 生成排查计划
  ↓
RAG 检索知识与 SOP
  ↓
工具执行器调用只读工具
  ↓
Evidence Store 保存证据
  ↓
RCA Judge 判断根因
  ↓
Report Agent 生成报告
```

我们不会一开始完整照搬它的微服务复杂度，因为当前项目还处在学习和第一版产品验证阶段。更合理的路线是：

```text
先在当前 C++ 后端里抽象 Task / Skill / ToolCall / Evidence / Report
  ↓
再接入本地 RAG 知识库
  ↓
再接入只读工具
  ↓
最后再考虑队列、Worker、数据库和真正微服务拆分
```

这样既能保留前面已经跑通的代码，又不会一上来把项目变成难以理解的大系统。

## 新架构里的核心概念

### DiagnosisTask

一次诊断任务。

它不关心输入来自哪里，可以来自前端表单、接口请求、告警系统，也可以来自当前的 C/C++ 项目导入流程。

示例：

```json
{
  "task_id": "task_001",
  "domain": "redis_oom_diagnosis",
  "input_text": "Redis 内存持续上涨，接口 5xx 增多",
  "status": "running"
}
```

### Skill / Playbook

Skill 是某一类故障的诊断能力，Playbook 是这类故障的标准排查步骤。

示例：

```text
code_build_diagnosis
redis_oom_diagnosis
api_5xx_diagnosis
db_slow_query_diagnosis
generic_oncall_diagnosis
```

这样设计的原因是：不同故障需要的知识、工具和证据不同。把它们拆成 Skill，可以避免一个巨大的 Agent 同时处理所有事情。

### RAG Knowledge Service

RAG 知识库负责检索排查经验、SOP、错误模式和历史案例。

它不直接给最终答案，而是给 Planner 和 RCA Judge 提供参考材料。

这样设计的原因是：故障诊断不能只靠大模型猜测，必须让模型看到可引用的知识来源。

### ToolCall

一次只读工具调用记录。

示例：

```json
{
  "tool": "redis.info.memory",
  "args": {
    "target": "redis-prod-01"
  },
  "readonly": true,
  "status": "success"
}
```

这样设计的原因是：排障工具可能连接 Redis、数据库、日志系统、Prometheus、构建环境等外部系统，必须记录调用了什么、为什么调用、结果是什么。

### Evidence

证据是报告可信度的核心。

示例：

```text
E1: Redis used_memory 接近 maxmemory。
E2: evicted_keys 在 10:00 后快速增长。
E3: 接口 5xx 在 10:03 后明显升高。
```

这样设计的原因是：诊断报告不能只写“可能是 Redis OOM”，还要说明这个判断来自哪些工具结果、日志片段和知识库材料。

## 与当前代码的映射关系

目前已经完成的 C/C++ 构建诊断链路，可以映射到新架构：

| 当前模块 | 新架构角色 |
| --- | --- |
| ProjectScanner | code_build_diagnosis 的扫描工具 |
| BuildRunner | code_build_diagnosis 的构建工具 |
| LogParser | code_build_diagnosis 的日志解析工具 |
| CodeContextReader | code_build_diagnosis 的证据上下文读取工具 |
| AgentService / DiagnosisService | Planner / RCA Judge 的早期形态 |
| ReportGenerator | Report Agent 的早期形态 |
| WorkspaceService | Task Workspace / Artifact Store 的早期形态 |

所以我们接下来不是推翻重写，而是把这些模块向通用诊断框架靠拢。

## 本阶段产物

本阶段补充了三类架构材料：

```text
系统架构设计.md
  说明 V2.0 的整体架构、诊断域、服务边界、数据模型和演进路线。

项目流程图.md
  用流程图描述通用诊断流程、微服务多 Agent 架构、当前 CodeBuild 流程和 Redis OOM 示例。

README.md / 第一版架构.md
  保留旧版内容，但明确说明旧版本是 V1 历史定位，当前目标已经升级到 V2。
```

## 你需要理解的重点

这次重构的关键不是“多加几个页面”或者“多写几个接口”，而是把项目抽象成：

```text
Task
Skill
Plan
ToolCall
Evidence
Report
```

只要这六个概念稳定，后面新增 Redis、API、数据库、日志、指标、网络等诊断能力时，就不需要每次重新设计一套流程。

## 给你的复盘任务

请你先不用写代码，只做一次架构理解复盘。

从下面三个故障域里选一个：

```text
Redis OOM
接口 5xx
数据库慢查询
```

然后写下：

```text
1. 这个故障最少需要收集哪 3 类证据？
2. 每类证据可以通过什么只读工具获取？
3. 最终报告里应该如何证明根因，而不是只写一个猜测？
```

如果你不确定怎么选，我建议先选 `Redis OOM`，因为它的证据比较直观，适合作为第一个非代码诊断 Skill。

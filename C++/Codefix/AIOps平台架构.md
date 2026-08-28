# CodeFix-Agent AIOps 平台架构 V3.0

> 状态：目标架构已确认，实施已完成 Stage 79 单机 FastAPI BFF 纵向切片。
>
> 本文描述 Stage 78 及之后的目标形态。FastAPI 单机 BFF 已在 Stage 79 接入；Redis Streams、
> Stage 81 已提供可选 Milvus 索引适配、原子 alias 发布和 BM25 降级，但默认生产切换尚未批准；
> Stage 82-A/B/C/D 已提供默认关闭的 reranker 合同、本地基线、受限 API adapter、低基数在线指标、
> Hybrid 对照评测与冻结质量门禁；当前门禁为 `insufficient_evidence`，只有显式配置才会接入在线 RRF
> 之后。Stage 84 已把 PostgreSQL 全局槽、双租约 heartbeat、正式事实事务双围栏与低基数运行指标
> 接入持久 Worker。现行 C++ Agent Kernel、状态机、只读工具、
> EvidenceStore、PostgreSQL Repository 和 Agent Workbench 继续作为迁移基础。
> Stage 85-A 已冻结九维生产准入合同；当前证据检查点为 `BLOCKED`。Stage 84 的技术验收足以继续演示
> 和受控测试，但代表性质量、V3 安全、跨主机韧性、目标容量/长稳、成本、回滚及签名 provenance 仍待
> 85-B/C/D 补齐。
> Stage 85-B 已确认当前每个故障域只有 1 条 synthetic fixture，不能形成生产质量结论；同时开放
> `SEC85-001`（无真实构建进程隔离，Critical）和 `SEC85-002`（任意服务器本地导入，High）。因此
> 质量为 `insufficient_evidence`，安全为 `BLOCKED`，85-C/D 不能绕过这两项结论。

## 一、产品定位

CodeFix-Agent 的目标产品是：

```text
面向软件工程与运维场景的、证据约束型 AIOps 故障诊断 Agent 平台
```

用户只需要描述故障，例如：

```text
Redis 内存持续上涨并伴随接口 5xx，请帮我定位原因。
```

平台自动完成：

```text
故障路由
  -> 混合 RAG 检索
  -> Agent 规划只读排查步骤
  -> 调用受策略约束的只读工具
  -> 持久化可审计证据
  -> 规则与大模型共同参与正式 RCA
  -> Verifier 裁决
  -> 输出带证据链的中英文诊断报告
```

首批正式诊断域：

- `redis_oom_diagnosis`
- `api_5xx_diagnosis`
- `db_slow_query_diagnosis`
- `code_build_diagnosis`

## 二、架构目标与非目标

### 目标

- 使用 FastAPI 提供平台级 REST、SSE、认证和前端 BFF。
- 保留已经验证的 C++ Agent Kernel，不重写状态机、工具策略和证据链。
- 使用 PostgreSQL 保存任务、状态、租约、证据、报告和 outbox，作为唯一正式事实源。
- 使用 Redis Streams 完成跨进程任务和事件的至少一次投递。
- 使用 BM25 与向量双路召回、RRF 融合和 reranker 精排。
- 让 Milvus 成为 `IVectorKnowledgeIndex` 的可替换生产适配器，而不是核心依赖。
- 使用全局执行槽限制所有 Worker 的诊断并发，并通过 fencing token 阻止旧 Worker 写入。
- 允许大模型在严格证据约束下参与正式 RCA；模型故障时自动回退到规则结论。
- 将中文报告作为正式报告的派生产物，翻译不得修改根因和证据事实。

### 非目标

- 不把现有 C++ 内核一次性重写为 Python。
- 不让 FastAPI、Redis 或 Milvus成为第二套任务事实源。
- 不承诺消息或工具执行的物理 exactly-once；采用至少一次投递、幂等处理和写入围栏。
- 不允许 Agent 自由调用未经过 Skill、Schema 和 Policy 批准的工具。
- 不在本阶段实现自动修复、重启、扩容、写 SQL 或其他高风险动作。
- 不因为组件接通就自动声明生产可用；生产准入由 Stage 85 单独验证。

## 三、从 Stage 77 继承的能力

| 能力 | 当前实现 | V3 处理方式 |
| --- | --- | --- |
| Agent 状态与有限循环 | `AgentState`、`ReadOnlyAgentRuntime` | 原样保留并进入 C++ Agent Kernel |
| 任务状态机 | `DiagnosisTaskManager` | 继续作为正式状态迁移所有者 |
| Durable Worker | `DiagnosisWorker` + `IDiagnosisQueue` | 保留执行语义，新增 Streams 投递适配器 |
| Pending 回收与 DLQ | SQLite/PostgreSQL 租约队列 | 保留 PostgreSQL 状态，映射 Streams PEL/DLQ |
| PostgreSQL 多实例事实库 | `PostgresDiagnosisRepository` | 继续作为生产事实源 |
| RAG | BM25 + Vector + weighted RRF | 增加 Milvus 与 reranker，不删除 BM25 |
| 工具安全 | `ToolExecutor`、Skill allowlist、风险等级 | 保留为所有本地和远端工具的唯一执行边界 |
| 证据链 | `EvidenceStore`、ToolCall provenance | 保留为正式 RCA 的信任边界 |
| Agent 场景 | Redis OOM、C++ Linker | 继续扩展 API 5xx 和 DB 慢查询 Profile |
| 模型治理 | `IModelGateway`、预算、熔断、脱敏 | Stage 78 扩展为正式 RCA 与报告本地化双用途 |
| 前端 | Stage 77 Agent Workbench | FastAPI BFF 接入后继续复用 |

## 四、总体架构

```mermaid
flowchart TB
    subgraph Client["访问层"]
        UI["Agent Workbench"]
        SDK["CLI / SDK / OnCall Integration"]
    end

    subgraph Platform["Python 平台层"]
        FastAPI["FastAPI Platform API<br/>REST / SSE / Auth / BFF"]
        RagApi["RAG Application Module<br/>BM25 / Milvus / Reranker"]
        Relay["PostgreSQL Outbox Relay"]
    end

    subgraph Delivery["投递层"]
        CommandStream["Redis Stream<br/>codefix:diagnosis:commands"]
        EventStream["Redis Stream<br/>codefix:diagnosis:events"]
        DlqStream["Redis Stream<br/>codefix:diagnosis:dlq"]
    end

    subgraph Core["C++ Agent 执行层"]
        InternalApi["Internal Control API"]
        Worker["Agent Worker Consumer Group"]
        Slot["Global Execution Slot Lease"]
        Kernel["Agent Diagnosis Kernel"]
        Router["Skill Router / Profiles"]
        Planner["Planner / Verifier"]
        Tools["ToolExecutor<br/>Read-only Policy"]
        Evidence["EvidenceStore"]
        RCA["Rule + Evidence-bound Model RCA"]
        Report["Canonical Report Generator"]
    end

    subgraph Data["事实与知识基础设施"]
        PG[("PostgreSQL<br/>Facts / Lease / Slot / Outbox")]
        Milvus[("Milvus<br/>Vector Index")]
        Artifact[("Artifact Store<br/>Logs / Raw Outputs / Reports")]
    end

    UI --> FastAPI
    SDK --> FastAPI
    FastAPI --> InternalApi
    InternalApi --> PG
    PG --> Relay
    Relay --> CommandStream
    CommandStream --> Worker
    Worker --> Slot
    Slot --> PG
    Worker --> Kernel
    Kernel --> Router
    Router --> Planner
    Planner --> RagApi
    RagApi --> Milvus
    Planner --> Tools
    Tools --> Evidence
    Evidence --> RCA
    RCA --> Report
    Tools --> Artifact
    Report --> Artifact
    Evidence --> PG
    Report --> PG
    PG --> EventStream
    EventStream --> FastAPI
    Worker -. "重试耗尽" .-> DlqStream
```

## 五、进程与职责边界

### 1. FastAPI Platform API

负责：

- 对外 REST、SSE 和后续 Webhook。
- 用户、租户、认证、授权、请求限流和前端 BFF。
- 将外部 DTO 转换为稳定的内部任务命令。
- 查询任务、证据、报告和低敏感度运行状态。
- 对 SSE 事件做授权过滤和断线重放。

不负责：

- 直接执行诊断工具。
- 生成或修改 RuntimeEvidence。
- 自行推进正式任务状态机。
- 绕过 C++ `Verifier` 发布根因。
- 把 Redis Stream 消息当成最终状态。

迁移初期，FastAPI 通过回环或受保护内部网络调用 C++ Internal Control API；
`DiagnosisTaskManager` 仍是任务状态的唯一写入所有者。以后只有通过独立迁移和兼容性验证，
才允许移动该所有权。

### 2. RAG Application Module

RAG 模块优先与 FastAPI 使用同一个 Python 包，但保持独立应用端口，后续可单独部署。
它负责：

- 统一知识切块和索引 manifest。
- BM25 候选召回。
- Milvus 向量候选召回。
- RRF 融合、去重和 Skill scope 再校验。
- reranker 精排。
- 返回带完整来源的 `KnowledgeReference`。

C++ 内核通过 `IKnowledgeRetriever` 的远端适配器访问它，并保留本地 BM25 作为降级路径。

### 3. C++ Agent Diagnosis Kernel

继续拥有：

- `DiagnosisTaskManager` 和正式状态迁移。
- `SkillRouter`、Agent Profile 和 Planner。
- `ToolExecutor`、工具风险策略和审计。
- `EvidenceStore` 和运行事实校验。
- `RootCauseAnalyzer`、正式模型候选准入和 `Verifier`。
- `DiagnosisReportGenerator` 和正式报告事实校验。

FastAPI、RAG 服务或模型均不能直接写这些正式事实。

### 4. Agent Worker

Worker 使用 Redis Consumer Group 接收任务，但执行前必须在 PostgreSQL 中获得：

- 当前任务租约。
- 当前 attempt number。
- 一个全局执行槽。
- 单调递增的 fencing token。

任何一项获取失败都不能开始工具调用。每次写任务状态、ToolCall、Evidence 或报告时，
Repository 都要验证租约和 fencing token。

## 六、事实所有权

| 数据 | 唯一正式所有者 | 存储 | Redis 中的角色 |
| --- | --- | --- | --- |
| Task / status | `DiagnosisTaskManager` | PostgreSQL | 只传递 task ID |
| AgentState / Plan | C++ Agent Kernel | PostgreSQL | 可发布变更提示 |
| ToolCall | `ToolExecutor` + Repository | PostgreSQL | 不保存完整事实 |
| RuntimeEvidence | `EvidenceStore` + Repository | PostgreSQL + artifact | 不允许模型或 API 写入 |
| KnowledgeReference | RAG 模块生成、Kernel 校验 | PostgreSQL | 不作为消息权威 |
| RootCauseHypothesis | RCA Coordinator | PostgreSQL | 只发布状态提示 |
| canonical report | `DiagnosisReportGenerator` | PostgreSQL + artifact | 不存正文 |
| localized report | `IReportLocalizer` | artifact + metadata | 不改变 canonical report |
| command delivery | Outbox Relay | PostgreSQL outbox + Redis Stream | Redis 承载投递 |
| DLQ 状态 | Repository | PostgreSQL | Redis 保存运维副本 |

PostgreSQL 是可恢复的正式事实源。Redis、Milvus、SSE 和前端缓存都可以重建，不能反向覆盖
PostgreSQL 中的任务与证据事实。

## 七、任务提交与执行流程

```mermaid
sequenceDiagram
    participant U as User
    participant F as FastAPI
    participant C as C++ Control API
    participant P as PostgreSQL
    participant R as Outbox Relay
    participant S as Redis Streams
    participant W as Agent Worker
    participant K as Agent Kernel

    U->>F: POST diagnosis task
    F->>C: validated internal command
    C->>P: transaction: Pending Task + created event + outbox
    C-->>F: 202 + task_id
    R->>P: claim unpublished outbox row
    R->>S: XADD command(task_id, command_id)
    R->>P: mark outbox published
    W->>S: XREADGROUP
    W->>P: acquire task lease + global slot + fencing token
    W->>K: run task
    K->>P: fenced state/evidence/report commits
    K-->>W: terminal result
    W->>S: XACK
    P-->>F: replayable task events
    F-->>U: SSE progress and result
```

任务创建和 outbox 必须在同一个 PostgreSQL 事务中完成。禁止出现“先写 PostgreSQL、再直接
XADD”而没有 outbox 的双写流程。

## 八、Redis Streams 可靠投递

### Stream 与 Consumer Group

建议的逻辑名称：

```text
codefix:diagnosis:commands
  group: codefix-agent-workers

codefix:diagnosis:events
  group: codefix-platform-events

codefix:diagnosis:dlq
```

消息只携带有界标识和追踪信息：

```text
message_id
command_id
task_id
task_version
enqueued_at
trace_id
```

故障描述、证据正文、工具输出、凭据和报告正文不得复制到 Stream。

### 幂等与恢复

- 重复消息是正常情况，Worker 必须按 `command_id + task_id` 幂等。
- Worker 必须先读取 PostgreSQL 任务终态；已完成任务直接 ACK。
- `XPENDING`/`XAUTOCLAIM` 只负责重新交付，不能替代 PostgreSQL 租约。
- 旧 Worker 即使恢复，也会因 fencing token 过期而无法写入。
- 达到 `max_attempts` 后，PostgreSQL 原子写 `Failed/dead_letter` 和 TaskEvent，再投递 DLQ 运维副本。
- Redis 不可用时，已提交 PostgreSQL 的任务保留在 outbox；是否继续接收新任务由容量策略决定。

## 九、全局执行槽

全局执行槽由 PostgreSQL 管理，避免 Redis 丢失或主从切换造成超额执行。

逻辑模型：

```text
execution_slot
  slot_id
  lease_owner
  task_id
  fencing_token
  lease_expires_at
  updated_at
```

规则：

- 所有 Worker 共享固定数量的 slot 行。
- 使用行锁和 `SKIP LOCKED` 领取空闲或过期槽。
- fencing token 每次重新领取都单调递增。
- Worker 按租约周期三分之一续租任务和执行槽。
- Task、ToolCall、Evidence 和 Report 写入必须携带当前 fencing token。
- 续租失败立即停止后续工具调用；当前结果不得再提交为正式事实。
- 模型、MCP 和数据库连接仍保留各自更细粒度的局部准入预算。

### Stage 84-A/B/C/D 当前实现

应用层已新增 `IExecutionSlotRepository` 与 `ExecutionSlotLease`，明确槽、任务、owner 和单调
fencing token 的领取、续租、释放及校验合同。84-B 已实现 PostgreSQL 固定容量元数据与连续槽行，
以数据库时间和 `FOR UPDATE SKIP LOCKED` 协调多连接；容量配置不一致、过期/伪造 token 均失败
关闭。84-C 已接入持久 Worker：饱和时持有并续租 task lease、延迟启动 Agent/工具，获得槽后运行
task/slot 双 heartbeat，并在正常、异常或排空停机路径释放容量。84-D 已让 PostgreSQL 正式事实事务
按固定顺序锁定 task 与 slot 行并原子校验两份租约，同时发布无动态身份标签的健康和 Prometheus 指标；
stale-writer 与独立进程崩溃回收均已通过。生产准入仍由 Stage 85 单独判定。

## 十、混合 RAG 与 reranker

```mermaid
flowchart LR
    Q["Task + Skill + Agent State"] --> Scope["Skill Scope Guard"]
    Scope --> BM25["BM25 top-N"]
    Scope --> Vector["Milvus Vector top-N"]
    BM25 --> Fusion["Weighted RRF + Dedup"]
    Vector --> Fusion
    Fusion --> Guard["Scope / Provenance Revalidation"]
    Guard --> Reranker["Cross-encoder / API Reranker"]
    Reranker --> Final["KnowledgeReference top-K"]
```

新增端口：

```text
IKnowledgeReranker
  NoOpKnowledgeReranker
  CrossEncoderKnowledgeReranker
  ApiKnowledgeReranker

IVectorKnowledgeIndex
  InMemoryVectorKnowledgeIndex
  PgVectorKnowledgeIndex
  MilvusVectorKnowledgeIndex
```

每条候选必须保存：

- `chunk_id`、`document_id`、`section` 和 `knowledge_scope`。
- 语料 fingerprint、index generation 和 embedding model。
- lexical rank、vector rank、fusion rank 和 reranker score。
- 最终入选或拒绝原因。

降级顺序：

```text
BM25 + Milvus + reranker
  -> BM25 + Milvus + RRF
  -> BM25 only
```

Milvus、Embedding 或 reranker 故障不能让已有 BM25 知识路径整体不可用。是否把 Milvus 设为
默认后端，必须由相同语料、相同查询和相同过滤条件下的 Recall@K、MRR、nDCG、p95 延迟和容量
基准决定。

## 十一、Agent、工具与证据链

通用 Agent Loop：

```text
Goal
  -> SkillRouter
  -> RAG Planner Context
  -> Planner proposal
  -> Schema + Skill + Policy validation
  -> ToolExecutor
  -> ToolCall audit
  -> RuntimeEvidence
  -> Observation binding
  -> Verifier
  -> Continue or Stop
```

只有成功、非 dry-run、同任务且审计产物存在的 ToolCall 才能生成 RuntimeEvidence。
KnowledgeReference、模型文本和 Planner 文字都不是 RuntimeEvidence。

首批运维工具保持只读：

- Redis INFO、SLOWLOG、只读配置查询。
- HTTP 健康检查、指标和受限响应摘要。
- 日志和 Trace 摘要查询。
- 数据库慢日志、只读 EXPLAIN、锁和连接查询。
- 主机和容器的只读状态查询。

## 十二、正式模型 RCA 与中文报告

Stage 78 引入两个彼此独立的模型用途：

```text
root_cause_analysis
report_localization
```

正式 RCA 流程：

```text
规则候选
  + Evidence-bound Model Candidates
  -> evidence contract validation
  -> RootCauseAnalyzer
  -> Verifier
  -> canonical DiagnosisReport
```

模型只能提出引用当前任务真实 evidence ID 的候选；非法 JSON、未知证据、跨任务证据、超时、
预算拒绝或 provider 故障均回退到规则候选。模型不能创建证据、调用工具或决定任务成功。

### Stage 78 当前实现

当前 Generic Agent Runtime 已接入共享 `FormalRcaCoordinator`。领域 Profile 只生成规则候选；协调器
要求同任务、实际调用、已审计、非 dry-run 的 RuntimeEvidence，默认至少 2 条证据且每任务最多 2 次
模型尝试。模型批次在进入 RootCauseAnalyzer 前重新校验来源、数量、长度和每一个 evidence ID；整个
批次只要有一项不合法，就完整回退到原始规则候选。

`ModelRcaAuditRecord` 随 AgentState 和规范报告只追加保存结果类别、计数、延迟与预算估算。模型 prompt、
响应正文和 provider 凭据不进入该审计。服务必须同时提供 `--model-config` 和
`--enable-model-assisted-rca` 才启用正式模型 RCA，默认仍为 Rule-Only。Stage 78-B 使用确定性测试替身
验证编排，没有把一次外部 provider 调用当作本阶段通过条件。

Stage 78-C 已在规范报告成功落盘后接入 `ReportLocalizationPublisher`。发布器用源 SHA-256 绑定任务目录
中的 `report.md`，允许独立 `report_localization` gateway 提交严格 JSON 翻译，并校验标题顺序、ID、数值、
时间戳、路径、命令、代码块和机器元数据完全不变。非法翻译、provider/预算/熔断失败或未配置模型时，
使用不改动态事实的确定性中文回退。派生写入和元数据写入采用原子发布，失败不改变规范报告。

正式产物：

```text
report.json
report.md
```

派生产物：

```text
report.zh-CN.md
report.zh-CN.meta.json
```

中文翻译必须绑定 `source_report_sha256`，并保持 hypothesis ID、evidence ID、分数、路径、命令、
时间戳和代码块不变。翻译失败不得修改或阻断正式报告。

## 十三、API 边界

FastAPI 对外保持面向资源的接口；迁移期优先兼容 Stage 76/77 已有路径：

```text
POST /api/agent/tasks
GET  /api/agent/tasks/{task_id}
GET  /api/agent/tasks/{task_id}/state
GET  /api/agent/tasks/{task_id}/events/stream
GET  /api/agent/tasks/{task_id}/evidence
GET  /api/agent/tasks/{task_id}/report?locale=zh-CN
```

FastAPI 与 C++ Internal Control API 之间使用版本化路径、请求体上限、超时和服务身份认证。
Stage 79 将外部 Bearer 作为“原调用者身份”单独转发，并由既有 C++ `ApiGateway` 再次执行 scope、限流
和审计；它不会被转换成内部无限权限凭据。内部服务 token 只证明 FastAPI 身份，不能替代 Bearer。
当前内部接口只监听回环，尚未开放私有网络跨主机部署。

Stage 79 已实现的公开资源包括 Skill、任务、state/plan/knowledge/tools/evidence/events、SSE、规范报告和
`?locale=zh-CN`。中文查询仍由 C++ 校验源/目标摘要和不可变事实；FastAPI 没有任务、证据、RCA 或报告表。
内核不可达或超时时分别收敛为 503/504，平台不生成替代事实。

## 十四、安全边界

- 默认工具风险为 `readonly`；未知风险和未知参数失败关闭。
- FastAPI、C++、RAG、Redis、PostgreSQL 和 Milvus 使用不同服务身份和最小权限。
- 模型、Embedding、reranker 和内部服务 endpoint 都需要协议与 Host allowlist。
- 故障描述、日志和证据进入模型前执行脱敏和体积限制。
- Redis Stream 不保存敏感正文；SSE 只返回当前主体有权读取的任务事件。
- Milvus collection 必须按租户、环境或知识 scope 隔离，并在返回后再次校验 scope。
- 所有模型输出、RAG 引用和工具结果保持来源区分，禁止把知识或推测显示为运行证据。
- 当前构建和测试执行仍不等于真实进程沙箱；没有完成隔离前不得扩展自动修复能力。

## 十五、部署形态

### 本地学习与开发

```text
Agent Workbench
FastAPI 单实例
C++ Core 单实例
SQLite 或本地 PostgreSQL
本地 BM25 + InMemory Vector
无 Redis/Milvus 也能运行
```

### 受控集成环境

```text
FastAPI
C++ Control API + Worker
PostgreSQL
Redis Streams
BM25 + pgvector 或 Milvus
可选 reranker 和模型 RCA
```

### 生产目标

```text
FastAPI replicas
C++ Worker replicas
PostgreSQL HA
Redis Streams HA
Milvus cluster
独立 reranker/model gateway
集中指标、日志、Trace 与告警
```

开发环境不强制安装全部生产依赖。每个外部组件必须通过显式配置启用，并有健康状态、超时、
容量限制和可验证降级路径。

## 十六、可观测性

关键指标使用低基数固定标签：

- API 接收、拒绝、延迟和 SSE 连接。
- outbox pending、发布失败和最大滞留时间。
- Redis Stream lag、PEL 数量、claim、ack 和 DLQ。
- Worker active、lease renewal、fencing rejection 和任务耗时。
- 全局 slot active、available、renewal failure 和 wait time。
- BM25、Vector、Fusion、reranker 的命中、延迟和降级。
- ToolCall 成功、策略拒绝、超时和证据生成率。
- 模型 RCA accepted、abstained、fallback 和 invalid evidence。
- 报告本地化 accepted、deterministic fallback 和 validation rejected。

指标标签不能包含 task ID、用户输入、工具参数、URL、知识正文、模型文本或凭据。

## 十七、实施路线

| 阶段 | 目标 | 主要结果 |
| --- | --- | --- |
| 78 | 正式模型 RCA 与中文本地化 | 已完成契约、正式编排、摘要绑定的中文派生发布与确定性回退 |
| 79 | FastAPI Platform API | 已完成兼容现有 API 的单机 BFF 纵向切片，C++ 仍拥有正式事实 |
| 80 | Redis Streams 投递 | Outbox Relay、Consumer Group、PEL 回收、DLQ 和幂等 |
| 81 | Milvus RAG Adapter | 已完成可替换适配、generation alias、隔离、BM25 降级与公平评测；生产默认切换未批准 |
| 82 | Reranker 精排 | 独立端口、严格输入输出、质量门禁和无精排回退 |
| 83 | 三类 AIOps Generic Agent | Redis OOM、API 5xx、DB 慢查询共用 Agent Kernel |
| 84 | 全局执行槽与多 Worker | PostgreSQL slot lease、fencing、多实例恢复与背压 |
| 85 | 生产准入 | 真实样本、网络分区、容量、安全、成本和回滚证据 |

## 十八、完成定义

V3 AIOps 平台架构只有在以下条件全部满足后才可以声明生产可用：

- FastAPI 不能成为第二套任务或证据事实源。
- Redis 重复、丢失通知或主从切换不会造成同一任务并发写入。
- PostgreSQL 租约和 fencing token 能拒绝旧 Worker。
- Milvus 与 reranker 故障时 BM25 仍可完成诊断。
- 每个正式根因引用至少一个真实、同任务 RuntimeEvidence。
- 模型不能创建证据、调用工具或绕过 Verifier。
- 中文翻译不能修改报告事实。
- Redis OOM、API 5xx 和 DB 慢查询通过同一条异步 Agent 链路。
- 多 Worker、Pending 回收、DLQ、全局槽和优雅停机通过真实集成测试。
- 生产代表性评测、安全审查、发布来源和回滚演练全部通过。

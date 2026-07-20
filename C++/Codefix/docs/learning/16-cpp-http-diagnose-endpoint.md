# 第十六阶段：C++ HTTP 完整诊断接口

## 本阶段目标

第十五阶段已经把项目扫描迁移到正式 C++ HTTP 服务：

```text
POST /api/projects/{id}/scan
```

第十六阶段继续迁移完整诊断接口：

```text
POST /api/projects/{id}/diagnose
```

它会对已经导入 workspace 的项目执行完整闭环：

```text
scan -> build -> parse log -> read context -> diagnose -> write report
```

## 为什么 diagnose 更关键

`import` 和 `scan` 都是短任务：

```text
导入目录
扫描文件
返回 JSON
```

但 `diagnose` 会真正运行 CMake 构建。这里有一个重要语义：

```text
被诊断项目构建失败，不代表 HTTP 请求失败。
```

对于 CodeFix-Agent 来说，构建失败正是诊断系统要处理的业务结果。因此接口应返回：

```text
HTTP 200
build.success=false
errors=[...]
diagnoses=[...]
report_path=...
```

只有请求格式错误、项目不存在、服务内部异常这类情况，才应该作为 HTTP 错误处理。

## 本阶段新增能力

`codefix_server` 现在支持：

```text
GET  /api/health
POST /api/projects/import
POST /api/projects/{id}/scan
POST /api/projects/{id}/diagnose
OPTIONS *
```

诊断响应格式的核心字段：

```json
{
  "progress": [
    "[1/5] scanning project",
    "[2/5] running cmake build",
    "[3/5] parsing build log",
    "[4/5] generating diagnoses",
    "[5/5] writing report"
  ],
  "build": {
    "builder": "cmake",
    "configure_exit_code": 0,
    "build_exit_code": 2,
    "success": false,
    "configure_log_path": ".../logs/cmake-configure.log",
    "build_log_path": ".../logs/cmake-build.log"
  },
  "errors": [],
  "contexts": [],
  "diagnoses": [],
  "report_path": ".../reports/diagnosis.md",
  "exit_code": 1
}
```

这些字段和前端 `CodeFixApi.runDiagnosis()` 当前期望的字段保持一致。

## 新增的服务层函数

```text
append_diagnosis_progress_array()
append_build_json()
append_errors_json()
append_contexts_json()
append_diagnoses_json()
make_diagnosis_body()
handle_diagnose_project()
```

它们的职责分别是：

```text
append_diagnosis_progress_array
  把 DiagnosisService 的进度回调转换成前端展示用数组。

append_build_json
  序列化构建命令、退出码、超时状态和日志路径。

append_errors_json
  序列化 LogParser 提取出的结构化错误。

append_contexts_json
  序列化 CodeContextReader 读取到的源码上下文。

append_diagnoses_json
  序列化 AgentService 生成的原因、影响、修复建议和验证建议。

make_diagnosis_body
  组合完整诊断 JSON 响应。

handle_diagnose_project
  根据 project_id 找到 workspace/source，并调用 DiagnosisService。
```

## 为什么不再解析 Markdown

Python bridge 的 `diagnose` 接口会先调用 CLI，再从 `diagnosis.md` 里反向解析：

```text
Markdown -> build/errors/contexts/diagnoses JSON
```

这是临时 bridge 的折中方案，因为它只能拿到 CLI 输出和报告文件。

C++ HTTP 服务不同，它直接调用：

```text
DiagnosisService::run()
```

此时服务层已经拥有结构化的：

```text
DiagnosisRunResult
BuildResult
BuildError
CodeContext
Diagnosis
```

所以本阶段直接序列化结构体，不再解析 Markdown。这样做可以减少报告模板和 API 响应之间的耦合：以后 Markdown 报告标题改了，诊断 JSON 也不会跟着坏。

## 和 DiagnosisService 的关系

HTTP 层不自己写构建、解析、诊断逻辑，而是调用：

```cpp
DiagnosisService diagnosis_service;
auto result = diagnosis_service.run(source_dir, project_workspace, progress_callback);
```

职责边界仍然是：

```text
HTTP 层
  路由、参数、workspace 路径、JSON 响应。

DiagnosisService
  scan/build/parse/context/diagnose/report 编排。

codefix_core 子模块
  真实业务能力。
```

这保证 CLI 的 `codefix_mvp run` 和 HTTP 的 `/api/projects/{id}/diagnose` 走同一条核心诊断链路。

## 运行方式

在 `ubuntu-vm` 项目根目录执行：

```bash
cmake --build build --target codefix_server
./build/codefix_server --host 127.0.0.1 --port 8765 \
  --workspace-root /home/zhilin/projects/codefix-agent/workspace/projects
```

另一个终端先导入：

```bash
curl -X POST http://127.0.0.1:8765/api/projects/import \
  -H "Content-Type: application/json" \
  -d '{"name":"cpp_diag_001","sourcePath":"/home/zhilin/projects/codefix-agent/sample_project"}'
```

再运行诊断：

```bash
curl -X POST http://127.0.0.1:8765/api/projects/cpp_diag_001/diagnose
```

预期看到：

```text
"success": false
"error_type": "syntax_error"
"confidence": "high"
"report_path": ".../reports/diagnosis.md"
```

## 本阶段完成标准

本阶段完成时应满足：

```text
1. codefix_server 能编译。
2. health endpoint 返回 0.16.0。
3. import endpoint 仍能导入 sample_project。
4. diagnose endpoint 返回构建证据、错误、上下文、诊断和报告路径。
5. sample_project 构建失败时，HTTP 仍返回 200，build.success=false。
6. 现有 CTest 仍全部通过。
```

## 下一步

下一步建议迁移：

```text
GET /api/projects/{id}/report/markdown
```

这样前端就可以在正式 C++ HTTP 服务里完成：

```text
导入 -> 扫描 -> 诊断 -> 读取报告
```

之后再迁移：

```text
POST /api/projects/{id}/tests/flow
```

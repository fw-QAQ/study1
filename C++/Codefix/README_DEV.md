# CodeFix-Agent MVP Scaffold

This scaffold runs the smallest backend loop for the project:

```text
scan project -> run CMake build -> parse compiler errors -> read code context -> generate rule-based diagnosis -> write Markdown report
```

## Build

Ubuntu/Debian 构建需要 SQLite 开发头文件：

```bash
apt-get install -y libsqlite3-dev
```

```bash
cmake -S . -B build
cmake --build build
```

## Run The Generic Diagnosis Model Smoke Check

Stage 20 adds the shared diagnosis task, plan, tool-call, evidence, hypothesis,
report, and event models without replacing the existing CodeBuild contracts.

```bash
./build/codefix_diagnosis_models_smoke
```

Expected output includes:

```text
generic_models=ok
```

## Run The Local Knowledge Retrieval Smoke Check

Stage 22 loads the Markdown Runbooks under `knowledge/`, chunks them by H2,
tokenizes English words and Chinese 2-grams, and ranks citations with BM25.
Stage 34 reuses those validated chunks for a pluggable vector index and combines
BM25 and vector rankings with weighted RRF.

```bash
./build/codefix_knowledge_service_smoke ./knowledge
```

Expected output includes:

```text
knowledge_documents=6
knowledge_retrieval=ok
```

Run the hybrid retrieval check:

```bash
./build/codefix_hybrid_knowledge_smoke ./knowledge
```

Expected output includes:

```text
vector_knowledge_chunks=24
hybrid_knowledge_retrieval=ok
```

The default hashing embedder is deterministic infrastructure for offline
validation, not a semantic model. `ITextEmbeddingProvider` and
`IVectorKnowledgeIndex` are the replacement boundaries for a real embedding
service and pgvector/Qdrant adapter.

## Run The Policy-Aware Tool Executor Smoke Check

Stage 23 registers deterministic ops mocks and adapters for the existing
CodeBuild modules, then executes them through Skill, risk, argument, path, and
audit policies.

```bash
./build/codefix_tool_executor_smoke . ./build/workspace-test/tool-executor-manual
```

Expected output includes:

```text
registered_tools=20
tool_policy=ok
tool_audit=ok
codebuild_adapters=ok
```

## Run The MCP Tool Policy Bridge Smoke Check

Stage 35 adapts discovered MCP capabilities to `IToolCatalog` while keeping
tool names, arguments, timeouts, risk, and evidence contracts under local
control. The fake gateway validates this boundary without claiming that a real
MCP transport is configured.

```bash
./build/codefix_mcp_tool_catalog_smoke \
  ./build/workspace-test/mcp-tool-catalog-manual
```

Expected output includes:

```text
mcp_discovered_tools=2
mcp_discovery_policy=ok
mcp_executor_audit=ok
mcp_failure_closed=ok
mcp_tool_catalog=ok
```

An MCP tool is callable only when it is both discovered remotely and declared
by `McpReadonlyToolPolicy`. It still passes through the built-in Skill allowlist,
argument validation, and ToolCall audit.

## Run The Official SDK MCP Stdio Gateway

Stage 36 uses the official Python MCP SDK v2 behind `IMcpGateway`; C++ owns the
local policy, process timeout, output limit, and startup composition while the
SDK owns protocol negotiation and stdio JSON-RPC.

```bash
apt-get install -y python3.12-venv
python3 -m venv --system-site-packages .venv-mcp
.venv-mcp/bin/python -m pip install -r requirements-mcp.txt
cmake -S . -B build \
  -DPython3_EXECUTABLE="$PWD/.venv-mcp/bin/python"
cmake --build build -j2
ctest --test-dir build \
  -R 'python_sdk_mcp_gateway_smoke|mcp_runtime_diagnosis_http_api_smoke' \
  --output-on-failure
```

Start the formal server with the controlled example MCP service:

```bash
./build/codefix_drogon_server \
  --host 127.0.0.1 \
  --port 8765 \
  --mcp-config config/mcp-stdio.example.json
```

Omit `--mcp-config` to keep the existing built-in tools. The config stores only
environment variable names; credential values must come from the deployment
environment. Stage 36 uses one SDK and MCP server process per operation. See
`docs/learning/36-official-python-sdk-mcp-stdio-gateway.md` for the boundary and
current limitations.

## Run The Evidence-Based Report Smoke Check

Stage 24 turns audited tool outputs into RuntimeEvidence, scores explicit
supporting and conflicting evidence, and rejects root-cause claims without
persisted evidence IDs.

```bash
./build/codefix_evidence_report_smoke \
  ./build/workspace-test/evidence-report-manual
```

Expected output includes:

```text
runtime_evidence=4
evidence_traceability=ok
root_cause_analysis=ok
evidence_report=ok
```

## Run The Redis OOM Diagnosis Smoke Check

Stage 25 routes a mixed Redis/API incident, retrieves the Redis Runbook,
executes five read-only evidence steps, evaluates Redis-specific hypotheses,
and writes a fully cited diagnosis report.

```bash
./build/codefix_redis_oom_diagnosis_smoke \
  ./knowledge \
  ./build/workspace-test/redis-oom-manual
```

Expected output includes:

```text
redis_route=ok
redis_plan_steps=5
redis_evidence=5
redis_primary_cause=confirmed
redis_report=ok
```

## Run The Diagnosis Orchestrator Smoke Check

Stage 26 places task lifecycle, domain dispatch, persistence, and event
publication behind replaceable interfaces. The Redis workflow is the first
registered domain handler; model, MCP, database, and event transports remain
adapter choices outside the orchestrator.

```bash
./build/codefix_diagnosis_orchestrator_smoke \
  ./knowledge \
  ./build/workspace-test/orchestrator-manual
```

Expected output includes:

```text
orchestrator_route=ok
orchestrator_events=25
domain_handler=redis_oom_diagnosis
repository=ok
extension_ports=ok
orchestrator=ok
```

## Run The Generic Diagnosis API Checks

Stage 27 adds a separate `codefix_http_api` adapter library. It parses and
validates JSON, invokes `DiagnosisOrchestrator`, and exposes Task, Plan,
KnowledgeReference, TaskEvent, and Report resources without introducing HTTP
types into `codefix_core`.

```bash
./build/codefix_diagnosis_api_controller_smoke \
  ./knowledge \
  ./build/workspace-test/diagnosis-api-manual

python3 scripts/smoke_diagnosis_api.py \
  --server-bin ./build/codefix_server \
  --repo-root .

./build/codefix_diagnosis_repository_recovery_smoke \
  ./knowledge \
  ./build/workspace-test/diagnosis-recovery-manual

./build/codefix_diagnosis_worker_smoke \
  ./build/workspace-test/diagnosis-worker-manual

./build/codefix_api_5xx_diagnosis_smoke \
  ./knowledge \
  ./build/workspace-test/api-5xx-manual

./build/codefix_db_slow_query_diagnosis_smoke \
  ./knowledge \
  ./build/workspace-test/db-slow-query-manual

./build/codefix_sqlite_diagnosis_runtime_smoke \
  ./build/workspace-test/sqlite-runtime-manual

python3 scripts/smoke_sqlite_queue_recovery.py \
  --fixture-bin ./build/codefix_sqlite_diagnosis_runtime_smoke
```

Expected output includes:

```text
diagnosis_api_create=ok
diagnosis_api_queries=ok
diagnosis_api_sse=ok
diagnosis_api_validation=ok
diagnosis_api_controller=ok
repository_restart_recovery=ok
repository_schema_guard=ok
repository_path_guard=ok
diagnosis_worker_fifo=ok
diagnosis_worker_backpressure=ok
diagnosis_worker_shutdown=ok
HTTP_DIAGNOSIS_ASYNC_SSE_OK
HTTP_API_5XX_ASYNC_SSE_OK
HTTP_DB_SLOW_QUERY_ASYNC_SSE_OK
HTTP_DIAGNOSIS_RESTART_OK
sqlite_task_event_outbox=ok
sqlite_duplicate_claim=ok
sqlite_repository_restart=ok
sqlite_dead_letter=ok
SQLITE_CRASH_RESTART_OK
```

Stage 29 accepts a diagnosis task as persisted `pending` state with HTTP `202`,
then a single `DiagnosisWorker` executes it from a bounded queue of 16 items.
`GET /events` remains the finite JSON snapshot. `GET /events/stream` is SSE:
it replays persisted events, honors `Last-Event-ID`, waits for live publisher
notifications, emits heartbeats, and closes after terminal state. The socket
legacy adapter admits at most 32 concurrent clients.

Stage 33 adds `CodeFixHttpApplication` as the framework-neutral route boundary
and `codefix_drogon_server` as the formal candidate transport. Drogon 1.8.7
waits for SSE batches in a bounded background dispatcher, sends each batch with
`newStreamResponse`, and relies on EventSource `Last-Event-ID` reconnects. No
event wait runs in a Drogon network loop, so a slow stream cannot block health.

Stage 32 makes SQLite the default Controller backend. A `202` response is sent
only after Task, `task.created`, outbox, and queue rows commit together. The
single Worker claims commands with a lease, retries unexpected execution
failures up to three times, and moves exhausted work to dead letter. Expired
leases are restored after an abrupt process exit. `FileDiagnosisRepository`
remains available through the explicit test backend.

Stage 30 registers `Api5xxDomainHandler` as the second operational domain. It
collects five read-only HTTP, log, service, host, and dependency observations,
then writes an evidence-cited report without changing Worker, Repository, or
SSE contracts.

Stage 31 registers `DbSlowQueryDomainHandler`. It collects four read-only
slow-log, session, execution-plan, and index observations. The deterministic
adapter accepts only one parameterized `SELECT`; write wrappers such as
`WITH ... DELETE` and `EXPLAIN DELETE` are rejected and audited. State
transitions and their events are now committed through one Repository operation
so fast terminal tasks cannot close SSE before the final event is visible.

The formal runtime database is
`workspace/diagnosis/tasks/diagnosis.sqlite3`. TaskEvent outbox rows are
published only after commit; SSE still replays repository facts, so duplicate
wake-up notifications do not duplicate events.

## Run The Lightweight Frontend

After starting `codefix_drogon_server`, open:

```text
http://127.0.0.1:8765/
```

The first frontend workbench is intentionally static: HTML, CSS, JavaScript, and
Vue 3 global build. The C++ service serves a fixed asset allowlist and the page
defaults to the same-origin API. Opening `frontend/index.html` directly remains
available for static preview.

## Run The Development API Bridge

Build the backend first, then start the lightweight API bridge from the repo root:

```bash
python3 scripts/dev_api_server.py --host 127.0.0.1 --port 8765
```

Then open `frontend/index.html`, switch `后端模式` to `api`, and keep `API 地址` as:

```text
http://127.0.0.1:8765/api
```

Click `检查连接` first. The page should show the API bridge service name,
`codefix_bin_exists=true`, the `codefix_bin` path, and the workspace root before
you continue with project import and diagnosis.

During the demo, use the `演示证据` panel to review the important artifacts in
one place: backend executable path, workspace path, configure/build logs,
`diagnosis.md`, generated test source, and CTest log.

The bridge is a development-only layer. It receives HTTP requests from the
frontend and calls the existing `build/codefix_mvp` CLI, so the frontend can stay
separated from CMake, g++, CTest, and workspace file operations.

## Run The C++ HTTP Service

The formal candidate C++ HTTP service target is `codefix_drogon_server`.
`codefix_server` remains the legacy socket comparison target. Both call the same
`CodeFixHttpApplication` and implement
`GET /api/health`, `POST /api/projects/import`,
`POST /api/projects/{id}/scan`, `POST /api/projects/{id}/diagnose`, and
`GET /api/projects/{id}/report/markdown`, and
`POST /api/projects/{id}/tests/flow`, so the first frontend workflow can run
against the formal C++ service.

```bash
cmake --build build --target codefix_drogon_server
./build/codefix_drogon_server --host 127.0.0.1 --port 8765 \
  --threads 4 --max-sse-waiters 32 \
  --frontend-root ./frontend
```

Open `http://127.0.0.1:8765/` for the workbench. Use
`http://127.0.0.1:8765/api/health` only for the machine-readable health JSON.

In another terminal:

```bash
curl http://127.0.0.1:8765/api/health
```

Expected fields:

```text
status=ok
service=codefix_server
codefix_bin_exists=true
workspace_root=...
```

Import a local source directory:

```bash
curl -X POST http://127.0.0.1:8765/api/projects/import \
  -H "Content-Type: application/json" \
  -d '{"name":"sample_cpp","sourcePath":"/home/zhilin/projects/codefix-agent/sample_project"}'
```

Expected fields:

```text
id=sample_cpp
sourcePath=.../workspace/projects/sample_cpp/source
workspace=.../workspace/projects/sample_cpp
```

Scan the imported project:

```bash
curl -X POST http://127.0.0.1:8765/api/projects/sample_cpp/scan
```

Expected fields:

```text
project_type=cmake
source_files=2
header_files=1
source_paths=[...]
```

Run the full diagnosis loop through the C++ service:

```bash
curl -X POST http://127.0.0.1:8765/api/projects/sample_cpp/diagnose
```

Expected fields:

```text
build.success=false
errors[0].error_type=syntax_error
contexts[0].content=...
diagnoses[0].confidence=high
report_url=/api/projects/sample_cpp/report/markdown
```

Read the generated Markdown report through the C++ service:

```bash
curl http://127.0.0.1:8765/api/projects/sample_cpp/report/markdown
```

Expected content:

```text
# CodeFix-Agent MVP Diagnosis Report
## Build Evidence
## Error Details
```

Generate and run tests through the C++ service:

```bash
curl -X POST http://127.0.0.1:8765/api/projects/sample_cpp/tests/flow
```

Expected fields:

```text
generation.success=true
generation.generated_functions=[...]
run.success=true
run.passed_tests=...
run.ctest_log_path=...
```

`scripts/dev_api_server.py` remains useful as a compatibility bridge and smoke
comparison target, but the core demo path now exists in `codefix_server`.

## Run The Demo Smoke Test

After building `codefix_mvp`, run the end-to-end development API smoke test:

```bash
python3 scripts/smoke_dev_api.py --port 8765
```

The script starts `scripts/dev_api_server.py`, imports `sample_project`, scans it,
runs diagnosis, reads the Markdown report, generates tests, and runs CTest. A
successful run prints:

```text
SMOKE_OK
```

If the API bridge is already running in another terminal, reuse it:

```bash
python3 scripts/smoke_dev_api.py --use-existing --port 8765
```

## Run The MVP Loop

```bash
./build/codefix_mvp run sample_project workspace/projects/sample_001
```

## Run Only The Build Step

```bash
./build/codefix_mvp build sample_project_ok workspace/projects/build_ok
./build/codefix_mvp build sample_project workspace/projects/build_fail
```

The `build` command exercises `BuildRunner` without parsing logs or generating a
diagnosis report. It prints the selected builder, rendered commands, exit codes,
timeout flags, and log paths.

## Parse A Build Log

```bash
./build/codefix_mvp parse-log fixtures/logs/syntax_error.log
```

`parse-log` runs only `LogParser`. It prints structured errors with file, line,
column, level, type, and message fields.

## Read Source Context

```bash
./build/codefix_mvp context sample_project src/main.cpp 9 2
./build/codefix_mvp context sample_project ../README_DEV.md 1 2
```

`context` runs only `CodeContextReader`. The first command should read nearby
source lines; the second should fail because the path escapes the source root.

## Generate A Rule-Based Diagnosis

```bash
./build/codefix_mvp diagnose-error syntax_error
./build/codefix_mvp diagnose-error type_error
./build/codefix_mvp diagnose-error undefined_reference
```

`diagnose-error` runs only `AgentService`. It prints the reason, impact, fix
suggestion, suggested code direction, test suggestion, and confidence.

## Generate A Demo Report

```bash
./build/codefix_mvp report-demo workspace/projects/report_demo
```

`report-demo` runs only `ReportGenerator` with fixed sample data. It checks that
the generated Markdown contains the required report sections.

## Generate And Run Tests

```bash
./build/codefix_mvp generate-tests sample_project_ok workspace/projects/test_001
./build/codefix_mvp run-tests workspace/projects/test_001/generated-tests workspace/projects/test_001
./build/codefix_mvp test-flow sample_project_ok workspace/projects/test_001
```

`generate-tests` writes a standalone CMake test project into the workspace.
`run-tests` configures, builds, and executes that generated test project with
CTest. `test-flow` runs both steps and prints parsed test counts.

## Scan A Project

```bash
./build/codefix_mvp scan sample_project
```

The scanner prints project type, file counts, detected build files, source/header
paths, main entry candidates, and test directories. It does not run a build.

## Health Check

```bash
./build/codefix_mvp health
```

Expected output:

```json
{"status":"ok","service":"codefix_mvp","version":"0.18.0"}
```

## Workspace Smoke Commands

```bash
./build/codefix_mvp workspace sample_001 workspace/projects
./build/codefix_mvp import-source sample_001 sample_project workspace/projects
./build/codefix_mvp path-check src/main.cpp
./build/codefix_mvp path-check ../escape.cpp
```

`workspace` creates the standard project workspace folders. `import-source`
copies a local source tree into `workspace/projects/<project_id>/source`.
`path-check` is the first safety check for future zip/upload extraction: normal
relative paths pass, and traversal paths such as `../escape.cpp` fail.

## Run Smoke Tests

```bash
ctest --test-dir build --output-on-failure
```

The stage 21 registry and rule-router smoke test can also be run directly:

```bash
./build/codefix_skill_routing_smoke
```

It verifies the four built-in diagnosis Skills, sample routing decisions,
unknown-input handling, and Skill tool allowlists without executing tools.

The sample project intentionally contains a missing semicolon in `sample_project/src/main.cpp`.
The generated report is written to:

```text
workspace/projects/sample_001/reports/diagnosis.md
```

## Current Scope

- Generic diagnosis core models, deterministic JSON serialization, the local
  Skill registry, rule-based Skill router, and local Markdown BM25/vector/RRF
  retrieval now exist under `codefix/diagnosis`.
- The policy-aware Tool registry and executor enforce Skill allowlists, risk
  levels, argument schemas, path boundaries, dry-run behavior, and ToolCall
  audit files. The Redis OOM workflow now runs through the generic orchestrator
  and evidence-based report path.
- `codefix_http_api` exposes synchronous generic diagnosis creation and Task,
  Plan, KnowledgeReference, TaskEvent, Report, and Markdown report queries.
- A lightweight static web UI exists under `frontend/`.
- No real AI model call yet. `AgentService` is a rule-based placeholder.
- SQLite persists diagnosis facts, leases, queue state, and event outbox rows;
  large logs and reports remain in the workspace.
- The diagnosis workflow is now wrapped by `DiagnosisService` and compiled into
  the reusable `codefix_core` static library.
- Workspace path rules are now centralized in `FileManager`.
- Source directory import is available as the local stand-in for future upload/extract.
- `ProjectScanner` now returns structured file lists and main-entry candidates.
- `BuildRunner` now records rendered commands, timeout flags, builder type, and
  separate configure/build logs.
- `LogParser` now has fixtures for common compiler, linker, and CMake errors.
- `CodeContextReader` now rejects paths outside the source root and exposes a
  standalone context smoke command.
- `AgentService` now has rule-based diagnoses for syntax, include, identifier,
  type, linker, duplicate symbol, and CMake errors.
- `ReportGenerator` now writes task summary, table of contents, build evidence,
  error index, detailed contexts, diagnoses, and recommended next steps.
- `TestGenerator` can generate a standalone CTest-compatible, GoogleTest-style
  test project for simple `int f(int,int)` functions.
- `TestRunner` can configure, build, run CTest, and parse passed/failed counts
  for generated tests.
- `scripts/dev_api_server.py` exposes a development HTTP bridge over the existing
  CLI so the frontend can run in `api` mode before a formal C++ HTTP service is added.
- `scripts/smoke_dev_api.py` verifies the development API bridge from health to
  report and generated tests, which makes the demo flow reproducible.
- `codefix_drogon_server` is the formal candidate C++ HTTP transport and
  `codefix_server` is the legacy socket comparison target. They support
  `GET /api/health`, `POST /api/projects/import`,
  `POST /api/projects/{id}/scan`, `POST /api/projects/{id}/diagnose`, and
  `GET /api/projects/{id}/report/markdown`, and
  `POST /api/projects/{id}/tests/flow`, plus asynchronous diagnosis commands,
  query resources, and replayable SSE task events.
- The first frontend workflow can now target `codefix_drogon_server`; the Python bridge
  remains as a development compatibility layer.
- `PythonSdkMcpGateway` can replace configured built-in mocks with real stdio MCP tools
  at startup through `--mcp-config`, while preserving local Skill policy and ToolCall audit.

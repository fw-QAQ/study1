# CodeFix-Agent Lightweight Frontend

## Stage 77 Agent Workbench

The existing lightweight Vue page now includes a simplified-Chinese Agent
investigation area. It creates or reopens `/api/agent/tasks`, uses the registered
Skill inventory, and reads the live AgentState, Plan, KnowledgeReference, ToolCall,
RuntimeEvidence, TaskEvent, DiagnosisReport, and Markdown resources.

Stage 77-A makes `Agent 调查` the default product entry. The existing import,
scan, build diagnosis, error diagnosis, test, evidence, model, and report panels
remain available under `工程工具`. Backend mode, API address, health checks, and
connection evidence are grouped under the collapsed `连接设置` control.

Stage 77-B reduces new-task creation to an empty problem description and one
`开始调查` action. The browser supplies the safe task ID required by the existing
API contract. Task identity, JSON context, reopening an existing task, and manual
refresh are progressively disclosed under `高级选项与已有调查`. Redis can run with
an empty context; the current C++ Linker profile still requires its complete set
of read-only workspace artifact paths in that advanced JSON field.

Stage 77-C puts an authoritative result summary before the investigation boards.
It shows running/completed/failed state, translated structured stop reason, formal
`DiagnosisReport.root_causes`, and at most three evidence-bound observations. Root
cause IDs are joined to RootCauseAnalyzer hypothesis statements; key evidence
prefers each formal cause's `supporting_evidence_refs`, then report `evidence_refs`
or persisted AgentState evidence IDs. It never builds a conclusion from TaskEvent,
RAG, model, or Markdown text.

Stage 77-D keeps the default Agent page focused on problem input and the result.
Raw stream/task state, registered Skills, goal/domain, rounds, budget, plan, RAG,
tools, evidence chain, RCA/Verifier, events, and the complete report remain available
inside one native `查看专业调查详情` disclosure. It is collapsed by default, preserves
keyboard semantics, and introduces no second UI state or backend projection.

Stage 77-E completes the UI acceptance contract. The Agent/Engineering tabs use
roving focus with Arrow/Home/End navigation; all interactive controls have a visible
3px keyboard focus; tab panels, connection settings, live results, and professional
detail descriptions expose explicit accessibility semantics. The HTTP smoke also
guards the Agent panel's three read-only UI actions and its single safe Markdown sink.
Real browser checks cover escaped hostile goal text, 320/390/1280 px layouts, default
and expanded professional details, preserved engineering tools, and console errors.

Stage 77-F localizes the default result without changing diagnosis truth. Known formal
root-cause IDs are projected to concise Chinese conclusions, and already selected evidence
gets a Chinese observation plus a friendly source label. Raw root/evidence IDs, tool names,
English statements, and the complete audit trail remain in the collapsed professional
detail. Unknown IDs or non-standard evidence summaries fall back to their original text;
the UI never guesses a translation or rewrites Repository data.

Stage 83-D adds the user-facing demonstration checkpoint. Three one-click cards cover
Redis OOM, API 5xx, and database slow query, but each card only fills the same generic
goal/context form and calls `createAgentTask()`. Skill routing, planning, evidence, RCA,
and stopping remain backend-owned. API/database causes and evidence now have concise
Chinese projections, while the raw audit resources remain in professional details.
`smoke_generic_agent_demo.py` submits all three scenarios asynchronously through one
public contract and verifies their evidence references, event trails, reports, and
restart persistence.

Demo 1-B replaces those embedded one-click cards with a user-selected
`.codefix-demo.json` file. The browser enforces the Demo 1-A field, type, UTF-8 byte,
entry-count, package-type, and 64 KiB limits before showing a preview. Confirmation still
calls the same `createAgentTask()` path with only `goal/context`; the file cannot select a
Skill, tool path, expected cause, report, Planner mode, or Primary approval. The original
manual goal form remains available as a secondary entry point.

Demo 1-C drives the same page with Playwright and a real Edge/Chromium process. It
selects all three prepared files, proves that selection alone creates no task, confirms
exactly one public Agent POST per case, and waits for authoritative succeeded status,
evidence cards, process timeline, formal cause, and report readiness. Browser console and
page errors fail the run. The browser runtime remains an external test dependency and is
not added to the release package.

The default result surface now puts `Agent 调用过程` before the conclusion. Its timeline
projects routing, scoped knowledge references, every persisted ToolCall, AgentState
verification history, and report availability into user-facing Chinese phases. A currently
running tool may be shown from authoritative AgentState even before its ToolCall resource is
refreshed. TaskEvent remains refresh-only and is deliberately excluded from timeline facts.
Raw parameters, RuntimeEvidence, events, and the complete report remain in the collapsed
professional detail.

SSE is a refresh signal only. The UI never parses event messages or Markdown to
invent observations. The authoritative `/state` snapshot supplies the current
round, action/tool status, formal hypotheses, Verifier history, budget and stop
reason while the tool/evidence resources supply full execution details. RAG and
model content are visibly marked non-evidence; evidence-bound observations are built only from RuntimeEvidence. All ordinary
fields use Vue escaped interpolation. Markdown uses the vendored markdown-it with
raw HTML and automatic links disabled.

For C++ Linker tasks, the advanced context must reference existing read-only files
inside `<diagnosis-workspace>/<task_id>`. The browser never submits shell commands
or performs source/CMake edits.

This is the first lightweight frontend workbench for CodeFix-Agent.

It intentionally uses:

```text
HTML + CSS + JavaScript + Vue 3 global build + markdown-it
```

No TypeScript, Vite, router, store library, or component framework is required for this first version.

## Run

For the Stage 79 Agent flow, open the page served by FastAPI so the UI and API
share one origin. The older C++/development bridge entry remains available for
Engineering Tools compatibility. For a static layout-only preview, open:

```text
frontend/index.html
```

The default mode is `api`. A directly opened local file falls back to
`http://127.0.0.1:8765/api`; change this only through `连接设置` when needed.

## Stage 79 FastAPI Mode

Install and start the platform after the loopback C++ kernel has been started with
the matching `CODEFIX_PLATFORM_INTERNAL_TOKEN` and
`--internal-service-token-env CODEFIX_PLATFORM_INTERNAL_TOKEN`:

```bash
python3 -m venv .venv-platform
.venv-platform/bin/python -m pip install -r requirements-platform.txt
CODEFIX_PLATFORM_KERNEL_ORIGIN=http://127.0.0.1:8765 \
CODEFIX_PLATFORM_INTERNAL_TOKEN='<injected secret>' \
CODEFIX_PLATFORM_FRONTEND_ROOT="$PWD/frontend" \
.venv-platform/bin/python -m uvicorn platform_api.app:app \
  --host 127.0.0.1 --port 8000
```

Open `http://127.0.0.1:8000/`. The Agent view uses same-origin `/api/agent`
resources. FastAPI serves an exact asset allowlist and never stores task/evidence
facts. The existing C++ gateway still owns caller authorization. The current
Workbench does not implement a production sign-in/token acquisition flow; use the
authenticated API smoke for that boundary and treat anonymous browser mode as a
loopback development workflow only.

## API Mode

After building `codefix_mvp`, start the development API bridge from the project root:

```bash
python3 scripts/dev_api_server.py --host 127.0.0.1 --port 8765
```

Then open `frontend/index.html`, expand `连接设置`, and confirm:

```text
后端模式 = api
API 地址 = http://127.0.0.1:8765/api
```

Click `检查连接` before importing a project from `工程工具`. This checks `/api/health` and shows
whether the bridge can find `build/codefix_mvp`, plus the workspace root that
will store imported projects and generated reports.

The `演示证据` panel collects the paths produced by each step. After diagnosis and
test execution, it should show configure/build logs, `diagnosis.md`, generated
test files, and the CTest log.

In this mode the page calls the bridge, and the bridge calls the existing
`build/codefix_mvp` CLI. This keeps the browser separated from CMake, g++, CTest,
and workspace files while we are still learning the backend workflow.

## Files

```text
index.html      Page structure and Vue mount point.
styles.css      Workbench layout and UI styles.
mock-data.js    Mock scan/build/diagnosis/test/report data.
api.js          Frontend-backend boundary. Switches between mock and HTTP API mode.
app.js          Vue application state and button actions.
vendor/         Local Vue runtime and MIT-licensed Markdown renderer for offline demo.
```

Model advice and diagnosis reports share one Markdown renderer. Raw HTML is
disabled because both sources are untrusted display content; when the renderer
is unavailable, the page falls back to escaped plain text.

## Frontend-Backend Separation

The page never runs CMake, g++, CTest, or reads workspace files directly.

All backend interaction must go through:

```js
window.CodeFixApi
```

`api.js` now supports both mock data and HTTP requests. The page should continue
to call `window.CodeFixApi` instead of calling `fetch` directly.

## Demo 1-D localized report

The completed Agent result reads the guarded `report/markdown/zh-CN` derivative
by default. The canonical Markdown remains separately available in the collapsed
professional details and remains authoritative. The localized artifact is display
content, never RuntimeEvidence. Start the kernel with
`--model-config config/model-runtime-deepseek-demo.example.json` and
`--enable-model-report-localization` to let the configured model translate the
report; validation failure falls back to the deterministic Chinese derivative.

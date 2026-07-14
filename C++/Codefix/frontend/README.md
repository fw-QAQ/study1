# CodeFix-Agent Lightweight Frontend

This is the first lightweight frontend workbench for CodeFix-Agent.

It intentionally uses:

```text
HTML + CSS + JavaScript + Vue 3 global build
```

No TypeScript, Vite, router, store library, or component framework is required for this first version.

## Run

Open this file in a browser:

```text
frontend/index.html
```

The page currently runs in `mock` mode. It does not call the backend yet.

## API Mode

After building `codefix_mvp`, start the development API bridge from the project root:

```bash
python3 scripts/dev_api_server.py --host 127.0.0.1 --port 8765
```

Then open `frontend/index.html` and set:

```text
后端模式 = api
API 地址 = http://127.0.0.1:8765/api
```

Click `检查连接` before importing a project. This checks `/api/health` and shows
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
vendor/         Local Vue runtime for offline demo.
```

## Frontend-Backend Separation

The page never runs CMake, g++, CTest, or reads workspace files directly.

All backend interaction must go through:

```js
window.CodeFixApi
```

`api.js` now supports both mock data and HTTP requests. The page should continue
to call `window.CodeFixApi` instead of calling `fetch` directly.

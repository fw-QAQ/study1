# CodeFix-Agent MVP Scaffold

This scaffold runs the smallest backend loop for the project:

```text
scan project -> run CMake build -> parse compiler errors -> read code context -> generate rule-based diagnosis -> write Markdown report
```

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Run The MVP Loop

```bash
./build/codefix_mvp run sample_project workspace/projects/sample_001
```

## Health Check

```bash
./build/codefix_mvp health
```

Expected output:

```json
{"status":"ok","service":"codefix_mvp","version":"0.2.0"}
```

## Run Smoke Tests

```bash
ctest --test-dir build --output-on-failure
```

The sample project intentionally contains a missing semicolon in `sample_project/src/main.cpp`.
The generated report is written to:

```text
workspace/projects/sample_001/reports/diagnosis.md
```

## Current Scope

- No web UI yet.
- No real AI model call yet. `AgentService` is a rule-based placeholder.
- No database persistence yet. The first loop writes logs and reports to the workspace.
- The diagnosis workflow is now wrapped by `DiagnosisService` and compiled into
  the reusable `codefix_core` static library.
- Next step: add workspace/file management, then expose this service through HTTP APIs.

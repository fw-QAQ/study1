# 第十八阶段：C++ HTTP 测试生成与运行接口

## 本阶段目标

第十七阶段已经把 Markdown 报告读取接口迁移到正式 C++ HTTP 服务：

```text
GET /api/projects/{id}/report/markdown
```

第十八阶段继续迁移第一版前端主流程中的最后一个接口：

```text
POST /api/projects/{id}/tests/flow
```

它会在已导入项目的 workspace 中完成：

```text
TestGenerator -> TestRunner
```

也就是：

```text
生成测试工程 -> CMake 配置 -> CMake 构建 -> CTest 执行 -> 返回测试统计和日志路径
```

## 为什么这个接口叫 tests/flow

测试闭环不是单一步骤。它至少包含两类结果：

```text
generation
  是否成功生成测试工程。

run
  生成后的测试工程是否成功配置、编译并通过 CTest。
```

所以接口响应继续沿用前端和 Python bridge 已经稳定下来的结构：

```json
{
  "generation": {},
  "run": {},
  "exit_code": 0
}
```

这样前端可以区分：

```text
没有找到可生成测试的函数
测试工程生成失败
测试工程生成成功但编译失败
CTest 执行失败
CTest 全部通过
```

## 本阶段新增能力

`codefix_server` 现在支持：

```text
GET  /api/health
POST /api/projects/import
POST /api/projects/{id}/scan
POST /api/projects/{id}/diagnose
GET  /api/projects/{id}/report/markdown
POST /api/projects/{id}/tests/flow
OPTIONS *
```

测试闭环成功时返回：

```json
{
  "generation": {
    "success": true,
    "test_project_dir": ".../generated-tests",
    "test_source_path": ".../generated-tests/generated_tests.cpp",
    "cmake_lists_path": ".../generated-tests/CMakeLists.txt",
    "generated_functions": ["add"],
    "message": "generated CTest-compatible GoogleTest-style project"
  },
  "run": {
    "success": true,
    "configure_exit_code": 0,
    "build_exit_code": 0,
    "ctest_exit_code": 0,
    "total_tests": 1,
    "passed_tests": 1,
    "failed_tests": 0,
    "ctest_log_path": ".../test-logs/ctest.log"
  },
  "exit_code": 0
}
```

## 新增的服务层函数

```text
append_test_generation_json()
append_test_run_json()
make_test_flow_body()
handle_test_flow_project()
```

它们的职责分别是：

```text
append_test_generation_json
  把 TestGenerator 的结果序列化为 generation 对象。

append_test_run_json
  把 TestRunner 的配置、构建、CTest 结果序列化为 run 对象。

make_test_flow_body
  组合 generation/run/exit_code，保持和前端 API 契约一致。

handle_test_flow_project
  根据 project_id 定位 workspace/source，调用 TestGenerator 和 TestRunner。
```

## 为什么 HTTP 层不直接调用 CMake/CTest

正式 C++ 服务只负责：

```text
路由
project_id 解析
workspace 路径定位
JSON 响应
```

真正的测试业务仍然由：

```text
TestGenerator
TestRunner
```

负责。

这样设计可以保证：

```text
CLI 的 codefix_mvp test-flow
HTTP 的 /api/projects/{id}/tests/flow
```

复用同一套核心逻辑，而不是各自维护一份 CMake/CTest 调用代码。

## 和 sample_project 的关系

`sample_project` 的 `src/main.cpp` 故意有语法错误，用来验证诊断能力。

但 `TestGenerator` 生成测试时会排除带 `main()` 的源文件，只编译可测试函数的实现文件，例如：

```text
src/calculator.cpp
include/calculator.h
```

所以即使样例项目的主程序故意失败，生成的 `add` 函数测试仍然可以通过。

这正好说明：

```text
诊断构建失败
自动测试目标函数
```

是两条不同证据链。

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
  -d '{"name":"cpp_test_001","sourcePath":"/home/zhilin/projects/codefix-agent/sample_project"}'
```

再运行测试闭环：

```bash
curl -X POST http://127.0.0.1:8765/api/projects/cpp_test_001/tests/flow
```

预期看到：

```text
"generation": { "success": true, ... }
"run": { "success": true, ... }
"passed_tests": 1
```

## 本阶段完成标准

本阶段完成时应满足：

```text
1. codefix_server 能编译。
2. health endpoint 返回 0.18.0。
3. tests/flow endpoint 能生成 generated-tests。
4. tests/flow endpoint 能运行 CTest 并返回 passed_tests。
5. 现有 CTest 仍全部通过。
```

## 下一步

第一版前端主流程现在已经能走正式 C++ 服务：

```text
导入 -> 扫描 -> 诊断 -> 报告 -> 测试
```

下一步建议做一轮“正式服务冒烟脚本”：

```text
scripts/smoke_cpp_server_api.py
```

把现在手动 curl 的验证过程自动化，避免以后每迁移一个接口都靠手动检查。

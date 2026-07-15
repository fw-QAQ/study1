# 第十三阶段：C++ HTTP 服务骨架

## 本阶段目标

第一版 MVP 已经通过 Python API bridge 打通了前后端，但它仍然是开发期转接层。

第十三阶段的目标不是马上迁移所有接口，而是先建立正式 C++ HTTP 服务的最小骨架：

```text
codefix_server
  -> GET /api/health
  -> 返回和前端兼容的 JSON
```

这一步完成后，后续才能把 `import`、`scan`、`diagnose`、`report`、`test-flow` 逐个迁移进正式服务。

## 为什么只做 health

如果一开始就把所有接口从 Python bridge 迁到 C++，会同时遇到很多问题：

```text
HTTP 服务启动
CMake 目标接入
JSON 响应格式
CORS
请求路由
错误处理
业务模块调用
前端兼容
```

这些问题混在一起，很难定位错误。

所以本阶段只做 `GET /api/health`。它能验证：

```text
1. codefix_server 可以编译。
2. codefix_server 可以监听端口。
3. 浏览器或 curl 可以访问 C++ 服务。
4. 响应 JSON 字段兼容当前 frontend/api.js。
5. CORS 预检响应已经有基础支持。
```

## 当前新增文件

```text
backend/src/server_main.cpp
```

它是正式 C++ HTTP 服务入口。

当前支持：

```text
GET /api/health
OPTIONS *
404 JSON 错误
```

## 为什么没有立刻引入 HTTP 框架

本阶段使用 Linux socket 写了一个极小 HTTP 循环，而不是马上引入 Crow、Drogon 或 Boost.Beast。

原因是：

```text
1. 当前只需要验证服务边界，不需要完整 Web 框架能力。
2. 避免网络下载依赖，保证 ubuntu-vm 可以直接构建。
3. 先让你理解 HTTP 服务最小组成：listen、accept、recv、send、request line、response。
4. 后续如果接口变复杂，可以再替换为成熟 HTTP 框架。
```

这不是最终形态，只是正式服务的第一块地基。

## CMake 目标

新增目标：

```text
codefix_server
```

它和 `codefix_mvp` 一样链接：

```text
codefix_core
```

这样设计是为了保证：

```text
CLI 和 HTTP 服务复用同一份核心业务模块
```

后续 HTTP 控制器不应该重新实现扫描、构建、诊断、报告和测试逻辑，而应该调用：

```text
FileManager
ProjectScanner
DiagnosisService
TestGenerator
TestRunner
ReportGenerator
```

## health 响应

当前 C++ 服务返回：

```json
{
  "status": "ok",
  "service": "codefix_server",
  "version": "0.13.0",
  "codefix_bin": "in-process:codefix_core",
  "codefix_bin_exists": true,
  "workspace_root": "..."
}
```

保留 `codefix_bin_exists` 是为了兼容现有前端健康检查展示。正式 C++ 服务不再需要调用 `build/codefix_mvp`，所以 `codefix_bin` 用 `in-process:codefix_core` 表示服务直接复用核心库。

## 运行方式

在 `ubuntu-vm` 项目根目录执行：

```bash
cmake -S . -B build
cmake --build build --target codefix_server
./build/codefix_server --host 127.0.0.1 --port 8765
```

另一个终端验证：

```bash
curl http://127.0.0.1:8765/api/health
```

预期看到：

```text
"status": "ok"
"service": "codefix_server"
"codefix_bin_exists": true
```

## 和 Python bridge 的关系

当前 Python bridge 仍然保留：

```text
scripts/dev_api_server.py
```

它仍然负责完整工作流：

```text
import
scan
diagnose
report
test-flow
```

`codefix_server` 现在只负责证明正式 C++ HTTP 服务可行。

后续迁移顺序建议：

```text
1. POST /api/projects/import
2. POST /api/projects/{id}/scan
3. POST /api/projects/{id}/diagnose
4. GET  /api/projects/{id}/report/markdown
5. POST /api/projects/{id}/tests/flow
```

每迁移一个接口，都应该保持 `frontend/api.js` 的调用方式不变。

## 本阶段完成标准

本阶段完成时应满足：

```text
1. CMake 能构建 codefix_server。
2. codefix_server 能监听本地端口。
3. curl /api/health 返回 JSON。
4. 返回字段兼容前端 checkHealth。
5. Python bridge 不被破坏，仍可用于完整演示。
```

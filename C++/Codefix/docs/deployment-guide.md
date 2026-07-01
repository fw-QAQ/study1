# CodeFix-Agent 本地部署与演示指南

这份指南面向当前 MVP。它不要求 Docker、数据库或正式 Web 框架，只验证：

```text
后端 C++ CLI 可构建
开发 API bridge 可启动
前端可以通过 HTTP API 调用后端能力
演示链路可以自动冒烟
```

## 1. 运行环境

推荐在 `ubuntu-vm` 中运行后端和 API bridge：

```text
cmake
g++
git
python3
curl
```

Windows 本地可以继续保存学习记录和前端文件，但真实构建诊断建议放在虚拟机里跑。

## 2. 构建后端

在项目根目录执行：

```bash
cmake -S . -B build
cmake --build build
```

构建完成后确认 CLI 可用：

```bash
./build/codefix_mvp health
```

预期输出包含：

```json
{"status":"ok","service":"codefix_mvp","version":"0.10.0"}
```

## 3. 启动开发 API

```bash
python3 scripts/dev_api_server.py --host 127.0.0.1 --port 8765
```

这个服务只用于开发和演示。它接收 HTTP 请求，再调用 `build/codefix_mvp`。

## 4. 打开轻量前端

打开：

```text
frontend/index.html
```

页面设置：

```text
后端模式 = api
API 地址 = http://127.0.0.1:8765/api
```

然后按顺序点击：

```text
检查连接
导入项目
扫描项目
运行诊断
生成并运行测试
刷新报告
```

点击“检查连接”后，页面应显示：

```text
service
codefix_bin_exists
codefix_bin
workspace_root
```

这一步用于确认 API bridge 已经启动，并且能找到 `build/codefix_mvp`。

完成诊断和测试后，查看“演示证据”区。这个区域应集中显示：

```text
codefix_mvp 路径
workspace_root
项目 workspace
configure 日志
build 日志
diagnosis.md
生成测试工程
生成测试源码
CTest 日志
```

演示时可以用这个区域说明：CodeFix-Agent 每一步都有可追踪的文件产物，不只是页面上的一段文本结果。

## 5. 一键冒烟验证

第 12 阶段新增自动化冒烟脚本：

```bash
python3 scripts/smoke_dev_api.py --port 8765
```

脚本会自动启动 API bridge，并检查：

```text
GET  /api/health
POST /api/projects/import
POST /api/projects/{id}/scan
POST /api/projects/{id}/diagnose
GET  /api/projects/{id}/report/markdown
POST /api/projects/{id}/tests/flow
```

成功时会输出：

```text
SMOKE_OK
```

如果你已经手动启动了 API bridge，可以复用现有服务：

```bash
python3 scripts/smoke_dev_api.py --use-existing --port 8765
```

## 6. 演示时要说明的边界

当前 MVP 的正式业务能力在 C++ 模块中：

```text
ProjectScanner
BuildRunner
LogParser
CodeContextReader
AgentService
ReportGenerator
TestGenerator
TestRunner
```

`scripts/dev_api_server.py` 是开发期桥接层，不是最终架构的正式后端。它的价值是先稳定 HTTP 契约，让前端、文档和演示流程可以完整跑通。

后续如果替换成正式 C++ HTTP 服务，应该尽量保持这些接口路径和 JSON 字段不变。

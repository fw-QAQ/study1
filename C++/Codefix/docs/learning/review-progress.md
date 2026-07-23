# CodeFix-Agent 代码 Review 进度

更新时间：2026-07-22

## 当前进度

| 阶段 | 内容 | Review 状态 |
| --- | --- | --- |
| 1 | CMake 与项目骨架 | 已完成 |
| 2 | 后端服务骨架与模型合同 | 已完成 |
| 3 | Workspace 与 FileManager | 进行中 |
| 4-18 | CodeBuild 模块、前端与 HTTP API | 待逐阶段 Review |
| 19 | V2.1 产品与诊断编排架构 | 架构文档已完成，代码尚未落地 |
| 20 | 通用诊断核心模型 | 尚未实现 |

## 第 1 阶段修正

```text
保留 codefix_core + codefix_mvp + codefix_server 的目标分层。
CMake 项目名从 CodeFixAgentMvp 改为 CodeFixAgent。
scripts/build_mvp.sh 补入 TestGenerator.cpp 与 TestRunner.cpp。
删除未参与构建、且与正式头文件内容不一致的 head/codefix 历史副本。
更新第 1 阶段学习记录，使其与当前 CMake 目标关系一致。
```

## 第 2 阶段修正

```text
新增 Version.h，统一 CLI、C++ Server 和 Markdown 报告版本。
ProgressCallback 注释从 HTTP/WebSocket 修正为 HTTP/SSE。
诊断 HTTP 响应不再泄露服务器绝对 report_path，改为 report_url。
前端和 Mock 数据同步使用 report_url。
```

## 第 1-2 阶段验证

```text
验证环境：ubuntu-vm
构建目录：build-review-fixes
构建目标：codefix_mvp、codefix_server
CTest：26/26 通过
CLI 健康检查：version=0.18.0
本地与虚拟机：16 个变更文件 SHA-256 一致
```

## 延后到对应阶段的重构

```text
DiagnosisService -> CodeBuildDiagnosisService
DiagnosisRunResult -> CodeBuildDiagnosisResult
ProgressCallback -> TaskEvent/EventSink
Models.h -> 通用诊断模型 + CodeBuild 专用模型
main.cpp -> CLI CommandRouter 与各命令处理器
server_main.cpp -> HTTP、Router、Controller、JSON/DTO 分层
```

这些项目不是遗漏，而是需要在理解对应阶段代码后再改，避免一次性重写破坏当前可运行闭环。

# 第 2 阶段 - 后端服务骨架 V0.2

## 阶段目标

V0.1 已经跑通命令行诊断闭环，但所有模块原本由 `main.cpp` 直接编排。

V0.2 的目标是把业务流程从命令行入口中抽离出来，形成可以被不同入口复用的服务层：

```text
命令行 CLI
Web API（后续）
后台任务 Worker（后续）
        ↓
DiagnosisService
        ↓
扫描、构建、解析、诊断、报告模块
```

## 为什么不能一直把流程写在 main.cpp

如果 `main.cpp` 直接调用所有模块，后续增加 HTTP API 时会出现两个问题：

```text
1. HTTP 控制器需要复制一遍诊断流程。
2. CLI 和 HTTP 的行为可能逐渐不一致。
```

服务层的作用是提供唯一的业务入口：

```cpp
DiagnosisRunResult DiagnosisService::run(...);
```

CLI 只负责把命令行参数转换成调用；未来 Web 控制器只负责把 HTTP 请求转换成相同调用。

## 新增 DiagnosisService

新增文件：

```text
backend/include/codefix/DiagnosisService.h
backend/src/DiagnosisService.cpp
```

`DiagnosisService` 按顺序完成：

```text
1. ProjectScanner::scan
2. BuildRunner::run
3. LogParser::parse
4. CodeContextReader::read
5. AgentService::diagnose
6. ReportGenerator::generate
```

## DiagnosisRunResult

一次完整诊断需要返回的不只是成功或失败，还需要返回：

```text
项目扫描结果
构建结果
错误列表
源码上下文列表
诊断列表
报告路径
```

这些数据被包装在 `DiagnosisRunResult` 中。未来 HTTP API 可以把它转换成 JSON，数据库层也可以分别保存其中的数据。

## 进度回调

`DiagnosisService::run` 接受一个可选的 `ProgressCallback`：

```cpp
using ProgressCallback = std::function<void(int, int, const std::string&)>;
```

CLI 用它输出：

```text
[1/5] scanning project
[2/5] running cmake build
...
```

未来后台任务可以用同一个回调更新任务状态，而不需要修改诊断服务本身。

## CMake 目标拆分

V0.1 只有一个目标：

```text
codefix_mvp
```

V0.2 拆成两个目标：

```text
codefix_core    静态库，保存所有核心业务模块
codefix_mvp     可执行程序，只保存 CLI 入口
```

CMake 关系：

```cmake
add_library(codefix_core STATIC ...)
add_executable(codefix_mvp backend/src/main.cpp)
target_link_libraries(codefix_mvp PRIVATE codefix_core)
```

这样后续新增 Web 服务目标时，可以直接：

```cmake
target_link_libraries(codefix_server PRIVATE codefix_core)
```

## health 命令

新增命令：

```bash
./build/codefix_mvp health
```

预期输出：

```json
{"status":"ok","service":"codefix_mvp","version":"0.2.0"}
```

它不执行项目诊断，只验证：

```text
程序已经编译
CLI 可以启动
基础服务状态正常
```

未来它可以映射为：

```text
GET /health
```

## CTest 冒烟测试

CMake 中加入：

```cmake
include(CTest)
add_test(NAME codefix_health COMMAND codefix_mvp health)
```

运行：

```bash
ctest --test-dir build --output-on-failure
```

这个测试用于保证最基础的程序入口不会被后续修改破坏。

## ubuntu-vm 验证步骤

将本地修改同步到虚拟机后，在项目目录执行：

```bash
cmake -S . -B build
cmake --build build
./build/codefix_mvp health
ctest --test-dir build --output-on-failure
./build/codefix_mvp run sample_project workspace/projects/sample_002
```

最后一条命令仍预期返回非零退出码，因为 `sample_project` 故意构建失败，但应正常生成报告。

## 本阶段完成标准

```text
1. codefix_core 静态库构建成功。
2. codefix_mvp 链接成功。
3. health 命令返回 status=ok。
4. codefix_health CTest 通过。
5. 原有 sample_project 诊断闭环没有回归。
```

## 下一阶段

完成验证后进入：

```text
第 3 阶段 - Workspace 与文件管理
```

该阶段将学习如何安全创建项目目录、保存上传文件、隔离 source/build/logs/reports，并开始处理 zip 路径穿越问题。

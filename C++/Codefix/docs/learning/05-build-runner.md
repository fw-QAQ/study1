# 第 5 阶段：BuildRunner 构建执行器

## 学习目标

这一阶段把注意力从“看项目结构”转向“真实执行构建命令”。

`BuildRunner` 是当前项目里风险最高的边界之一，因为它会调用外部工具：

```text
cmake
g++
```

所以本阶段重点不是让它支持所有构建系统，而是先做到：

```text
命令集中在一个模块里执行
命令来源有白名单
stdout/stderr 写入日志
configure 和 build 分开记录
返回退出码
记录是否超时
CLI 可以单独验证 BuildRunner
```

## 为什么 BuildRunner 要独立存在

如果 CLI、HTTP 控制器、后台 Worker 都自己调用 `cmake`，后面会很难统一控制：

```text
哪些命令允许执行
日志写到哪里
超时时间是多少
失败时返回什么结构
是否要进入 Docker 沙箱
```

所以构建命令必须集中在 `BuildRunner`。

## 本阶段新增结果字段

`BuildResult` 原来只有日志路径、退出码和 success。

现在新增：

```text
builder                cmake 或 g++
configure_command      实际执行的 configure 命令
build_command          实际执行的 build 命令
timeout_seconds        当前超时秒数
configure_timed_out    configure 是否超时
build_timed_out        build 是否超时
```

这些字段会输出到：

```text
build CLI
run CLI 的摘要
Markdown 诊断报告
```

## 新增 CLI 命令

只运行构建阶段：

```bash
./build/codefix_mvp build sample_project_ok workspace/projects/build_ok
```

这个样例应该成功：

```text
success=true
configure_exit_code=0
build_exit_code=0
```

运行故意失败的样例：

```bash
./build/codefix_mvp build sample_project workspace/projects/build_fail
```

这个样例应该失败：

```text
success=false
configure_exit_code=0
build_exit_code=2
```

失败不是坏事。这里的失败是用来验证：

```text
CMake configure 成功
C++ 编译失败
build log 能捕获编译器错误
BuildRunner 能保留退出码
```

## 命令白名单

当前白名单只允许：

```text
cmake
g++
```

这样设计的原因是 MVP 只需要两条构建路径：

```text
标准路径：cmake -S ... -B ...
兜底路径：g++ -std=c++17 ...
```

其他命令即使未来需要，也应通过明确设计后再加入白名单，而不是让上传项目随意执行 shell 命令。

## 日志格式

每个构建日志开头会写入：

```text
$ '<command>' '<args>'
timeout_seconds=60
```

后面追加真实 stdout/stderr。

这样报告读者可以知道：

```text
系统实际执行了什么命令
命令输出来自哪个阶段
失败时应该看 configure log 还是 build log
```

## 超时

当前 Linux/Ubuntu 路径使用系统 `timeout` 命令包裹构建命令。

如果命令超时，常见退出码是：

```text
124
```

当前阶段先记录：

```text
configure_timed_out
build_timed_out
```

后续如果接入 Docker 或真正的进程 API，可以把这部分替换为更精确的进程控制。

## 新增成功样例

本阶段新增：

```text
sample_project_ok
```

它和原来的 `sample_project` 类似，但没有故意漏分号。

用途：

```text
sample_project_ok   验证成功构建
sample_project      验证失败构建和错误日志捕获
```

## CTest 验证

新增测试：

```text
buildrunner_success_sample
buildrunner_failure_sample
```

其中：

```text
buildrunner_success_sample 期望 success=true
buildrunner_failure_sample 期望命令失败，并输出 success=false
```

第二个测试使用 `WILL_FAIL TRUE`，因为它的失败是预期行为。

## 本阶段完成标准

```text
1. build 命令可以单独运行 BuildRunner。
2. sample_project_ok 构建成功。
3. sample_project 构建失败但日志被捕获。
4. BuildResult 包含命令、退出码、日志路径和超时字段。
5. Markdown 报告包含新的 Build Result 字段。
6. CTest 全部通过。
```

## 下一阶段

下一阶段进入第 6 阶段：Log Parser。

重点会从“捕获日志”转向“理解日志”：

```text
g++/clang++ 错误格式
CMake 配置错误
链接错误
错误分类
测试 fixture
```

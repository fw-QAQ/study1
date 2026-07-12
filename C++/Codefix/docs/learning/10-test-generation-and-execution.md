# 第十阶段：测试生成与执行

## 本阶段目标

第十阶段要把 CodeFix-Agent 从“能诊断构建失败”推进到“能主动生成并运行基础测试”。

这一阶段先不追求完整 C++ 语法分析，也不直接接入复杂测试生成模型，而是做一个稳定的最小闭环：

```text
扫描简单函数声明 -> 生成测试工程 -> 编译测试工程 -> 运行 CTest -> 解析测试结果
```

## 为什么要做测试生成

前面阶段已经可以做到：

```text
构建失败 -> 解析错误 -> 读取上下文 -> 给出修复建议 -> 写报告
```

但真实开发里，修复建议还需要验证。测试生成模块的作用就是补上这个验证入口：

```text
建议怎么修
  -> 生成可运行测试
  -> 用户修复后重新执行
  -> 用测试结果证明修复是否有效
```

## 本阶段新增模块

### TestGenerator

`TestGenerator` 负责生成测试工程。

当前支持的函数边界很小：

```cpp
int add(int left, int right);
```

也就是：

```text
返回值是 int
参数是两个 int
声明写在头文件里
实现文件不依赖复杂运行环境
```

这样设计不是因为只能做这种函数，而是因为第十阶段的重点是先跑通测试闭环。

如果一开始就解析完整 C++，会马上遇到类、模板、命名空间、重载、宏、构造函数、副作用、外部依赖等问题，学习重点会被语法分析吞掉。

### TestRunner

`TestRunner` 负责运行生成出来的测试工程。

它会执行三步：

```text
cmake -S generated-tests -B test-build
cmake --build test-build
ctest --test-dir test-build --output-on-failure
```

每一步都会留下日志：

```text
test-logs/test-cmake-configure.log
test-logs/test-cmake-build.log
test-logs/ctest.log
```

这样报告或前端以后可以区分：

```text
测试工程生成失败
测试工程配置失败
测试工程编译失败
测试执行失败
测试全部通过
```

## 为什么生成独立测试工程

本阶段没有直接修改用户的 `CMakeLists.txt`，而是在 workspace 中生成：

```text
workspace/projects/test_001/generated-tests
```

原因是：

```text
不污染用户源码
测试产物可以整体清理
测试日志和诊断日志可以一起归档
后续 Web 后台任务可以安全重复执行
```

这和前面阶段把 `build`、`logs`、`reports` 放进 workspace 是同一类设计。

## 为什么使用 GoogleTest 风格

生成的测试源码使用类似 GoogleTest 的写法：

```cpp
TEST(GeneratedAddTest, AddsPositiveNumbers) {
    EXPECT_EQ(3, add(1, 2));
}
```

但当前 MVP 没有强制下载真实 GoogleTest。为了让虚拟机环境不依赖网络，生成器会同时写出一个很小的 `gtest/gtest.h` 兼容层，只支持本阶段需要的：

```text
TEST
EXPECT_EQ
RUN_ALL_TESTS
```

这让我们现在能学习 GoogleTest 的组织方式，也能用 CTest 验证测试执行。后续如果项目引入真实 GoogleTest，可以替换掉这个兼容层。

## 新增命令

### 只生成测试

```bash
./build/codefix_mvp generate-tests sample_project_ok workspace/projects/test_001
```

重点输出：

```text
test_generation_success=true
generated_function_count=1
generated_function.0=add
```

### 只运行测试

```bash
./build/codefix_mvp run-tests workspace/projects/test_001/generated-tests workspace/projects/test_001
```

重点输出：

```text
test_success=true
total_tests=1
passed_tests=1
failed_tests=0
```

这里的 `total_tests=1` 指 CTest 看到的测试项数量。生成测试可执行文件内部可能包含多个 `TEST(...)` 用例，但对 CTest 来说它们属于一个测试命令。

### 生成并运行

```bash
./build/codefix_mvp test-flow sample_project_ok workspace/projects/test_001
```

这是第十阶段最重要的端到端命令。

它会先调用 `TestGenerator`，再调用 `TestRunner`。

## 生成出来的文件

执行 `test-flow` 后，workspace 中会出现：

```text
generated-tests/CMakeLists.txt
generated-tests/generated_tests.cpp
generated-tests/third_party/gtest/gtest.h
test-build/
test-logs/test-cmake-configure.log
test-logs/test-cmake-build.log
test-logs/ctest.log
```

其中：

```text
generated_tests.cpp 是真正生成的测试源码
CMakeLists.txt 是独立测试工程入口
third_party/gtest/gtest.h 是 MVP 兼容层
test-logs/ctest.log 是 TestRunner 解析测试结果的来源
```

## 本阶段验证标准

第十阶段完成时，需要满足：

```text
1. 能从 sample_project_ok 识别 add 函数。
2. 能生成 generated-tests 测试工程。
3. 生成的测试工程可以通过 CMake 配置和编译。
4. CTest 可以运行生成测试。
5. CLI 能输出 test_success=true。
6. CTest 回归中包含 testgenerator_runner_flow。
```

## 当前限制

当前测试生成还很保守：

```text
只识别 int f(int,int)
不处理类成员函数
不处理重载函数
不处理模板函数
不处理需要 mock 的外部依赖
不修改用户原项目的 CMakeLists.txt
```

这些限制是有意保留的。现在优先保证闭环稳定，后面再逐步扩大支持范围。

## 下一阶段

下一阶段是第十一阶段：前端工作流。

目标是把目前 CLI 可以完成的流程做成浏览器可操作的页面：

```text
上传/导入项目
查看扫描结果
查看构建日志
查看诊断报告
查看测试生成和执行结果
```

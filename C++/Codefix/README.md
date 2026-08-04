# CodeFix-Agent 需求分析文档 V0.1

> 当前定位补充：CodeFix-Agent 已从单一的 C/C++ 构建诊断工具，扩展为“工程故障诊断 Agent 平台”。
> 第一阶段仍以 C/C++ 构建诊断作为可运行 MVP；后续会通过 `DiagnosisTask`、`Skill/Playbook`、`RAG`、`ToolCall`、`Evidence` 和 `Report` 抽象，扩展 Redis OOM、接口 5xx、数据库慢查询等故障诊断场景。
> 新版架构请优先查看 `系统架构设计.md`、`项目流程图.md` 和 `docs/learning/00-5-product-boundary-rearchitecture.md`。

## 一、项目名称

**CodeFix-Agent：面向 C/C++ 工程的智能构建诊断与测试生成平台**

## 二、项目背景

随着软件工程规模扩大，C/C++ 工程在实际开发中常常面临构建流程复杂、编译错误难定位、测试用例不足、修复结果缺乏验证等问题。

对于初学者或新加入项目的开发者来说，C++ 编译器和构建系统产生的错误信息往往较为晦涩。例如，CMake 配置错误、头文件路径错误、链接错误、命名空间错误、类型不匹配、模板错误等问题，通常需要开发者结合项目结构、构建日志和源码上下文进行综合分析。

传统方式下，开发者需要手动完成以下流程：

```text
阅读项目结构
  ↓
执行构建命令
  ↓
查看编译日志
  ↓
定位错误文件和行号
  ↓
理解错误原因
  ↓
修改代码
  ↓
补充测试用例
  ↓
重新编译和运行测试
  ↓
整理问题原因和修复记录
```

这个过程耗时较长，对新手不友好，也难以形成结构化的工程诊断报告。

因此，本项目希望结合 AI 代码辅助能力、C++ 后端服务、自动化构建工具链、编译日志解析、AI 错误诊断、单元测试生成和报告输出，构建一个面向 C/C++ 工程的智能构建诊断平台。

## 三、项目总目标

本项目旨在构建一个面向 C/C++ 工程的 AI 原生智能构建诊断与测试生成平台。

用户上传一个 C/C++ 工程后，系统能够自动完成：

```text
项目上传
  ↓
项目结构扫描
  ↓
自动构建
  ↓
编译日志捕获
  ↓
错误信息解析
  ↓
AI 错误诊断
  ↓
修复建议生成
  ↓
单元测试生成
  ↓
测试执行
  ↓
诊断报告输出
```

最终目标是帮助开发者快速理解 C/C++ 工程中的构建失败原因、定位问题代码、获得修复建议，并通过自动化测试验证修复效果。

## 四、项目定位

本项目不是一个普通的代码问答系统，也不是一个完整 IDE，而是一个面向 C/C++ 工程质量保障的 AI 原生开发辅助平台。

项目定位可以概括为：

> 面向 C/C++ 工程的智能构建诊断、错误分析、测试生成与验证平台。

它重点解决的是 C/C++ 工程开发中的真实软件工程问题，而不是单独解决某一道算法题或某一段代码解释问题。

## 五、目标用户

### 1. C/C++ 初学者

他们经常遇到编译错误、链接错误、CMake 配置错误，但不容易理解错误原因。

典型需求：

```text
我上传一个 C++ 项目后，希望系统告诉我哪里错了、为什么错、应该怎么改。
```

### 2. C/C++ 项目开发者

他们希望快速定位工程构建失败原因，减少排查时间。

典型需求：

```text
我希望系统能自动构建项目、提取错误日志、定位错误文件，并生成结构化诊断报告。
```

### 3. 教学或课程实验场景中的学生与助教

学生可以用它辅助理解编译错误，助教可以用它快速分析学生项目中常见错误。

典型需求：

```text
我希望系统能对多个学生项目进行构建诊断，并生成错误分类统计。
```

### 4. 小型研发团队

团队希望将该系统作为轻量级代码质量检查和自动化测试辅助工具。

典型需求：

```text
我希望系统能自动分析项目构建状态，辅助生成测试用例，并保存历史诊断记录。
```

## 六、核心痛点分析

### 痛点一：C/C++ 构建失败难定位

C/C++ 工程通常依赖 CMake、Makefile、g++、clang++ 等工具链。构建失败时，错误日志可能很长，开发者需要手动查找关键错误信息。

系统目标：

```text
自动捕获构建日志
自动提取错误文件、行号、错误类型和错误信息
将冗长日志转换成结构化结果
```

### 痛点二：编译错误信息不易理解

C++ 编译错误有时非常晦涩，尤其是链接错误、模板错误、头文件路径错误、命名空间错误。

系统目标：

```text
结合错误日志和相关源码上下文
生成自然语言解释
给出可能原因和修改建议
```

### 痛点三：单元测试不足

很多小型 C/C++ 工程没有完善的单元测试，开发者修复代码后无法快速验证功能是否正确。

系统目标：

```text
识别简单函数接口
辅助生成 GoogleTest 测试用例
运行测试并展示测试结果
```

### 痛点四：修复后缺乏验证闭环

传统 AI 代码工具可能只给出修改建议，但不会自动验证建议是否有效。

系统目标：

```text
构建失败
  ↓
错误诊断
  ↓
修复建议
  ↓
生成测试
  ↓
重新构建
  ↓
运行测试
  ↓
输出验证结果
```

### 痛点五：工程问题缺乏结构化报告

开发者排查完问题后，通常没有形成可复盘的诊断文档。

系统目标：

```text
自动生成诊断报告
包含项目信息、构建结果、错误分析、修复建议、测试结果和总结
```

## 七、系统边界

### 第一版需要支持的范围

第一版系统优先支持：

```text
1. 标准 CMake C/C++ 项目
2. Linux 环境下的 g++ / clang++ 构建
3. 简单 GoogleTest 测试生成
4. 常见编译错误解析
5. 常见测试失败解析
6. 单项目上传与诊断
7. 本地或服务器端构建执行
8. Markdown / HTML 诊断报告生成
```

### 第一版暂不支持的范围

第一版暂不支持：

```text
1. 大型企业级复杂 C++ 项目
2. 复杂第三方依赖自动安装
3. 所有模板错误精确解析
4. 完整 IDE 功能
5. 多用户权限系统
6. Kubernetes 部署
7. 从零训练代码大模型
8. 自动修复所有 Bug
9. Windows / macOS 全平台构建适配
10. 复杂 GUI、网络服务、数据库项目的自动测试生成
```

## 八、核心功能需求

## FR-01 项目上传功能

用户可以通过 Web 页面上传一个 C/C++ 项目压缩包。

输入：

```text
.zip 格式项目压缩包
```

系统处理：

```text
1. 检查文件类型
2. 检查文件大小
3. 保存文件
4. 解压到指定 workspace 目录
5. 创建 project_id
6. 保存项目信息
```

输出：

```text
项目 ID
项目名称
上传状态
项目路径
```

验收标准：

```text
用户上传一个合法 zip 后，系统能够成功保存、解压，并返回项目 ID。
```

## FR-02 项目结构扫描功能

系统需要自动扫描项目目录结构。

扫描内容：

```text
1. 是否存在 CMakeLists.txt
2. 是否存在 Makefile
3. .cpp / .cc / .cxx 文件数量
4. .h / .hpp 文件数量
5. 是否存在 src 目录
6. 是否存在 include 目录
7. 是否存在 test / tests 目录
8. 是否存在 main 函数
```

输出示例：

```json
{
  "project_type": "cmake",
  "source_files": 8,
  "header_files": 5,
  "has_tests": false,
  "has_main": true
}
```

验收标准：

```text
系统能够展示项目基本结构和文件统计信息。
```

## FR-03 自动构建功能

系统能够自动执行 C/C++ 项目构建。

第一版优先支持 CMake 项目。

构建流程：

```text
检测 CMakeLists.txt
  ↓
创建 build 目录
  ↓
执行 cmake -S . -B build
  ↓
执行 cmake --build build
  ↓
捕获 stdout / stderr
  ↓
保存构建日志
  ↓
更新任务状态
```

构建状态：

```text
pending
running
success
failed
timeout
```

验收标准：

```text
系统能够对标准 CMake 项目执行自动构建，并正确判断构建成功或失败。
```

## FR-04 构建日志捕获功能

系统需要完整保存构建过程中产生的日志。

日志来源：

```text
1. cmake 配置日志
2. cmake build 日志
3. g++ / clang++ 编译日志
4. 链接错误日志
```

日志保存格式：

```text
原始文本日志
结构化 JSON 错误信息
```

验收标准：

```text
用户可以在前端查看完整构建日志。
```

## FR-05 编译错误解析功能

系统需要对常见 C/C++ 编译错误进行结构化解析。

需要提取：

```text
1. 文件名
2. 行号
3. 列号
4. 错误级别
5. 错误类型
6. 原始错误信息
7. 相关日志片段
```

支持的典型错误类型：

```text
syntax_error              语法错误
type_error                类型错误
undeclared_identifier     未声明变量或函数
missing_header            头文件缺失
undefined_reference       未定义引用
multiple_definition       重定义
namespace_error           命名空间错误
cmake_error               CMake 配置错误
linker_error              链接错误
```

验收标准：

```text
对于常见 g++ / clang++ 错误日志，系统能提取文件名、行号和错误描述。
```

## FR-06 相关代码上下文提取功能

系统需要根据错误信息读取相关源码片段。

输入：

```text
错误文件
错误行号
上下文行数
```

输出：

```text
错误行前后若干行代码
```

例如：

```text
读取 main.cpp 第 20 行前后各 30 行代码
```

验收标准：

```text
系统能够将错误日志和相关代码上下文一起提供给 AI 诊断模块。
```

## FR-07 AI 错误诊断功能

系统结合大模型能力，对构建错误进行解释。

输入：

```text
项目结构信息
原始构建日志
结构化错误信息
相关代码上下文
```

输出：

```text
错误原因
可能影响
修复建议
相关文件
相关行号
建议修改代码片段
```

输出格式建议：

```json
{
  "error_reason": "错误原因",
  "fix_suggestion": "修复建议",
  "related_file": "main.cpp",
  "related_line": 20,
  "confidence": "medium"
}
```

验收标准：

```text
系统能够针对至少 5 类典型编译错误生成可读的错误解释和修复建议。
```

## FR-08 单元测试生成辅助功能

系统需要针对简单函数生成 GoogleTest 测试用例。

第一版支持对象：

```text
1. 普通函数
2. 输入输出明确的函数
3. 无复杂外部依赖的函数
4. 简单类成员函数
```

暂不优先支持：

```text
1. 多线程函数
2. 网络请求函数
3. 数据库操作函数
4. GUI 相关函数
5. 复杂模板函数
```

输出：

```cpp
TEST(FunctionTest, BasicCase) {
    EXPECT_EQ(func(input), expected);
}
```

验收标准：

```text
系统能够为简单函数生成可编译的 GoogleTest 测试文件。
```

## FR-09 测试执行功能

系统能够运行生成的测试用例。

测试流程：

```text
生成测试文件
  ↓
更新或生成 CMake 测试配置
  ↓
重新构建测试目标
  ↓
执行 ctest
  ↓
捕获测试结果
  ↓
解析测试通过或失败
```

输出：

```text
测试用例数量
通过数量
失败数量
失败原因
测试日志
```

验收标准：

```text
系统能够运行 GoogleTest，并展示测试结果。
```

## FR-10 诊断报告生成功能

系统需要生成结构化诊断报告。

报告内容：

```text
1. 项目基本信息
2. 项目结构扫描结果
3. 构建命令
4. 构建状态
5. 原始日志摘要
6. 错误列表
7. AI 错误解释
8. 修复建议
9. 生成的测试用例
10. 测试运行结果
11. 总结与后续建议
```

报告格式：

```text
Markdown
HTML
```

验收标准：

```text
用户可以在页面查看报告，并可以导出 Markdown 或 HTML 文件。
```

## FR-11 AI 开发过程记录管理功能

为了体现 AI 原生开发流程，项目需要记录 AI 工具在开发过程中的使用情况。

记录内容包括：

```text
1. 需求分析阶段使用记录
2. 架构设计阶段使用记录
3. 后端代码生成记录
4. 前端代码生成记录
5. 单元测试生成记录
6. 调试问答记录
7. 代码库检索使用记录
8. 代码修改前后对比
9. 最终采纳或未采纳说明
```

第一版可以先用文档方式记录，后续可在系统中增加“AI 开发记录”页面。

验收标准：

```text
项目文档中能够展示 AI 辅助开发的完整过程。
```

## 九、非功能需求

## NFR-01 可运行性

系统必须能够本地运行，并具备部署到华为云服务器的能力。

最低要求：

```text
后端服务可启动
前端页面可访问
数据库可初始化
项目上传、构建、分析、报告流程可跑通
```

## NFR-02 可复现性

项目代码需要包含：

```text
1. 环境依赖说明
2. 本地运行步骤
3. Docker 部署步骤
4. 华为云部署步骤
5. 测试样例
6. 常见问题说明
```

## NFR-03 安全性

由于系统需要处理用户上传的 C/C++ 工程，必须具备基础安全措施。

第一版要求：

```text
1. 限制上传文件大小
2. 限制上传文件类型
3. 防止 zip 路径穿越
4. 构建任务设置超时时间
5. 测试任务设置超时时间
6. 工作目录隔离
```

进阶版本：

```text
1. Docker 容器隔离构建环境
2. CPU / 内存限制
3. 自动清理临时文件
```

## NFR-04 易用性

用户操作应尽可能简单。

理想流程：

```text
上传项目
点击构建
查看错误
查看 AI 分析
生成测试
运行测试
查看报告
```

## NFR-05 可维护性

后端模块需要清晰拆分。

建议模块：

```text
ProjectManager       项目管理
FileManager          文件管理
BuildRunner          构建执行
LogParser            日志解析
CodeContextReader    代码上下文读取
AgentService         AI 诊断服务
TestGenerator        测试生成
TestRunner           测试执行
ReportGenerator      报告生成
TaskManager          任务管理
```

## 十、第一版 MVP 目标

第一版 MVP 不追求功能多，而追求完整闭环。

第一版必须跑通：

```text
上传 CMake C++ 项目
  ↓
扫描项目结构
  ↓
执行 cmake 构建
  ↓
捕获构建日志
  ↓
解析编译错误
  ↓
读取相关代码上下文
  ↓
生成 AI 错误解释
  ↓
生成简单测试建议
  ↓
输出诊断报告
```

第一版可以暂时不做：

```text
1. 自动修改源代码
2. 一键应用 patch
3. 支持所有 Makefile 项目
4. 支持复杂测试覆盖率统计
5. 多用户权限系统
6. 完整 Docker 隔离执行
7. 复杂代码向量检索
```

## 十一、第一版需要跑通的具体流程

## 流程名称

**MVP-01：CMake C++ 项目构建失败诊断流程**

## 流程目标

验证系统能否完成从项目上传到构建失败诊断报告输出的最小闭环。

## 输入条件

准备一个标准 CMake C++ 项目，项目中包含一个典型编译错误。

示例项目结构：

```text
sample_project/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   └── calculator.cpp
├── include/
│   └── calculator.h
└── README.md
```

人为制造一个错误，例如：

```cpp
std::cout << add(1, 2) << std::endl
```

缺少分号。

## 详细流程

### Step 1：用户上传项目

用户在前端页面上传 `sample_project.zip`。

系统执行：

```text
1. 接收 zip 文件
2. 保存到 uploads 目录
3. 解压到 workspace/projects/{project_id}/source
4. 创建项目记录
5. 返回 project_id
```

预期结果：

```text
上传成功
页面显示项目名称和项目 ID
```

### Step 2：系统扫描项目结构

系统扫描项目目录。

系统执行：

```text
1. 检测 CMakeLists.txt
2. 统计 .cpp 文件
3. 统计 .h / .hpp 文件
4. 判断是否存在 main 函数
5. 判断是否已有 tests 目录
```

预期结果：

```json
{
  "project_type": "cmake",
  "source_files": 2,
  "header_files": 1,
  "has_main": true,
  "has_tests": false
}
```

### Step 3：用户点击“开始构建”

前端调用接口：

```text
POST /api/projects/{project_id}/build
```

系统创建构建任务：

```text
task_id = build_xxx
status = pending
```

随后后台执行构建。

### Step 4：后端执行 CMake 构建

系统执行：

```bash
cmake -S source -B build
cmake --build build
```

系统捕获：

```text
stdout
stderr
exit code
构建耗时
```

预期结果：

```text
构建失败
任务状态变为 failed
构建日志被保存
```

### Step 5：系统解析构建日志

系统从构建日志中提取错误信息。

示例输出：

```json
{
  "file": "src/main.cpp",
  "line": 12,
  "column": 35,
  "level": "error",
  "type": "syntax_error",
  "message": "expected ';' before 'return'"
}
```

预期结果：

```text
页面展示错误文件、行号、错误类型和原始错误信息。
```

### Step 6：系统读取相关代码上下文

系统根据错误位置读取 `src/main.cpp` 附近代码。

例如读取错误行前后 20 行：

```text
main.cpp: 第 1 行到第 30 行
```

预期结果：

```text
系统获得用于 AI 分析的代码上下文。
```

### Step 7：系统生成 AI 错误诊断

系统将以下内容传入 AI 诊断模块：

```text
1. 项目结构
2. 构建命令
3. 原始错误日志
4. 结构化错误信息
5. 相关代码上下文
```

AI 输出：

```json
{
  "error_reason": "main.cpp 第 12 行语句末尾缺少分号，导致编译器在后续 return 语句前发现语法错误。",
  "fix_suggestion": "在第 12 行 std::endl 后添加分号。",
  "suggested_code": "std::cout << add(1, 2) << std::endl;",
  "confidence": "high"
}
```

预期结果：

```text
前端展示自然语言错误解释和修复建议。
```

### Step 8：系统生成诊断报告

系统生成 Markdown 或 HTML 报告。

报告内容包括：

```text
1. 项目名称
2. 项目结构
3. 构建命令
4. 构建状态
5. 错误信息
6. 错误原因解释
7. 修复建议
8. 后续测试建议
```

预期结果：

```text
用户可以在页面查看诊断报告。
```

## 十二、第二个 MVP 流程

## 流程名称

**MVP-02：简单函数 GoogleTest 测试生成流程**

## 流程目标

验证系统能否为简单 C++ 函数生成 GoogleTest 测试用例，并运行测试。

## 输入条件

项目中存在简单函数：

```cpp
int add(int a, int b) {
    return a + b;
}
```

## 详细流程

```text
1. 系统扫描 calculator.h 和 calculator.cpp
2. 提取 add 函数声明
3. 调用 AI 生成 GoogleTest 测试用例
4. 在 tests 目录生成 test_calculator.cpp
5. 更新 CMakeLists.txt 或生成测试 CMake 配置
6. 执行 cmake --build build
7. 执行 ctest
8. 解析测试结果
9. 输出测试报告
```

预期结果：

```text
系统成功生成测试文件
测试项目能够编译
ctest 运行通过
页面展示测试通过结果
```

## 十三、第一版页面需求

第一版至少需要以下页面：

```text
1. 首页
   - 项目介绍
   - 功能入口

2. 项目上传页
   - 上传 zip
   - 显示上传状态

3. 项目详情页
   - 项目结构
   - 文件统计
   - 构建入口

4. 构建日志页
   - 原始日志
   - 构建状态
   - 错误列表

5. AI 诊断页
   - 错误原因
   - 修复建议
   - 相关代码片段

6. 测试生成页
   - 函数列表
   - 生成测试按钮
   - 测试代码预览

7. 测试结果页
   - 测试数量
   - 通过数量
   - 失败数量
   - 失败日志

8. 诊断报告页
   - 完整报告
   - 导出 Markdown / HTML
```

## 十四、第一版后端接口设计

```text
POST /api/projects/upload
上传项目压缩包

GET /api/projects
获取项目列表

GET /api/projects/{project_id}
获取项目详情

POST /api/projects/{project_id}/scan
扫描项目结构

POST /api/projects/{project_id}/build
启动构建任务

GET /api/tasks/{task_id}
查询任务状态

GET /api/projects/{project_id}/logs/build
获取构建日志

GET /api/projects/{project_id}/errors
获取错误解析结果

POST /api/projects/{project_id}/diagnose
生成 AI 错误诊断

POST /api/projects/{project_id}/generate-tests
生成测试用例

POST /api/projects/{project_id}/run-tests
运行测试

GET /api/projects/{project_id}/report
获取诊断报告
```

## 十五、第一版数据表设计

### projects 表

```text
id
name
upload_path
source_path
project_type
created_at
updated_at
```

### tasks 表

```text
id
project_id
task_type
status
start_time
end_time
exit_code
log_path
```

### build_errors 表

```text
id
project_id
task_id
file
line
column
level
error_type
message
raw_log
```

### diagnoses 表

```text
id
project_id
error_id
error_reason
fix_suggestion
suggested_code
confidence
created_at
```

### test_results 表

```text
id
project_id
task_id
total_tests
passed_tests
failed_tests
raw_log
created_at
```

### reports 表

```text
id
project_id
report_type
report_path
created_at
```

## 十六、第一版验收标准

第一版完成后，应满足以下标准：

```text
1. 能上传一个标准 CMake C++ 项目
2. 能正确解压并扫描项目结构
3. 能自动执行 cmake 构建
4. 能捕获并保存构建日志
5. 能解析至少 5 类常见编译错误 构建
4. 能捕
6. 能读取错误代码上下文
7. 能生成自然语言错误解释
8. 能生成至少一种简单 GoogleTest 测试用例
9. 能运行测试并展示结果
10. 能生成 Markdown 或 HTML 诊断报告
11. 有基本 Web 页面展示完整流程
12. 有 README 和本地运行说明
```

## 十七、第一版成功标志

第一版成功的标志不是功能很多，而是闭环跑通。

最终演示应该能够展示：

```text
上传一个有错误的 C++ CMake 项目
  ↓
系统自动构建失败
  ↓
系统解析出错误位置
  ↓
系统解释错误原因
  ↓
系统给出修复建议
  ↓
系统生成测试用例
  ↓
系统运行测试
  ↓
系统输出诊断报告
```

只要这个流程能够稳定跑通，项目就已经具备基础可展示价值。

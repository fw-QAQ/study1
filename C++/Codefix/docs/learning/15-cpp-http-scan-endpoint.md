# 第十五阶段：C++ HTTP 项目扫描接口

## 本阶段目标

第十四阶段已经把项目导入接口迁移到正式 C++ HTTP 服务：

```text
POST /api/projects/import
```

第十五阶段继续迁移第二个短任务接口：

```text
POST /api/projects/{id}/scan
```

它的作用是扫描已经导入 workspace 的项目源码目录，并返回前端可以直接展示的结构化结果。

## 为什么第二个迁移 scan

`scan` 仍然是一个轻量接口：

```text
HTTP 请求
  -> project_id
  -> workspace/projects/<id>/source
  -> ProjectScanner::scan()
  -> JSON 响应
```

它不执行构建、不解析日志、不生成报告，因此非常适合在 `import` 之后迁移。

这样可以继续验证正式 C++ HTTP 服务的几个关键能力：

```text
1. 路由可以识别 /api/projects/{id}/scan。
2. HTTP 层能根据 project_id 找到 workspace/source。
3. HTTP 层能复用 codefix_core 的 ProjectScanner。
4. JSON 字段能保持和 Python bridge 兼容。
```

## 本阶段新增能力

`codefix_server` 现在支持：

```text
GET  /api/health
POST /api/projects/import
POST /api/projects/{id}/scan
OPTIONS *
```

扫描响应格式：

```json
{
  "project_type": "cmake",
  "source_files": 2,
  "header_files": 1,
  "has_cmake": true,
  "has_makefile": false,
  "has_main": true,
  "has_tests": false,
  "build_files": ["CMakeLists.txt"],
  "source_paths": ["src/calculator.cpp", "src/main.cpp"],
  "header_paths": ["include/calculator.h"],
  "main_files": ["src/main.cpp"],
  "test_dirs": []
}
```

这些字段和 `frontend/api.js` 当前期望的字段一致。

## 新增的服务层函数

```text
split_path()
append_json_string_array()
make_scan_body()
handle_scan_project()
```

它们的职责分别是：

```text
split_path
  把 URL path 拆成路由片段，用于识别 /api/projects/{id}/scan。

append_json_string_array
  统一序列化 ProjectScan 中的路径数组。

make_scan_body
  把 ProjectScan 结构体转换成前端兼容 JSON。

handle_scan_project
  根据 project_id 找到 workspace source，并调用 ProjectScanner。
```

## 为什么保持 snake_case 字段

C++ 代码里结构体字段已经是 snake_case 风格，Python bridge 返回给前端的字段也是 snake_case。

本阶段继续保持：

```text
project_type
source_files
header_files
has_cmake
source_paths
```

这样做是为了：

```text
1. 前端不用区分 Python bridge 和 C++ server。
2. smoke 和手动 curl 输出更容易对比。
3. 后续迁移 diagnose/test-flow 时可以沿用同一约定。
```

## 和 ProjectScanner 的关系

HTTP 层不自己遍历目录，而是调用：

```text
ProjectScanner::scan(source_dir)
```

这样设计符合当前架构：

```text
HTTP 层
  只负责协议、路由、参数和 JSON。

codefix_core
  负责真实业务能力。
```

这也保证 CLI 的 `codefix_mvp scan` 和 HTTP 的 `/api/projects/{id}/scan` 使用同一套扫描逻辑。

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
  -d '{"name":"cpp_scan_001","sourcePath":"/home/zhilin/projects/codefix-agent/sample_project"}'
```

再扫描：

```bash
curl -X POST http://127.0.0.1:8765/api/projects/cpp_scan_001/scan
```

预期看到：

```text
"project_type": "cmake"
"source_files": 2
"header_files": 1
"has_cmake": true
"source_paths": [...]
```

## 本阶段完成标准

本阶段完成时应满足：

```text
1. codefix_server 能编译。
2. health endpoint 仍返回 0.15.0。
3. import endpoint 仍能导入 sample_project。
4. scan endpoint 能返回 cmake 项目结构。
5. 现有 CTest 仍全部通过。
```

## 下一步

下一步建议迁移：

```text
POST /api/projects/{id}/diagnose
```

这个接口会进入长任务边界，需要特别处理：

```text
构建失败但 HTTP 成功
进度信息
报告路径
错误列表
源码上下文
诊断建议
```

因此下一阶段会比 `import` 和 `scan` 更复杂。

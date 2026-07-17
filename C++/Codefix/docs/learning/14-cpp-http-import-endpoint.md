# 第十四阶段：C++ HTTP 项目导入接口

## 本阶段目标

第十三阶段已经证明 `codefix_server` 可以作为正式 C++ HTTP 服务启动，并返回：

```text
GET /api/health
```

第十四阶段迁移第一个真实业务接口：

```text
POST /api/projects/import
```

它的作用是把用户给出的源码目录导入到 CodeFix 的 workspace 中。

## 为什么先迁移 import

`import` 是最适合第一个迁移的接口，因为它只涉及文件管理，不涉及长时间构建任务。

它的后端依赖很清晰：

```text
HTTP JSON
  -> name/sourcePath
  -> FileManager::import_source_tree()
  -> workspace/<project_id>/source
  -> JSON 响应
```

相比之下，`diagnose` 会涉及：

```text
构建执行
日志解析
源码上下文
诊断生成
报告写入
进度通知
构建失败但服务成功的语义区分
```

所以先迁移 `import` 可以让我们只关注：

```text
POST body 读取
Content-Length
简单 JSON 字段解析
FileManager 复用
响应字段兼容前端
```

## 本阶段新增能力

`codefix_server` 现在支持：

```text
GET  /api/health
POST /api/projects/import
OPTIONS *
```

导入请求：

```json
{
  "name": "sample_cpp",
  "sourcePath": "/home/zhilin/projects/codefix-agent/sample_project"
}
```

导入响应：

```json
{
  "id": "sample_cpp",
  "name": "sample_cpp",
  "sourcePath": ".../workspace/projects/sample_cpp/source",
  "workspace": ".../workspace/projects/sample_cpp"
}
```

这个响应格式和 Python bridge 保持一致，所以 `frontend/api.js` 不需要修改。

## 为什么扩展 HTTP 请求解析

第十三阶段只需要读请求第一行：

```text
GET /api/health HTTP/1.1
```

第十四阶段开始要处理 POST JSON，因此必须支持：

```text
请求头
Content-Length
请求体
```

新增的请求解析逻辑会先读到：

```text
\r\n\r\n
```

也就是 HTTP header 结束位置，然后根据 `Content-Length` 继续读取完整 body。

这样做可以避免 JSON 没读完就开始解析。

## 为什么暂时使用轻量 JSON 解析

当前接口只需要两个字符串字段：

```text
name
sourcePath
```

所以本阶段没有引入外部 JSON 库，而是实现一个很小的字符串字段解析函数。

这样做的原因是：

```text
1. 避免新增依赖，保证 ubuntu-vm 直接构建。
2. 当前字段简单，轻量解析足够验证服务边界。
3. 后续接口复杂后，可以统一替换为正式 JSON 库。
```

这个选择是阶段性的，不是最终 JSON 方案。

## 和 FileManager 的关系

导入接口不自己复制文件，而是调用：

```text
FileManager::import_source_tree()
```

这样设计是为了让 HTTP 服务复用已有文件安全边界：

```text
项目 id 规范化
workspace 标准目录
source/build/logs/reports 分区
拒绝 symlink
安全路径解析
```

HTTP 层只做：

```text
参数读取
参数校验
调用 FileManager
返回 JSON
```

这和之前确定的架构原则一致：业务能力留在 `codefix_core`，HTTP 层只做协议适配。

## 运行方式

在 `ubuntu-vm` 项目根目录执行：

```bash
cmake -S . -B build
cmake --build build --target codefix_server
./build/codefix_server --host 127.0.0.1 --port 8765 \
  --workspace-root /home/zhilin/projects/codefix-agent/workspace/projects
```

另一个终端验证：

```bash
curl -X POST http://127.0.0.1:8765/api/projects/import \
  -H "Content-Type: application/json" \
  -d '{"name":"sample_cpp","sourcePath":"/home/zhilin/projects/codefix-agent/sample_project"}'
```

预期看到：

```text
"id": "sample_cpp"
"sourcePath": ".../workspace/projects/sample_cpp/source"
"workspace": ".../workspace/projects/sample_cpp"
```

## 本阶段完成标准

本阶段完成时应满足：

```text
1. codefix_server 能编译。
2. GET /api/health 仍然可用。
3. POST /api/projects/import 能导入 sample_project。
4. workspace/projects/<id>/source 中出现源码文件。
5. 现有 CTest 仍然通过。
```

## 下一步

下一步建议迁移：

```text
POST /api/projects/{id}/scan
```

它只需要读取 workspace 中已经导入的 source 目录，然后调用：

```text
ProjectScanner::scan()
```

这仍然是一个短任务，适合作为第二个迁移接口。

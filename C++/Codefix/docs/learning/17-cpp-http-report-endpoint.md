# 第十七阶段：C++ HTTP Markdown 报告读取接口

## 本阶段目标

第十六阶段已经把完整诊断接口迁移到正式 C++ HTTP 服务：

```text
POST /api/projects/{id}/diagnose
```

这个接口会运行诊断闭环，并由 `ReportGenerator` 写出：

```text
workspace/projects/<id>/reports/diagnosis.md
```

第十七阶段继续迁移报告读取接口：

```text
GET /api/projects/{id}/report/markdown
```

这样正式 C++ 服务就可以覆盖前端主流程：

```text
导入项目 -> 扫描项目 -> 运行诊断 -> 读取报告
```

## 为什么报告接口用 GET

报告读取不改变服务器状态，只是读取已经存在的 `diagnosis.md`。

因此它适合设计成：

```text
GET /api/projects/{id}/report/markdown
```

而不是 `POST`。

这符合 HTTP 语义：

```text
POST diagnose
  触发一次诊断任务，会运行构建、解析日志、生成报告。

GET report/markdown
  读取上一次诊断生成的报告，不重新执行构建。
```

## 为什么返回 Markdown 原文

前端的 `CodeFixApi.getReport()` 当前通过 `requestText()` 读取报告：

```text
response.text()
```

所以本阶段保持接口契约：

```text
Content-Type: text/markdown; charset=utf-8
Body: diagnosis.md 原文
```

报告本身已经是面向人阅读的产物，不需要再包进 JSON：

```json
{
  "markdown": "..."
}
```

直接返回文本有几个好处：

```text
1. 前端可以直接放进报告预览区。
2. 以后做下载接口时可以复用同一份内容。
3. Markdown 模板和诊断 JSON 响应继续保持职责分离。
```

## 本阶段新增能力

`codefix_server` 现在支持：

```text
GET  /api/health
POST /api/projects/import
POST /api/projects/{id}/scan
POST /api/projects/{id}/diagnose
GET  /api/projects/{id}/report/markdown
OPTIONS *
```

报告读取成功时返回：

```text
HTTP 200
Content-Type: text/markdown; charset=utf-8

# CodeFix-Agent MVP Diagnosis Report
...
```

如果报告还没有生成，返回：

```text
HTTP 404
diagnosis report not found
```

这意味着前端应该先运行诊断，再读取报告。

## 新增的服务层函数

```text
read_text_file()
handle_report_markdown()
```

它们的职责分别是：

```text
read_text_file
  读取 UTF-8 文本文件完整内容。

handle_report_markdown
  根据 project_id 定位 workspace/reports/diagnosis.md，并把 Markdown 原文作为 HTTP 响应返回。
```

## 为什么不允许前端传 report_path

第十六阶段的诊断响应里已经返回了 `report_path`，但第十七阶段的读取接口仍然只接受：

```text
project_id
```

不接受任意文件路径。

这是为了保持文件读取边界：

```text
HTTP 请求
  -> project_id
  -> workspace/projects/<id>/reports/diagnosis.md
```

如果让前端直接传路径，后端就必须处理更多路径安全问题。当前第一版只读固定报告文件，更简单也更安全。

## 运行方式

在 `ubuntu-vm` 项目根目录执行：

```bash
cmake --build build --target codefix_server
./build/codefix_server --host 127.0.0.1 --port 8765 \
  --workspace-root /home/zhilin/projects/codefix-agent/workspace/projects
```

另一个终端先导入并诊断：

```bash
curl -X POST http://127.0.0.1:8765/api/projects/import \
  -H "Content-Type: application/json" \
  -d '{"name":"cpp_report_001","sourcePath":"/home/zhilin/projects/codefix-agent/sample_project"}'

curl -X POST http://127.0.0.1:8765/api/projects/cpp_report_001/diagnose
```

然后读取报告：

```bash
curl http://127.0.0.1:8765/api/projects/cpp_report_001/report/markdown
```

预期看到：

```text
# CodeFix-Agent MVP Diagnosis Report
## Build Evidence
## Error Details
## Recommended Next Steps
```

## 本阶段完成标准

本阶段完成时应满足：

```text
1. codefix_server 能编译。
2. health endpoint 返回 0.17.0。
3. diagnose endpoint 能生成 reports/diagnosis.md。
4. report/markdown endpoint 能返回 Markdown 原文。
5. 报告不存在时返回 404。
6. 现有 CTest 仍全部通过。
```

## 下一步

下一步建议迁移：

```text
POST /api/projects/{id}/tests/flow
```

迁移后，正式 C++ 服务就能覆盖第一版前端完整演示链路：

```text
导入 -> 扫描 -> 诊断 -> 报告 -> 生成并运行测试
```

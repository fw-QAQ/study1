# 第十一阶段：轻量前端工作流架构

## 本阶段目标

这一阶段先不使用复杂前端工程化工具，而是采用：

```text
HTML + CSS + JavaScript + Vue 3
```

目标是先做出一个能看、能点、能展示 CodeFix-Agent 结果的浏览器工作台。

## 为什么降低前端复杂度

上一版设计包含：

```text
TypeScript
Vite
Vue Router
Pinia
Element Plus
```

这些工具本身都很好，但对当前项目阶段来说会带来额外学习成本。

现在你的主要任务是理解 CodeFix-Agent 的完整链路：

```text
项目导入
项目扫描
构建诊断
日志查看
错误解释
测试生成
测试执行
报告查看
```

所以前端第一版应该服务这个目标，而不是先学习完整前端工程体系。

## 本阶段采用的前端形式

前端目录设计为：

```text
frontend/
  index.html
  styles.css
  app.js
  api.js
  mock-data.js
  vendor/
    vue.global.js
```

每个文件只承担一个简单职责：

```text
index.html
  写页面结构。

styles.css
  写页面样式。

app.js
  写 Vue 状态和按钮事件。

api.js
  封装 mock 或真实后端请求。

mock-data.js
  保存模拟数据。

vendor/vue.global.js
  保存本地 Vue 3 文件，避免依赖外网。
```

## 本阶段需要学习的 Vue 知识

第一版只需要掌握：

```text
createApp
data
methods
v-if
v-for
v-model
@click
{{ }}
```

这些知识已经足够完成一个项目工作台。

暂时不用学习：

```text
单文件组件
TypeScript
Pinia
Vue Router
打包配置
组件库主题
```

## 页面设计

第一版是一个单页工作台，不做多页面路由。

页面区域：

```text
顶部状态栏
项目导入区
项目扫描区
构建诊断区
错误诊断区
测试生成与执行区
报告预览区
```

每个区域对应后端已有能力：

```text
项目导入区
  -> import-source / workspace

项目扫描区
  -> scan

构建诊断区
  -> run

错误诊断区
  -> LogParser / CodeContextReader / AgentService 的结果

测试生成与执行区
  -> test-flow

报告预览区
  -> reports/diagnosis.md
```

## 为什么先用 Mock 数据

当前后端主要能力已经通过 CLI 验证，但 HTTP API 还没有正式完成。

因此前端可以先用 `mock-data.js`：

```text
让页面先跑起来
让你先学习 Vue 的状态绑定
让 UI 结构先定下来
避免前端开发被后端 API 阻塞
```

等后端 API 做好后，只需要替换 `api.js` 里的实现。

页面代码仍然调用：

```text
CodeFixApi.scanProject()
CodeFixApi.runDiagnosis()
CodeFixApi.runTestFlow()
CodeFixApi.getReport()
```

但数据来源可以从 mock 切换为真实 `fetch`。

## 本阶段验收标准

架构修改完成后，下一步实现时需要达到：

```text
1. 直接打开 frontend/index.html 能看到页面。
2. 页面上能看到项目导入、扫描、诊断、测试、报告几个区域。
3. 点击按钮能通过 mock 数据模拟完整流程。
4. 页面能展示错误列表、代码上下文、诊断建议和测试结果。
5. 后续只改 api.js，就能接真实后端。
```

## 后续升级路径

轻量版跑通后，再逐步升级：

```text
1. 接真实 HTTP API。
2. 把 app.js 拆成多个 JS 模块。
3. 引入 Vite。
4. 引入 Vue Router。
5. 引入 TypeScript。
6. 引入组件库。
```

这样的顺序更适合学习：每一步都有能运行的结果，不会一开始就被工具链卡住。

## 本阶段结论

第一版前端就按：

```text
HTML + CSS + JavaScript + Vue 3
```

来实现。

这个方案更轻、更容易理解，也足够完成 CodeFix-Agent 的 MVP 演示。

## 本次实现结果

已经创建轻量前端工作台：

```text
frontend/
  index.html
  styles.css
  app.js
  api.js
  mock-data.js
  README.md
  vendor/vue.global.js
```

当前运行方式：

```text
直接用浏览器打开 frontend/index.html
```

当前模式：

```text
mock
```

也就是说，页面现在使用 `mock-data.js` 中的数据模拟完整流程。这样可以先学习页面结构、Vue 状态绑定和按钮事件，不被后端 HTTP API 阻塞。

前后端分离边界：

```text
页面按钮
  -> app.js
  -> CodeFixApi
  -> api.js
  -> mock 数据或未来 HTTP API
```

页面不会直接运行 CMake、g++、CTest，也不会直接读取 workspace 文件。

后续接真实后端时，优先修改：

```text
frontend/api.js
```

不要在页面组件里直接写后端请求细节。

## 本次补充：开发期 API 桥接层

为了让轻量前端从 mock 走向真实后端，但又不马上引入复杂的 C++ Web 框架，本阶段新增：

```text
scripts/dev_api_server.py
```

它的职责是：

```text
浏览器 HTTP 请求
  -> Python 开发 API bridge
  -> build/codefix_mvp CLI
  -> workspace/logs/reports
  -> JSON 或 Markdown 响应
```

为什么这样设计：

```text
1. 后端核心能力已经在 C++ CLI 中完成并通过 CTest 验证。
2. 前端需要的是 HTTP 契约，不应该直接运行 CMake、g++ 或 CTest。
3. Python 标准库足够搭建开发期桥接服务，不会增加新的依赖学习成本。
4. 以后替换成正式 C++ HTTP 服务时，只要保持接口路径和 JSON 字段稳定，前端不用重写页面逻辑。
```

前端现在有两个模式：

```text
mock
  使用 frontend/mock-data.js，适合学习 Vue 状态和页面交互。

api
  请求 http://127.0.0.1:8765/api，由 bridge 调用 codefix_mvp。
```

运行顺序：

```bash
cmake -S . -B build
cmake --build build
python3 scripts/dev_api_server.py --host 127.0.0.1 --port 8765
```

然后打开：

```text
frontend/index.html
```

页面中设置：

```text
后端模式 = api
API 地址 = http://127.0.0.1:8765/api
```

本阶段要掌握的重点不是 HTTP 框架本身，而是前后端分离的边界：

```text
app.js
  只处理页面状态和按钮流程。

api.js
  统一封装 mock/api 两种数据来源。

dev_api_server.py
  把 HTTP 请求转换成 codefix_mvp CLI 调用。

C++ backend
  继续负责扫描、构建、日志解析、诊断、报告和测试生成。
```

这个结构让项目保持“每一层只做一件事”：页面负责展示，API 层负责协议，CLI 负责核心业务。

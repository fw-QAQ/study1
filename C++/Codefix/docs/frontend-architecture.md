# CodeFix-Agent 轻量前端架构设计 V0.2

## 1. 调整原因

上一版前端架构采用：

```text
Vue 3 + TypeScript + Vite + Vue Router + Pinia + Element Plus
```

这套方案适合较完整的工程化前端，但对当前学习阶段来说复杂度偏高。CodeFix-Agent 现在更需要先把浏览器工作流跑通，而不是先学习完整前端工程体系。

因此第一版前端调整为：

```text
HTML + CSS + JavaScript + Vue 3
```

这版架构的目标是：用最少的前端工具，把后端已经完成的诊断、报告、测试能力展示出来。

## 2. 第一版技术栈

必选：

```text
HTML
CSS
JavaScript
Vue 3 global build
```

暂不使用：

```text
TypeScript
Pinia
Vue Router
Element Plus
Vite
Webpack
复杂组件库
```

Vue 3 使用方式：

```html
<script src="./vendor/vue.global.js"></script>
<script src="./app.js"></script>
```

开发早期也可以临时使用 CDN：

```html
<script src="https://unpkg.com/vue@3/dist/vue.global.js"></script>
```

但正式提交项目时，建议把 `vue.global.js` 下载到本地 `frontend/vendor/`，避免演示时依赖外网。

## 3. 架构原则

### 3.1 单页优先

第一版不做多页面路由，也不做复杂导航。

浏览器打开：

```text
frontend/index.html
```

直接进入一个工作台页面。

### 3.2 前端只做展示和交互

前端负责：

```text
展示项目状态
触发扫描、诊断、测试动作
展示日志、错误、诊断、报告
管理页面上的 loading 和选中状态
```

前端不负责：

```text
运行 CMake
运行 g++
运行 CTest
解析编译日志
生成诊断建议
直接读取 workspace 文件
```

这些仍然属于后端职责。

### 3.3 先 mock，后接 API

如果后端 HTTP API 尚未完成，前端先使用 `mock-data.js` 展示真实结构的数据。

Mock 数据必须来自当前 CLI 已经输出过的字段，例如：

```text
project_type
source_files
build_success
parsed_errors
error_type
confidence
test_success
passed_tests
report
```

这样以后接 HTTP API 时，页面不用大改。

## 4. 目录结构

第一版前端目录建议：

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

每个文件职责：

```text
index.html
  页面骨架，挂载 Vue 应用，组织几个主要区域。

styles.css
  全局样式、布局、颜色、按钮、表格、日志区、代码区。

app.js
  Vue 应用入口，保存页面状态，处理按钮点击和区域切换。

api.js
  封装后端请求。早期可以从 mock-data.js 返回数据，后续切换成 fetch。

mock-data.js
  保存一份模拟项目、构建错误、诊断结果、测试结果和报告内容。

vendor/vue.global.js
  本地 Vue 3 运行文件，避免依赖外网。
```

不拆太细的原因是：第一版重点是学习 Vue 3 的状态绑定和事件处理，不是先学习大型前端目录规范。

## 5. 页面结构

第一版采用一个工作台页面，分成六个区域。

```text
顶部状态栏
项目导入区
项目扫描区
构建诊断区
错误诊断区
测试生成与执行区
报告预览区
```

### 5.1 顶部状态栏

展示：

```text
项目名称
项目 ID
当前阶段
后端连接状态
```

当前阶段可以用简单字符串表示：

```text
未导入
已导入
已扫描
构建失败
诊断完成
测试完成
报告完成
```

### 5.2 项目导入区

第一版支持两种输入：

```text
1. 输入虚拟机上的项目路径。
2. 选择 zip 文件，后续接上传 API。
```

当前你用 VSCode SSH 连接 `ubuntu-vm`，所以本地路径导入很实用。

对应后端能力：

```text
import-source
workspace
```

### 5.3 项目扫描区

展示 `ProjectScanner` 结果：

```text
project_type
source_files
header_files
has_cmake
has_makefile
has_main
has_tests
source_paths
header_paths
main_files
test_dirs
```

交互：

```text
点击“扫描项目”
显示扫描中
显示扫描结果
扫描失败时显示错误消息
```

### 5.4 构建诊断区

展示构建结果：

```text
builder
configure_exit_code
build_exit_code
build_success
configure_log
build_log
parsed_errors
report
```

交互：

```text
点击“运行诊断”
显示 1/5 scanning project 等进度
构建失败时显示错误列表
构建成功时显示成功状态
```

这里对应当前 CLI：

```text
codefix_mvp run <source_dir> <project_workspace>
```

### 5.5 错误诊断区

展示：

```text
错误列表
当前选中错误
源码上下文
错误原因
影响范围
修复建议
建议代码
测试建议
置信度
```

第一版可以不做复杂代码编辑器，只用：

```html
<pre><code></code></pre>
```

显示代码上下文。

### 5.6 测试生成与执行区

展示第十阶段测试能力：

```text
test_generation_success
generated_function_count
generated_functions
test_success
total_tests
passed_tests
failed_tests
ctest_log
```

交互：

```text
点击“生成并运行测试”
显示测试生成状态
显示测试执行结果
显示 CTest 日志摘要
```

对应当前 CLI：

```text
codefix_mvp test-flow <source_dir> <project_workspace>
```

### 5.7 报告预览区

展示：

```text
diagnosis.md 内容
报告路径
刷新报告按钮
```

第一版不需要 Markdown 渲染库，先用纯文本预览：

```html
<pre>{{ reportMarkdown }}</pre>
```

后续再引入 Markdown 渲染。

## 6. Vue 应用状态设计

不使用 Pinia，直接在 `app.js` 里用 Vue 的 `reactive` 或 `data`。

建议状态：

```js
const app = Vue.createApp({
  data() {
    return {
      backendMode: 'mock',
      currentStage: '未导入',
      loading: false,
      errorMessage: '',

      project: null,
      scan: null,
      build: null,
      errors: [],
      selectedErrorIndex: 0,
      contexts: [],
      diagnoses: [],
      testGeneration: null,
      testRun: null,
      reportMarkdown: ''
    }
  }
})
```

状态设计原则：

```text
页面上需要展示什么，就保存什么。
先不要抽象复杂 store。
先不要把状态拆到多个文件。
等页面真的变复杂后，再考虑拆分。
```

## 7. API 封装设计

`api.js` 暴露一组简单函数：

```js
window.CodeFixApi = {
  importProject,
  scanProject,
  runDiagnosis,
  runTestFlow,
  getReport
}
```

早期 mock 实现：

```js
async function scanProject(projectId) {
  return window.CodeFixMock.scan
}
```

后续真实 API：

```js
async function scanProject(projectId) {
  const response = await fetch(`/api/projects/${projectId}/scan`, {
    method: 'POST'
  })
  return response.json()
}
```

这样页面代码只调用 `CodeFixApi.scanProject()`，不关心数据来自 mock 还是后端。

## 8. 与后端能力的对应关系

当前后端 CLI 能力和前端按钮的对应关系：

```text
导入项目
  -> codefix_mvp import-source

扫描项目
  -> codefix_mvp scan

运行诊断
  -> codefix_mvp run

生成演示报告
  -> codefix_mvp report-demo

生成并运行测试
  -> codefix_mvp test-flow

查看报告
  -> 读取 reports/diagnosis.md
```

未来 HTTP API 形态：

```text
POST /api/projects/import
POST /api/projects/{id}/scan
POST /api/projects/{id}/diagnose
POST /api/projects/{id}/tests/flow
GET  /api/projects/{id}/report
```

前端第一版先按这些 API 名称设计函数，但内部可以返回 mock 数据。

## 9. 第一版实现顺序

建议下一步按这个顺序写代码：

```text
1. 创建 frontend/index.html。
2. 创建 frontend/styles.css。
3. 下载或临时引用 Vue 3 global build。
4. 创建 frontend/mock-data.js。
5. 创建 frontend/api.js，先返回 mock 数据。
6. 创建 frontend/app.js，挂载 Vue 应用。
7. 实现项目导入区。
8. 实现扫描结果区。
9. 实现构建诊断区。
10. 实现错误诊断区。
11. 实现测试区。
12. 实现报告预览区。
```

第一版验收标准：

```text
直接打开 frontend/index.html 可以看到工作台。
点击按钮可以走完 mock 流程。
页面能展示扫描、构建、错误、诊断、测试、报告。
后续只需要替换 api.js，就能接真实后端。
```

## 10. 学习路线

为了降低学习难度，前端学习顺序建议：

```text
1. HTML 页面结构。
2. CSS 基础布局。
3. JavaScript 对象和数组。
4. Vue createApp。
5. Vue data。
6. Vue methods。
7. v-if。
8. v-for。
9. v-model。
10. fetch API。
```

这十个点足够完成第一版 CodeFix-Agent 前端。

暂时不用学：

```text
TypeScript 泛型
Vue 单文件组件
Pinia store
Vue Router 嵌套路由
构建打包配置
复杂组件库主题定制
```

## 11. 后续升级路径

等轻量版跑通后，再逐步升级：

```text
第一步：HTML/CSS/JS/Vue3 单页工作台
第二步：接真实 HTTP API
第三步：拆分 app.js 为多个模块
第四步：引入 Vite
第五步：引入 Vue Router
第六步：引入 TypeScript
第七步：按需要引入组件库
```

这个升级顺序可以保证每一步都有可运行结果，不会一开始就被前端工程化卡住。

## 12. 结论

第一版前端采用轻量方案：

```text
HTML + CSS + JavaScript + Vue 3
```

它足够支撑 CodeFix-Agent 的 MVP 演示，也更适合当前学习节奏。

后续如果项目需要更复杂的页面、更多状态管理或正式部署，再逐步升级到 Vite、Router、TypeScript 和组件库。

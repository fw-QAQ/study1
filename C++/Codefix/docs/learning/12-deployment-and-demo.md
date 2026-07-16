# 第十二阶段：部署与演示材料

## 本阶段目标

第十二阶段不是继续堆新功能，而是让当前 MVP 能被稳定复现和演示。

当前项目已经具备：

```text
C++ 后端诊断闭环
测试生成与执行闭环
轻量 Vue 前端工作台
开发期 HTTP API bridge
```

这一阶段要补上：

```text
一条清晰的本地部署路径
一个自动化演示冒烟脚本
一份可交付的演示检查清单
```

## 为什么现在要做冒烟脚本

如果只靠手动点击页面演示，会有几个问题：

```text
1. 不容易判断是前端问题、API 问题还是 CLI 问题。
2. 每次演示前都要人工重复同一组接口。
3. 未来替换正式 HTTP 服务时，很难确认接口契约有没有被破坏。
```

所以本阶段新增：

```text
scripts/smoke_dev_api.py
```

它对应的是项目的“验收脚本”，不是业务模块。

## 本阶段新增脚本

```text
scripts/smoke_dev_api.py
```

它会按顺序执行：

```text
1. 启动 scripts/dev_api_server.py。
2. 请求 GET /api/health。
3. 导入 sample_project。
4. 扫描导入后的项目。
5. 运行诊断并确认能得到 syntax_error。
6. 读取 diagnosis.md 报告。
7. 生成并运行测试。
8. 输出 SMOKE_OK。
```

## 为什么脚本自己启动 API bridge

这样做是为了让演示命令尽量简单：

```bash
python3 scripts/smoke_dev_api.py --port 8765
```

如果脚本要求用户先手动启动服务，再跑验证，演示步骤就会变成两个终端、两组命令，初学阶段更容易出错。

脚本也支持复用已经启动的服务：

```bash
python3 scripts/smoke_dev_api.py --use-existing --port 8765
```

这方便调试 API bridge。

## 本阶段要学习的概念

### 1. 冒烟测试

冒烟测试不是完整测试套件。它只验证最关键的主流程是否还活着。

本项目的主流程是：

```text
导入项目
扫描项目
运行诊断
读取报告
生成并运行测试
```

只要这条链路断了，前端演示就没有意义。

### 2. 可复现演示

可复现的意思是：别人按照文档执行同样命令，应该得到同样结果。

当前固定使用 `sample_project`，是因为它有一个确定的语法错误：

```text
expected ';' before 'return'
```

这能稳定触发：

```text
构建失败
日志解析
源码上下文读取
规则诊断
报告生成
```

### 3. 接口契约

前端不关心 API bridge 内部是不是调用 CLI。它只关心接口能否返回稳定字段。

本阶段用脚本固定这些接口：

```text
GET  /api/health
POST /api/projects/import
POST /api/projects/{id}/scan
POST /api/projects/{id}/diagnose
GET  /api/projects/{id}/report/markdown
POST /api/projects/{id}/tests/flow
```

后续把 Python bridge 换成正式 C++ HTTP 服务时，先跑这个脚本，就能快速发现兼容性问题。

## 本阶段运行方式

先构建后端：

```bash
cmake -S . -B build
cmake --build build
```

再运行冒烟脚本：

```bash
python3 scripts/smoke_dev_api.py --port 8765
```

成功结果：

```text
SMOKE_OK
```

它还会输出：

```text
project_workspace=...
report_path=...
passed_tests=...
```

这些就是演示时可以展示的产物位置。

## 本阶段完成标准

本阶段完成时应满足：

```text
1. 有 docs/deployment-guide.md。
2. 有 scripts/smoke_dev_api.py。
3. 冒烟脚本能在 ubuntu-vm 中跑通。
4. 冒烟脚本能确认 diagnosis 返回 syntax_error。
5. 冒烟脚本能确认报告可读取。
6. 冒烟脚本能确认生成测试通过。
```

## 下一步

下一阶段可以从两个方向选一个推进：

```text
1. 把 Python API bridge 替换成正式 C++ HTTP 服务。
2. 继续增强前端，把 API 连接状态、日志路径和错误详情展示得更完整。
```

如果目标是比赛演示，优先增强前端展示；如果目标是工程架构，优先实现正式 HTTP 服务。

## 本次补充：前端连接检查与演示证据

一键冒烟脚本能证明后端链路可用，但演示时用户主要看的是浏览器页面。为了让页面自己也能说明“后端已经连上”，本次补充了前端健康检查：

```text
检查连接
  -> CodeFixApi.checkHealth()
  -> GET /api/health
  -> 展示 service、codefix_bin、workspace_root
```

为什么这一步重要：

```text
1. 页面打开后，用户可以先确认 API bridge 是否启动。
2. 如果 build/codefix_mvp 不存在，页面会在导入项目之前暴露问题。
3. workspace_root 会直接展示出来，方便演示时说明报告、日志和生成测试保存在哪里。
4. 健康检查仍然通过 api.js 封装，页面没有直接写 fetch，前后端分离边界不变。
```

这次前端新增的状态：

```text
backendHealth
backendStatusText
backendStatusClass
```

新增的页面动作：

```text
checkBackendHealth()
```

它和其他按钮一样走 `runAction()`，所以 loading、错误消息和按钮禁用行为保持一致。

更新后的演示顺序：

```text
1. 启动 dev_api_server.py。
2. 打开 frontend/index.html。
3. 后端模式选择 api。
4. 点击“检查连接”。
5. 确认 CLI 可用和 workspace_root。
6. 导入项目。
7. 扫描项目。
8. 运行诊断。
9. 生成并运行测试。
10. 查看报告。
```

## 本次补充：演示证据区

前端现在新增“演示证据”区，用来集中展示每一步产生的关键文件和路径：

```text
后端
  codefix_mvp
  workspace_root

导入
  项目 workspace
  源码目录

构建
  configure 日志
  build 日志

报告
  diagnosis.md

测试
  生成测试工程
  测试源码
  CTest 日志
```

为什么这样设计：

```text
1. 演示时不能只说“系统跑完了”，还要能指出证据在哪里。
2. 日志、报告和测试文件分散在不同模块返回值中，前端集中展示可以降低讲解成本。
3. 证据区只读取已有页面状态，不新增后端接口，避免改变已经验证过的 API bridge。
4. 后续正式 HTTP 服务只要保持字段稳定，证据区也能继续复用。
```

对应前端实现：

```text
evidenceItems
  从 backendHealth、project、build、reportPath、testGeneration、testRun 汇总路径。
```

这个计算属性不保存新状态，只根据已有状态实时生成列表。这样可以避免“页面显示的证据”和真实任务结果不同步。

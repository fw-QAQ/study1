# 第 7 阶段：CodeContextReader 源码上下文读取器

## 学习目标

第 6 阶段已经能从构建日志中解析出：

```text
file
line
column
type
message
```

第 7 阶段要做的是：根据 `file + line` 回到源码中读取错误附近的几行代码。

这一步很重要，因为诊断系统不能只告诉用户：

```text
main.cpp:9:54: expected ';' before 'return'
```

还应该展示：

```cpp
   7 |     // ...
   8 |     // ...
   9 |     std::cout << "1 + 2 = " << add(1, 2) << std::endl
  10 |     return 0;
```

这样用户、AI 诊断模块和报告都能看到具体上下文。

## 安全边界

`CodeContextReader` 读取的是用户上传项目里的源码，所以不能相信日志里的路径。

危险例子：

```text
../README_DEV.md
/etc/passwd
C:\Users\...\secret.txt
```

如果直接打开这些路径，诊断系统就可能读取 source 目录外部的文件。

所以本阶段规则是：

```text
1. 相对路径不能包含 ..
2. 绝对路径必须位于 source_dir 内部
3. 兜底按文件名查找时，结果也必须位于 source_dir 内部
4. 找不到或越界时返回空上下文
```

## 新增 CLI 命令

读取正常文件：

```bash
./build/codefix_mvp context sample_project src/main.cpp 9 2
```

参数含义：

```text
source_dir = sample_project
file       = src/main.cpp
line       = 9
radius     = 2
```

预期输出包含：

```text
has_content=true
start_line=7
end_line=11
content_begin
...
content_end
```

测试越界路径：

```bash
./build/codefix_mvp context sample_project ../README_DEV.md 1 2
```

预期：

```text
has_content=false
```

并返回非零退出码。

## 上下文窗口

`radius` 控制读取范围。

例如：

```text
line=9
radius=2
```

会读取：

```text
7 到 11 行
```

这样做的原因是：

```text
上下文太少，AI 和用户看不懂错误附近发生了什么
上下文太多，报告和 Prompt 会被无关代码撑大
```

当前默认 radius 是 8。

## 和前面阶段的关系

当前完整链路是：

```text
LogParser 解析出 file/line
CodeContextReader 安全读取源码上下文
AgentService 根据 error + context 生成诊断
ReportGenerator 把上下文写进 Markdown
```

第 7 阶段强化的是第二步。

## CTest 验证

新增测试：

```text
codecontext_read_sample
codecontext_reject_traversal
```

`codecontext_read_sample` 验证正常文件能读到上下文。

`codecontext_reject_traversal` 验证 `../README_DEV.md` 会被拒绝。这个测试使用 `WILL_FAIL TRUE`，因为拒绝越界路径本来就应该返回失败。

## 本阶段完成标准

```text
1. context 命令可以独立读取源码上下文。
2. 正常路径 src/main.cpp 能返回 has_content=true。
3. ../ 越界路径返回 has_content=false。
4. 完整诊断报告仍包含源码上下文。
5. CTest 全部通过。
```

## 下一阶段

下一阶段进入第 8 阶段：Diagnosis Service。

重点会从“拿到错误和上下文”转向“生成更稳定、更结构化的诊断建议”：

```text
不同错误类型的解释模板
置信度
修复建议
测试建议
未来接入 AI Adapter 的边界
```

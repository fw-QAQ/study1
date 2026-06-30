#pragma once

#include "codefix/Models.h"

namespace codefix {

// AgentService 是未来接入大模型的适配层。
// 当前先实现规则兜底，是为了即使没有外部 AI 服务，也能稳定演示完整闭环；
// 后续可在这个类后面替换为 RemoteModelAdapter、MockAdapter 或 Prompt 模板。
class AgentService {
public:
    // diagnose 把结构化错误和源码上下文转换成面向人的诊断建议。
    // 当前实现是规则兜底；未来接入大模型时仍保留这个入口，调用方不需要知道
    // 背后到底是本地规则、远程模型还是测试用 Mock。
    Diagnosis diagnose(const ProjectScan& scan,
                       const BuildError& error,
                       const CodeContext& context) const;
};

} // namespace codefix

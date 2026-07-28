#pragma once

namespace codefix {

// 项目版本集中在一个编译期常量中，避免 CLI、HTTP 服务和报告模板各自维护版本后发生漂移。
inline constexpr char kVersion[] = "0.18.0";

} // namespace codefix

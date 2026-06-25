#!/usr/bin/env bash
set -euo pipefail

# 这个脚本是给“远端机器还没装 CMake”时使用的兜底构建方式。
# 它不替代正式 CMake 工程；存在的原因是先保证开发和演示环境可以
# 立刻编译 MVP 命令行程序，再逐步补齐标准工具链。
mkdir -p build

g++ -std=c++17 \
  -I backend/include \
  backend/src/main.cpp \
  backend/src/AgentService.cpp \
  backend/src/BuildRunner.cpp \
  backend/src/CodeContextReader.cpp \
  backend/src/DiagnosisService.cpp \
  backend/src/LogParser.cpp \
  backend/src/ProjectScanner.cpp \
  backend/src/ReportGenerator.cpp \
  -o build/codefix_mvp

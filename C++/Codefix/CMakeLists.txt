cmake_minimum_required(VERSION 3.16)

project(CodeFixAgentMvp LANGUAGES CXX)

# 顶层 CMake 只构建当前的 MVP 后端命令行程序。
# 前端、数据库和 Web API 还没有放进来，是为了先把“构建诊断闭环”
# 做成一个可以独立验证的核心，再逐步外包成服务。
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# codefix_core 保存可被 CLI、Web API 和后台任务复用的业务模块。
add_library(codefix_core STATIC
    backend/src/AgentService.cpp
    backend/src/BuildRunner.cpp
    backend/src/CodeContextReader.cpp
    backend/src/DiagnosisService.cpp
    backend/src/LogParser.cpp
    backend/src/ProjectScanner.cpp
    backend/src/ReportGenerator.cpp
)

target_include_directories(codefix_core PUBLIC backend/include)

# codefix_mvp 只负责命令行协议，核心业务由 codefix_core 提供。
add_executable(codefix_mvp backend/src/main.cpp)
target_link_libraries(codefix_mvp PRIVATE codefix_core)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME codefix_health COMMAND codefix_mvp health)
endif()

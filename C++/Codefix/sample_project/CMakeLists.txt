cmake_minimum_required(VERSION 3.16)

project(SampleBrokenProject LANGUAGES CXX)

# sample_project 是诊断系统的固定验收样例。
# 它使用标准 CMake 结构，便于验证 BuildRunner 是否真的执行了
# cmake configure 和 cmake build，而不是只处理手写日志。
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(sample_app
    src/main.cpp
    src/calculator.cpp
)

target_include_directories(sample_app PRIVATE include)

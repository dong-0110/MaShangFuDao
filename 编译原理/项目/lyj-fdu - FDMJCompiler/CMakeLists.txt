# CMake最低版本号要求
cmake_minimum_required(VERSION 3.20)

# 项目信息
project(FDMJCompiler)

# 添加包含路径
include_directories(include/backend/arm)
include_directories(include/backend/llvm)
include_directories(include/backend/pass)
include_directories(include/frontend)
include_directories(include/util/dsa)
include_directories(include/util/print)
include_directories(${PROJECT_BINARY_DIR}/lib/frontend/)

# 递归构建
add_subdirectory(lib)
add_subdirectory(tools)
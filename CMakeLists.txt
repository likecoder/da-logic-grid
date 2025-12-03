cmake_minimum_required(VERSION 3.10)
project(LogicGrid)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加可执行文件
add_executable(LogicGrid src/main.cpp)

# 包含头文件目录
include_directories(src)

# 设置输出目录
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR}/bin)

# 安装目标
install(TARGETS LogicGrid DESTINATION bin)

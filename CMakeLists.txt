# CMake 最低版本要求
cmake_minimum_required(VERSION 3.10)

# 项目名称
project(TruthTableGenerator)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 可执行文件
add_executable(truth_table_generator truth_table_generator.cpp)

# 测试可执行文件
add_executable(test_truth_table test_truth_table.cpp)

# 编译选项
if(MSVC)
    # MSVC 编译器选项
    target_compile_options(truth_table_generator PRIVATE /W4)
    target_compile_options(test_truth_table PRIVATE /W4)
else()
    # GCC/Clang 编译器选项
    target_compile_options(truth_table_generator PRIVATE -Wall -Wextra -pedantic)
    target_compile_options(test_truth_table PRIVATE -Wall -Wextra -pedantic)
endif()

# 安装目标
install(TARGETS truth_table_generator DESTINATION bin)
install(TARGETS test_truth_table DESTINATION bin)
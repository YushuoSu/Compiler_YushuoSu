
cmake_minimum_required(VERSION 3.16)

project(CompilerSystemApt LANGUAGES CXX)

# 使用 C++17 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 指定需要编译的源文件
add_executable(compiler
    src/main.cpp
    src/lexer.cpp
)

# 指定头文件搜索目录
target_include_directories(compiler PRIVATE src)

# 将可执行文件生成到项目根目录
set_target_properties(compiler PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

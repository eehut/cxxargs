cmake_minimum_required(VERSION 3.10)
project(cxxargs VERSION 0.2.0 LANGUAGES CXX)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# 包含目录
include_directories(${CMAKE_SOURCE_DIR}/include)

# 启用测试（需要在 add_subdirectory 之前调用）
enable_testing()

# 包含子目录的 CMakeLists.txt
add_subdirectory(example)
add_subdirectory(test)

# 安装规则（可选）
install(FILES include/cxxargs.hpp
    DESTINATION include
)

# 打印配置信息
message(STATUS "cxxargs version: ${PROJECT_VERSION}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")


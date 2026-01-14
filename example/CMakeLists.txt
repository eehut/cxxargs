# Example CMakeLists.txt
# 构建示例程序

# 添加示例可执行文件
add_executable(simple
    simple.cpp
)

# 设置编译选项
if(MSVC)
    target_compile_options(simple PRIVATE /W4)
else()
    target_compile_options(simple PRIVATE -Wall -Wextra -pedantic)
endif()

# 设置输出目录
set_target_properties(simple PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

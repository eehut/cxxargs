# Test CMakeLists.txt
# 构建测试程序

# 添加测试可执行文件
add_executable(test_cxxargs
    test_cxxargs.cpp
)

# 设置编译选项
if(MSVC)
    target_compile_options(test_cxxargs PRIVATE /W4)
else()
    target_compile_options(test_cxxargs PRIVATE -Wall -Wextra -pedantic)
endif()

# 设置输出目录
set_target_properties(test_cxxargs PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# 添加测试（注意：enable_testing() 应在主 CMakeLists.txt 中调用）
add_test(NAME cxxargs_test COMMAND test_cxxargs)

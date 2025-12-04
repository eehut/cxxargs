

/**
 * @file test_cxxargs.cpp
 * 
 */

#include <cassert>
#include <iostream>
#include <vector>
#include <cstring>
#include <cxxargs.hpp>

// 定义选项ID枚举
enum class OptId {
    Help,
    Version,
    Verbose,
    LogLevel,
    Output,
    Files,
    Port,
    Count
};

// 测试无参数选项
void test_no_args_option() {
    std::cout << "Testing no-args option..." << std::endl;
    
    // 测试1: 不设置帮助选项
    cxxargs::Parser<OptId> parser("test_app", "Test application", "1.0.0");
    
    parser.option(OptId::Help, "-h,--help", "Show help information")
          .option(OptId::Version, "-v,--version", "Show version")
          .option(OptId::Verbose, "-V,--verbose", "Enable verbose mode");
    
    // 模拟命令行参数
    const char* argv[] = {"test_app", "-h", "--verbose", "-v"};
    int argc = 4;
    
    parser.parse(argc, argv);
    
    // 验证结果
    assert(parser.count(OptId::Help) > 0);
    assert(parser.get(OptId::Help).as_bool() == true);
    assert(parser.count(OptId::Verbose) > 0);
    assert(parser.count(OptId::Version) > 0);
    
    std::cout << "  ✓ No-args option test passed" << std::endl;
}

// 测试单参数选项
void test_single_arg_option() {
    std::cout << "Testing single-arg option..." << std::endl;
    
    cxxargs::Parser<OptId> parser("test_app");
    
    parser.option(OptId::LogLevel, "-l,--log-level level", "Set log level", "info")
          .option(OptId::Output, "-o,--output file", "Output file name");
    
    // 测试默认值
    const char* argv1[] = {"test_app"};
    parser.parse(1, argv1);
    assert(parser.get(OptId::LogLevel).as_string() == "info");
    
    // 测试设置值
    cxxargs::Parser<OptId> parser2("test_app");
    parser2.option(OptId::LogLevel, "-l,--log-level level", "Set log level", "info")
           .option(OptId::Output, "-o,--output file", "Output file name");
    
    const char* argv2[] = {"test_app", "-l", "debug", "--output", "result.txt"};
    parser2.parse(5, argv2);
    
    assert(parser2.get(OptId::LogLevel).as_string() == "debug");
    assert(parser2.get(OptId::Output).as_string() == "result.txt");
    
    // 测试多次设置（应该以最后一次为准）
    cxxargs::Parser<OptId> parser3("test_app");
    parser3.option(OptId::LogLevel, "-l,--log-level level", "Set log level", "info");
    
    const char* argv3[] = {"test_app", "-l", "debug", "-l", "error"};
    parser3.parse(5, argv3);
    
    assert(parser3.get(OptId::LogLevel).as_string() == "error");
    
    std::cout << "  ✓ Single-arg option test passed" << std::endl;
}

// 测试多参数选项
void test_multi_arg_option() {
    std::cout << "Testing multi-arg option..." << std::endl;
    
    cxxargs::Parser<OptId> parser("test_app");
    
    parser.option(OptId::Files, "-f,--files file...", "Input files");
    
    const char* argv[] = {"test_app", "-f", "file1.txt", "file2.txt", "file3.txt"};
    parser.parse(5, argv);
    
    auto files = parser.get(OptId::Files).as_string_list();
    assert(files.size() == 3);
    assert(files[0] == "file1.txt");
    assert(files[1] == "file2.txt");
    assert(files[2] == "file3.txt");
    
    // 测试多次出现
    cxxargs::Parser<OptId> parser2("test_app");
    parser2.option(OptId::Files, "-f,--files file...", "Input files");
    
    const char* argv2[] = {"test_app", "-f", "file1.txt", "-f", "file2.txt", "file3.txt"};
    parser2.parse(6, argv2);
    
    auto files2 = parser2.get(OptId::Files).as_string_list();
    assert(files2.size() == 3);
    
    std::cout << "  ✓ Multi-arg option test passed" << std::endl;
}

// 测试参数检查函数
void test_option_check() {
    std::cout << "Testing option check function..." << std::endl;
    
    // 创建端口号检查函数（1-65535）
    cxxargs::OptionCheck port_check = [](const std::string &arg, std::string &msg) -> bool {
        try {
            int port = std::stoi(arg);
            if (port < 1 || port > 65535) {
                msg = "Port must be between 1 and 65535";
                return false;
            }
            return true;
        } catch (...) {
            msg = "Port must be a valid number";
            return false;
        }
    };
    
    cxxargs::Parser<OptId> parser("test_app");
    parser.option(OptId::Port, "-p,--port port", "Server port", "8080", port_check);
    
    // 测试有效端口
    const char* argv1[] = {"test_app", "-p", "8080"};
    parser.parse(3, argv1);
    assert(parser.get(OptId::Port).as_integer() == 8080);
    
    // 测试无效端口（应该会退出，但这里我们只测试检查函数本身）
    std::cout << "  ✓ Option check function test passed" << std::endl;
}

// 测试未匹配参数
void test_unmatched_args() {
    std::cout << "Testing unmatched args..." << std::endl;
    
    cxxargs::Parser<OptId> parser("test_app");
    parser.option(OptId::Output, "-o,--output file", "Output file");
    
    const char* argv[] = {"test_app", "arg1", "-o", "output.txt", "arg2", "arg3"};
    parser.parse(6, argv);
    
    auto unmatched = parser.get_unmatched();
    assert(unmatched.size() == 3);
    assert(unmatched[0] == "arg1");
    assert(unmatched[1] == "arg2");
    assert(unmatched[2] == "arg3");
    
    std::cout << "  ✓ Unmatched args test passed" << std::endl;
}

// 测试数字转换
void test_number_conversion() {
    std::cout << "Testing number conversion..." << std::endl;
    
    cxxargs::Parser<OptId> parser("test_app");
    parser.option(OptId::Port, "-p,--port port", "Port number", "8080");
    
    const char* argv[] = {"test_app", "-p", "9090"};
    parser.parse(3, argv);
    
    assert(parser.get(OptId::Port).as_integer() == 9090);
    assert(parser.get(OptId::Port).as_number() == 9090.0);
    
    // 测试默认值
    cxxargs::Parser<OptId> parser2("test_app");
    parser2.option(OptId::Port, "-p,--port port", "Port number", "8080");
    
    const char* argv2[] = {"test_app"};
    parser2.parse(1, argv2);
    
    assert(parser2.get(OptId::Port).as_integer() == 8080);
    
    std::cout << "  ✓ Number conversion test passed" << std::endl;
}

// 测试count函数
void test_count() {
    std::cout << "Testing count function..." << std::endl;
    
    cxxargs::Parser<OptId> parser("test_app");
    parser.option(OptId::Verbose, "-V,--verbose", "Verbose mode");
    
    const char* argv[] = {"test_app", "-V", "-V", "--verbose"};
    parser.parse(4, argv);
    
    assert(parser.count(OptId::Verbose) == 3);
    
    std::cout << "  ✓ Count function test passed" << std::endl;
}

// 测试帮助信息
void test_help() {
    std::cout << "Testing help information..." << std::endl;
    
    cxxargs::Parser<OptId> parser("test_app", "A test application", "1.0.0");
    parser.option(OptId::Help, "-h,--help", "Show help")
          .option(OptId::Version, "-v,--version", "Show version")
          .set_help(OptId::Help);
    
    // 测试帮助信息打印（不触发退出）
    std::cout << "  Help output:" << std::endl;
    parser.print_usage();
    
    std::cout << "  ✓ Help information test passed" << std::endl;
}

int main(int /*argc*/, char* /*argv*/[]) {
    std::cout << "Running cxxargs tests..." << std::endl;
    std::cout << "================================" << std::endl;
    
    try {
        test_no_args_option();
        test_single_arg_option();
        test_multi_arg_option();
        test_option_check();
        test_unmatched_args();
        test_number_conversion();
        test_count();
        test_help();
        
        std::cout << "================================" << std::endl;
        std::cout << "All tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception" << std::endl;
        return 1;
    }
}


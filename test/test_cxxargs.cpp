

/**
 * @file test_cxxargs.cpp
 * 
 */

#include <cassert>
#include <iostream>
#include <vector>
#include <cstring>
#include <cmath>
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
    Count,
    Enable,
    Threshold,
    Address,
    MultiFiles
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

// 测试 as_bool 函数的各种情况
void test_as_bool_comprehensive() {
    std::cout << "Testing as_bool comprehensive..." << std::endl;
    
    // 测试各种 true 值
    struct BoolTest {
        const char* value;
        bool expected;
    };
    
    BoolTest true_tests[] = {
        {"true", true},
        {"TRUE", true},
        {"True", true},
        {"1", true},
        {"yes", true},
        {"YES", true},
        {"Yes", true},
        {"on", true},
        {"ON", true},
        {"enable", true},
        {"ENABLE", true},
        {"enabled", true},
        {"ENABLED", true}
    };
    
    BoolTest false_tests[] = {
        {"false", false},
        {"FALSE", false},
        {"False", false},
        {"0", false},
        {"no", false},
        {"NO", false},
        {"off", false},
        {"OFF", false},
        {"disable", false},
        {"DISABLE", false},
        {"disabled", false},
        {"DISABLED", false}
    };
    
    // 测试 true 值
    for (const auto& test : true_tests) {
        cxxargs::Parser<OptId> parser("test_app");
        parser.option(OptId::Enable, "-e,--enable flag", "Enable flag", test.value);
        
        const char* argv[] = {"test_app"};
        parser.parse(1, argv);
        assert(parser.get(OptId::Enable).as_bool() == test.expected);
        
        // 测试从命令行参数传入
        cxxargs::Parser<OptId> parser2("test_app");
        parser2.option(OptId::Enable, "-e,--enable flag", "Enable flag");
        
        const char* argv2[] = {"test_app", "-e", test.value};
        parser2.parse(3, argv2);
        assert(parser2.get(OptId::Enable).as_bool() == test.expected);
    }
    
    // 测试 false 值
    for (const auto& test : false_tests) {
        cxxargs::Parser<OptId> parser("test_app");
        parser.option(OptId::Enable, "-e,--enable flag", "Enable flag", test.value);
        
        const char* argv[] = {"test_app"};
        parser.parse(1, argv);
        assert(parser.get(OptId::Enable).as_bool() == test.expected);
        
        // 测试从命令行参数传入
        cxxargs::Parser<OptId> parser2("test_app");
        parser2.option(OptId::Enable, "-e,--enable flag", "Enable flag");
        
        const char* argv2[] = {"test_app", "-e", test.value};
        parser2.parse(3, argv2);
        assert(parser2.get(OptId::Enable).as_bool() == test.expected);
    }
    
    // 测试无参数选项的布尔值
    cxxargs::Parser<OptId> parser3("test_app");
    parser3.option(OptId::Verbose, "-V,--verbose", "Verbose mode");
    
    const char* argv3[] = {"test_app", "-V"};
    parser3.parse(2, argv3);
    assert(parser3.get(OptId::Verbose).as_bool() == true);
    
    // 测试无参数选项未出现时
    cxxargs::Parser<OptId> parser4("test_app");
    parser4.option(OptId::Verbose, "-V,--verbose", "Verbose mode");
    
    const char* argv4[] = {"test_app"};
    parser4.parse(1, argv4);
    assert(parser4.get(OptId::Verbose).as_bool() == false);
    
    std::cout << "  ✓ as_bool comprehensive test passed" << std::endl;
}

// 测试 as_number 函数的各种情况
void test_as_number_comprehensive() {
    std::cout << "Testing as_number comprehensive..." << std::endl;
    
    // 测试整数
    cxxargs::Parser<OptId> parser1("test_app");
    parser1.option(OptId::Port, "-p,--port port", "Port number", "8080");
    
    const char* argv1[] = {"test_app", "-p", "9090"};
    parser1.parse(3, argv1);
    assert(parser1.get(OptId::Port).as_number() == 9090.0);
    
    // 测试浮点数
    cxxargs::Parser<OptId> parser2("test_app");
    parser2.option(OptId::Threshold, "-t,--threshold value", "Threshold value", "3.14");
    
    const char* argv2[] = {"test_app", "-t", "2.718"};
    parser2.parse(3, argv2);
    assert(std::abs(parser2.get(OptId::Threshold).as_number() - 2.718) < 0.0001);
    
    // 测试负数
    cxxargs::Parser<OptId> parser3("test_app");
    parser3.option(OptId::Threshold, "-t,--threshold value", "Threshold value", "0");
    
    const char* argv3[] = {"test_app", "--threshold", "-42.5"};
    parser3.parse(3, argv3);
    assert(std::abs(parser3.get(OptId::Threshold).as_number() - (-42.5)) < 0.0001);
    
    // 测试默认值
    cxxargs::Parser<OptId> parser4("test_app");
    parser4.option(OptId::Threshold, "-t,--threshold value", "Threshold value", "3.14159");
    
    const char* argv4[] = {"test_app"};
    parser4.parse(1, argv4);
    assert(std::abs(parser4.get(OptId::Threshold).as_number() - 3.14159) < 0.0001);
    
    // 测试科学计数法（如果支持）
    cxxargs::Parser<OptId> parser5("test_app");
    parser5.option(OptId::Threshold, "-t,--threshold value", "Threshold value", "0");
    
    const char* argv5[] = {"test_app", "-t", "1e6"};
    parser5.parse(3, argv5);
    assert(std::abs(parser5.get(OptId::Threshold).as_number() - 1000000.0) < 0.1);
    
    // 测试带空格的数字
    cxxargs::Parser<OptId> parser6("test_app");
    parser6.option(OptId::Threshold, "-t,--threshold value", "Threshold value", "  42.5  ");
    
    const char* argv6[] = {"test_app"};
    parser6.parse(1, argv6);
    assert(std::abs(parser6.get(OptId::Threshold).as_number() - 42.5) < 0.0001);
    
    std::cout << "  ✓ as_number comprehensive test passed" << std::endl;
}

// 测试 as_integer 函数的各种情况（包括十六进制）
void test_as_integer_comprehensive() {
    std::cout << "Testing as_integer comprehensive..." << std::endl;
    
    // 测试十进制
    cxxargs::Parser<OptId> parser1("test_app");
    parser1.option(OptId::Port, "-p,--port port", "Port number", "8080");
    
    const char* argv1[] = {"test_app", "-p", "9090"};
    parser1.parse(3, argv1);
    assert(parser1.get(OptId::Port).as_integer() == 9090);
    
    // 测试十六进制（小写）
    cxxargs::Parser<OptId> parser2("test_app");
    parser2.option(OptId::Address, "-a,--address addr", "Address", "0");
    
    const char* argv2[] = {"test_app", "-a", "0x1234abcd"};
    parser2.parse(3, argv2);
    assert(parser2.get(OptId::Address).as_integer() == 0x1234abcd);
    
    // 测试十六进制（大写）
    cxxargs::Parser<OptId> parser3("test_app");
    parser3.option(OptId::Address, "-a,--address addr", "Address", "0");
    
    const char* argv3[] = {"test_app", "-a", "0XABCDEF"};
    parser3.parse(3, argv3);
    assert(parser3.get(OptId::Address).as_integer() == 0xABCDEF);
    
    // 测试八进制
    cxxargs::Parser<OptId> parser4("test_app");
    parser4.option(OptId::Port, "-p,--port port", "Port number", "0");
    
    const char* argv4[] = {"test_app", "-p", "0755"};
    parser4.parse(3, argv4);
    assert(parser4.get(OptId::Port).as_integer() == 0755);
    
    // 测试负数
    cxxargs::Parser<OptId> parser5("test_app");
    parser5.option(OptId::Port, "-p,--port port", "Port number", "0");
    
    const char* argv5[] = {"test_app", "-p", "-42"};
    parser5.parse(3, argv5);
    assert(parser5.get(OptId::Port).as_integer() == -42);
    
    // 测试默认值
    cxxargs::Parser<OptId> parser6("test_app");
    parser6.option(OptId::Port, "-p,--port port", "Port number", "8080");
    
    const char* argv6[] = {"test_app"};
    parser6.parse(1, argv6);
    assert(parser6.get(OptId::Port).as_integer() == 8080);
    
    // 测试十六进制默认值
    cxxargs::Parser<OptId> parser7("test_app");
    parser7.option(OptId::Address, "-a,--address addr", "Address", "0xdeadbeef");
    
    const char* argv7[] = {"test_app"};
    parser7.parse(1, argv7);
    assert(parser7.get(OptId::Address).as_integer() == static_cast<int>(0xdeadbeef));
    
    // 测试带空格的数字
    cxxargs::Parser<OptId> parser8("test_app");
    parser8.option(OptId::Port, "-p,--port port", "Port number", "  42  ");
    
    const char* argv8[] = {"test_app"};
    parser8.parse(1, argv8);
    assert(parser8.get(OptId::Port).as_integer() == 42);
    
    std::cout << "  ✓ as_integer comprehensive test passed" << std::endl;
}

// 测试多值参数的多个默认值
void test_multi_default_values() {
    std::cout << "Testing multi-arg default values..." << std::endl;
    
    // 测试多值参数设置多个默认值
    cxxargs::Parser<OptId> parser1("test_app");
    std::vector<std::string> default_files = {"file1.txt", "file2.txt", "file3.txt"};
    parser1.option(OptId::MultiFiles, "-f,--files file...", "Input files", default_files);
    
    // 不提供参数，应该使用默认值
    const char* argv1[] = {"test_app"};
    parser1.parse(1, argv1);
    
    auto files1 = parser1.get(OptId::MultiFiles).as_string_list();
    assert(files1.size() == 3);
    assert(files1[0] == "file1.txt");
    assert(files1[1] == "file2.txt");
    assert(files1[2] == "file3.txt");
    
    // 提供参数，应该覆盖默认值
    cxxargs::Parser<OptId> parser2("test_app");
    parser2.option(OptId::MultiFiles, "-f,--files file...", "Input files", default_files);
    
    const char* argv2[] = {"test_app", "-f", "user1.txt", "user2.txt"};
    parser2.parse(4, argv2);
    
    auto files2 = parser2.get(OptId::MultiFiles).as_string_list();
    assert(files2.size() == 2);
    assert(files2[0] == "user1.txt");
    assert(files2[1] == "user2.txt");
    
    // 测试单值参数的多个默认值（应该只使用第一个）
    cxxargs::Parser<OptId> parser3("test_app");
    std::vector<std::string> default_levels = {"info", "debug", "error"};
    parser3.option(OptId::LogLevel, "-l,--log-level level", "Log level", default_levels);
    
    const char* argv3[] = {"test_app"};
    parser3.parse(1, argv3);
    
    // 单值参数应该只使用第一个默认值
    assert(parser3.get(OptId::LogLevel).as_string() == "info");
    assert(parser3.get(OptId::LogLevel).as_string_list().size() == 3);
    
    // 测试多值参数的多个默认值，然后部分覆盖
    cxxargs::Parser<OptId> parser4("test_app");
    parser4.option(OptId::MultiFiles, "-f,--files file...", "Input files", default_files);
    
    const char* argv4[] = {"test_app", "-f", "new1.txt", "-f", "new2.txt"};
    parser4.parse(5, argv4);
    
    auto files4 = parser4.get(OptId::MultiFiles).as_string_list();
    assert(files4.size() == 2);
    assert(files4[0] == "new1.txt");
    assert(files4[1] == "new2.txt");
    
    // 测试数字类型的多值默认值
    cxxargs::Parser<OptId> parser5("test_app");
    std::vector<std::string> default_ports = {"8080", "9090", "3000"};
    parser5.option(OptId::MultiFiles, "-p,--ports port...", "Ports", default_ports);
    
    const char* argv5[] = {"test_app"};
    parser5.parse(1, argv5);
    
    auto ports = parser5.get(OptId::MultiFiles).as_string_list();
    assert(ports.size() == 3);
    assert(ports[0] == "8080");
    assert(ports[1] == "9090");
    assert(ports[2] == "3000");
    
    // 测试第一个值的数字转换（应该使用第一个默认值）
    // 注意：这里使用单值参数的选项来测试数字转换
    cxxargs::Parser<OptId> parser6("test_app");
    std::vector<std::string> default_thresholds = {"42", "100", "200"};
    parser6.option(OptId::Threshold, "-t,--threshold value", "Threshold", default_thresholds);
    
    const char* argv6[] = {"test_app"};
    parser6.parse(1, argv6);
    
    // 单值参数应该使用第一个默认值进行转换
    assert(parser6.get(OptId::Threshold).as_integer() == 42);
    assert(parser6.get(OptId::Threshold).as_number() == 42.0);
    
    std::cout << "  ✓ Multi-arg default values test passed" << std::endl;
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
        test_as_bool_comprehensive();
        test_as_number_comprehensive();
        test_as_integer_comprehensive();
        test_multi_default_values();
        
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




#include <cxxargs.hpp>
#include <iostream>

// 定义选项ID枚举
enum class OptId {
    Help,
    Verbose,
    Output,
    Files
};

int main(int argc, const char* argv[]) {
    // 创建解析器
    cxxargs::Parser<OptId> parser("myapp", "My Application", "1.0.0");
    
    // 添加选项
    parser.option(OptId::Help, "-h,--help", "Show help information")
          .option(OptId::Verbose, "-V,--verbose", "Enable verbose mode")
          .option(OptId::Output, "-o,--output file", "Output file name", "output.txt")
          .option(OptId::Files, "-f,--files file...", "Input files", {"file1.txt", "file2.txt"}) // 多默认值选项
          .set_help(OptId::Help);
    
    // 解析参数
    parser.parse(argc, argv);
    
    // 使用选项
    if (parser.get(OptId::Verbose).as_bool()) {
        std::cout << "Verbose mode enabled" << std::endl;
    }
    
    std::cout << "Output file: " << parser.get(OptId::Output).as_string() << std::endl;
    
    auto files = parser.get(OptId::Files).as_string_list();
    for (const auto& file : files) {
        std::cout << "File: " << file << std::endl;
    }
    
    return 0;
}

#ifndef _CXXARGS_H_
#define _CXXARGS_H_

/**
 * @file cxxargs.hpp
 * @author Liu Chuansen (179712066@qq.com)
 * @brief 一个简单的主程序参数解析类实现
 * @version 0.1
 * @date 2023-06-10
 * 
 * @copyright Copyright (c) 2023
 * 
 */

#include <iostream>
#include <iomanip>
#include <string>
#include <map>
#include <set>
#include <vector>
#include <functional>
#include <regex>
#include <cctype>
#include <cstdlib>
#include <type_traits>


namespace cxxargs {

namespace helper {
    /// @brief 去除前面的空字符
    /// @param str 
    /// @return 
    inline std::string trim(const std::string& str) 
    {
        // 查找第一个不是空格、TAB、换行符的位置
        size_t start = str.find_first_not_of(" \t\n\r");
        // 如果字符串中没有非空白字符，则返回空字符串
        if (start == std::string::npos) {
            return "";
        }
        // 查找最后一个不是空格、TAB、换行符的位置
        size_t end = str.find_last_not_of(" \t\n\r");
        // 返回去掉前后空格、TAB、换行符的子串
        return str.substr(start, end - start + 1);
    }

    
    /// @brief 字串分割
    /// @param str 
    /// @param delimiter 
    /// @return 
    inline std::vector<std::string> split(const std::string& str, char delimiter) 
    {
        std::vector<std::string> tokens;
        size_t start = 0, end = 0;
        while ((end = str.find(delimiter, start)) != std::string::npos) {
            tokens.push_back(str.substr(start, end - start));
            start = end + 1;
        }
        tokens.push_back(str.substr(start));
        return tokens;
    }

    /// @brief 是否以指定字串结尾
    /// @param input 
    /// @param mark 
    /// @return 
    inline bool endswith(std::string const & input, std::string const &mark) 
    {
        if (input.length() < mark.length()) {
            return false;
        }
        return input.substr(input.length() - mark.length()) == mark;
    }

    /// @brief 输入的字串是事为数字
    /// @param str 
    /// @return 
    inline bool is_number(std::string const & str)
    {
        std::regex pattern("^[-+]?[0-9]*\\.?[0-9]+$"); // 匹配数字的正则表达式
        return std::regex_match(str, pattern);
    }

    /// @brief 检测字符串是否为负数字格式（用于区分负数值和选项）
    /// @param str 待检测的字符串
    /// @return 如果是负数字格式返回true，否则返回false
    /// @note 负数字格式：以 '-' 开头，后面跟着数字（如 -42, -3.14）
    ///       排除：单独的 '-'，'--'（长选项），以及非数字格式
    inline bool is_negative_number(std::string const & str)
    {
        // 必须至少2个字符（- 加上至少一个数字）
        if (str.length() < 2 || str[0] != '-') {
            return false;
        }
        
        // 排除 '--' 这种情况（长选项）
        if (str.length() == 2 && str[1] == '-') {
            return false;
        }
        
        // 检查第二个字符是否为数字或小数点（支持 -0.5 这种情况）
        unsigned char second_char = static_cast<unsigned char>(str[1]);
        if (!std::isdigit(second_char) && second_char != '.') {
            return false;
        }
        
        // 使用正则表达式检查整个字符串是否为负数字
        // 匹配：-42, -3.14, -0.5, -.5 等格式
        std::regex pattern("^-([0-9]+(\\.[0-9]+)?|\\.[0-9]+)$");
        return std::regex_match(str, pattern);
    }
}


// 定义一个参数检查函数
typedef std::function<bool(const std::string &, std::string &msg)> OptionCheck;


class Option
{
public:
    enum class Mode : int 
    {
        Invalid, // 无效的
        NotAny,    // no args
        Single,  // one args
        Multi    // multi args
    };

    //Option() { }

    // 构造函数：接受单个字符串作为默认值（转换为 vector）
    Option(std::string const & mark, std::string const &desc, std::string const & def_value, OptionCheck check)
        : Option(mark, desc, def_value.empty() ? std::vector<std::string>() : std::vector<std::string>{def_value}, check)
    {
    }

    // 构造函数：接受多个字符串作为默认值（统一实现）
    Option(std::string const & mark, std::string const &desc, std::vector<std::string> const & def_values, OptionCheck check)
    {
        // no arg: -h,--help 
        // one args: -l,--log-level level
        // multi args: -f,--files file...
        origin = helper::trim(mark);
        tip = helper::trim(desc);
        default_values = def_values;
        check_function = check;

        // 构建默认值显示字符串
        if (!default_values.empty()) {
            std::string default_str;
            for (std::size_t i = 0; i < default_values.size(); ++i) {
                if (i > 0) default_str += ", ";
                default_str += "'" + default_values[i] + "'";
            }
            tip += " (default: " + default_str + ")";
        }

        auto check_key = [](const std::string & key) -> bool {
            return ((key.size() > 0) && (key[0] == '-'));
        };

        mode = Mode::Invalid;
        
        size_t pos = origin.find(' ');
        if (pos != origin.npos){
            // 有参数版本
            std::string s1 = origin.substr(0, pos);
            std::string s2 = origin.substr(pos + 1);

            if (check_key(s1)){
                // 将s1分解为keys,
                keys = helper::split(s1, ',');

                std::string args = helper::trim(s2);
                if (args.size() > 0){
                    mode = Mode::Single;
                    // 如果以...结尾，表示多个参数模式
                    if (helper::endswith(args, "...")){
                        mode = Mode::Multi;
                    }
                }
            }
        } else if (check_key(origin)){
            mode = Mode::NotAny;
            keys = helper::split(origin, ',');
        }              

        if (mode == Mode::Invalid){
            std::cout << "***Invalid option:" << origin << std::endl;
        }
    }

    bool valid() const 
    {
        return !values.empty();
    }


    /// @brief 转换为布尔值
    /// 不能只判断values.empty()，因为默认值也可能为true
    /// 而且可能是带参数的选项，需要处理值：0,1, true, false, yes, no, on, off, 1, 0, 等, 不关心大小写
    bool as_bool() const 
    {
        std::string value_str;
        if (!values.empty()) {
            value_str = values[0];
        } else if (!default_values.empty()) {
            value_str = default_values[0];  // 非多值参数，只使用第一个成员
        } else {
            // 如果没有值和默认值，对于无参数选项，返回 true（选项存在）
            return !values.empty();
        }
        
        // 去除前后空白字符
        value_str = helper::trim(value_str);
        
        // 转换为小写以便比较（不区分大小写）
        std::string lower_str;
        lower_str.reserve(value_str.length());
        for (char c : value_str) {
            lower_str += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        
        // 检查各种 true 值
        if (lower_str == "true" || lower_str == "1" || lower_str == "yes" || 
            lower_str == "on" || lower_str == "enable" || lower_str == "enabled") {
            return true;
        }
        
        // 检查各种 false 值
        if (lower_str == "false" || lower_str == "0" || lower_str == "no" || 
            lower_str == "off" || lower_str == "disable" || lower_str == "disabled") {
            return false;
        }
        
        // 如果无法解析，对于无参数选项，有值就返回 true
        // 对于带参数的选项，返回 false（无效值视为 false）
        return !values.empty();
    }

    // 转换为浮点数（安全版本，包含异常处理和错误检查）
    double as_number() const 
    {
        std::string value_str;
        if (!values.empty()) {
            value_str = values[0];
        } else if (!default_values.empty()) {
            value_str = default_values[0];  // 非多值参数，只使用第一个成员
        } else {
            return 0.0;
        }
        
        // 使用 std::strtod 进行更安全的转换（不抛出异常）
        char* end_ptr = nullptr;
        double result = std::strtod(value_str.c_str(), &end_ptr);
        
        // 检查转换是否成功
        // end_ptr != value_str.c_str() 确保至少转换了一个字符
        // *end_ptr == '\0' 确保转换到了字符串末尾
        if (end_ptr != nullptr && end_ptr != value_str.c_str()) {
            // 跳过尾随的空白字符
            while (*end_ptr != '\0' && std::isspace(static_cast<unsigned char>(*end_ptr))) {
                ++end_ptr;
            }
            // 如果到达字符串末尾，说明转换成功
            if (*end_ptr == '\0') {
                return result;
            }
        }
        
        // 如果 strtod 失败（end_ptr == value_str.c_str() 或还有未转换字符），
        // 尝试使用 std::stod 作为回退（会抛出异常，但我们已经准备好捕获）
        try {
            return std::stod(value_str);
        } catch (const std::exception&) {
            // 如果都失败了，返回默认值 0.0
            return 0.0;
        }
    }

    std::string as_string() const 
    {
        if (!values.empty()) {
            return values[0];
        }
        if (!default_values.empty()) {
            return default_values[0];  // 非多值参数，只使用第一个成员
        }
        return "";
    }

    // 转换为整数（支持十六进制格式，如 0x12345678）
    int as_integer() const 
    {
        std::string value_str;
        if (!values.empty()) {
            value_str = values[0];
        } else if (!default_values.empty()) {
            value_str = default_values[0];  // 非多值参数，只使用第一个成员
        } else {
            return 0;
        }
        
        try {
            // 使用 std::stoul 自动识别十六进制（0x前缀）和十进制
            // base=0 表示自动识别：0x/0X 前缀为十六进制，0 前缀为八进制，其他为十进制
            size_t pos = 0;
            unsigned long result = std::stoul(value_str, &pos, 0);
            if (pos != value_str.length()) {
                // 如果有尾随字符，尝试使用 std::stod 作为回退
                return static_cast<int>(std::stod(value_str));
            }
            return static_cast<int>(result);
        } catch (const std::exception&) {
            // 如果解析失败，尝试使用 std::stod 作为回退
            try {
                return static_cast<int>(std::stod(value_str));
            } catch (const std::exception&) {
                return 0;
            }
        }
    }

    /// @brief 转换为字串列表
    /// @return 
    /// @note 支持默认值, 而且支持多个默认值"'aaa bbb' 'ddd ddd'"
    std::vector<std::string> const & as_string_list() const
    {
        // 如果用户提供了值，优先返回用户值
        if (!values.empty()) {
            return values;
        }
        // 如果没有用户值，返回默认值列表
        if (!default_values.empty()) {
            return default_values;
        }
        // 都为空时返回 values（空列表）
        return values;
    }

private:
    Mode mode;
    std::string origin;
    std::string tip;
    std::vector<std::string> keys;
    std::vector<std::string> values; 
    std::vector<std::string> default_values;// 默认值（统一使用 vector）
    OptionCheck check_function = nullptr; 

    void dump() const 
    {
        // [-k,--key](%s)     :{'','','',''} 
        std::cout << "[";
        for (std::size_t i = 0; i < keys.size(); i ++){
            if (i > 0) std::cout << ",";
            std::cout << keys[i];
        }
        std::cout << "](";
        
        // 显示默认值
        if (!default_values.empty()) {
            for (std::size_t i = 0; i < default_values.size(); i ++){
                if (i > 0) std::cout << ", ";
                std::cout << "'" << default_values[i] << "'";
            }
        }
        
        std::cout << "): {";
        for (std::size_t i = 0; i < values.size(); i ++){
            if (i > 0) std::cout << ",";
            std::cout << "'" << values[i] << "'";
        }
        std::cout << "}" << std::endl;
    }


    /**
     * @brief 是否匹配这个KEY
     * 
     * @param key 
     * @return bool  
     */
    bool is_matched(std::string const &key) const 
    {
        for (auto &k : keys){
            if (k == key){
                return true;
            }
        }
        return false;
    }

    // 校验参数
    bool check(const std::string &arg, std::string & msg)
    {
        if (check_function){
            return check_function(arg, msg);
        }
        // 默认为真
        return true;
    }

    // 让Parser直接可以访问它的所有成员
    template <typename T> friend class Parser;
};



template <typename OptionIdType>
class Parser
{
public:

    /// @brief 参数解析器
    /// @param app_name 指定程序名称
    explicit Parser(const char *app_name, const char *app_description = "", const char *app_version = "") : 
        app_name_(app_name), app_description_(app_description), app_version_(app_version)
    {

    }    


    /// @brief 添加一个选项（只有描述，无默认值）
    /// @param opt_id 选项ID
    /// @param mark 选项标记，如-h
    /// @param desc 选项描述
    /// @return 
    Parser & option(OptionIdType opt_id, 
        std::string const & mark, std::string const &desc)
    {
        std::string empty_str;
        Option opt(mark, desc, empty_str, nullptr);
        if (opt.mode == Option::Mode::Invalid)
        {
            exit(1);
        }
        options_.insert(std::make_pair(opt_id, opt));
        return *this;
    }

    /// @brief 添加一个选项（带默认值）
    /// @param opt_id 选项ID
    /// @param mark 选项标记，如-h
    /// @param desc 选项描述
    /// @param default_value 默认值 
    /// @return 
    template<typename T>
    typename std::enable_if<!std::is_same<T, std::vector<std::string>>::value, Parser&>::type
    option(OptionIdType opt_id, 
        std::string const & mark, std::string const &desc, 
        T const & default_value)
    {
        std::string default_str(default_value);
        return option(opt_id, mark, desc, default_str, nullptr);
    }

    /// @brief 添加一个选项（带默认值和检查函数）
    /// @param opt_id 选项ID
    /// @param mark 选项标记，如-h
    /// @param desc 选项描述
    /// @param default_value 默认值 
    /// @param check_function 选项值检查函数
    /// @return 
    Parser & option(OptionIdType opt_id, 
        std::string const & mark, std::string const &desc, 
        std::string const & default_value, OptionCheck check_function)
    {
        Option opt(mark, desc, default_value, check_function);
        if (opt.mode == Option::Mode::Invalid)
        {
            exit(1);
        }

        // 插入到数据中
        options_.insert(std::make_pair(opt_id, opt));
        return *this;
    }


    /// @brief 添加一个选项（支持多个字符串默认值）
    /// @param opt_id 选项ID
    /// @param mark 选项标记，如-h
    /// @param desc 选项描述
    /// @param default_values 多个默认值
    /// @param check_function 选项值检查函数
    /// @return 
    Parser & option(OptionIdType opt_id, 
        std::string const & mark, std::string const &desc, 
        std::vector<std::string> const & default_values, OptionCheck check_function = nullptr)
    {
        Option opt(mark, desc, default_values, check_function);
        if (opt.mode == Option::Mode::Invalid)
        {
            exit(1);
        }

        // 插入到数据中
        options_.insert(std::make_pair(opt_id, opt));
        return *this;
    }

    /// @brief 设置某个选项ID为帮助，它将在检测到这个选项时，打印帮助后退出
    /// @param opt_id 
    /// @return 
    Parser & set_help(OptionIdType opt_id)
    {
        help_id_ = opt_id;
        has_help_id_ = true;
        return *this;
    }

    /// @brief 解析主函数的参数
    /// @param argc 
    /// @param argv 
    void parse(int argc, const char *argv[])
    {
        // 从第2个参数开始
        // 如果参数不在存在 -- 程序退出，显示不支持的选项
        // 参数存在 
        //   无值参数  true -> values, 如果无值参数后面有值 -> unmatched_args
        //   单值参数  如果无值 -> exit, 有单值  -> values, 有多值 -> unmatched_args 
        //   多值参数  如果无值 -> exit, 有值 -> values 
        //   
        // 其他约束：
        // 无值参数  允许出现多次，可以使用count()返回出现的次数
        // 单值参数 允许出现多次. 以最后一次为准
        // 多值参数，允许多次出现，返回列表
        Option * opt_ptr = nullptr;
        // 在opt_ptr 设值时清0，每次添加一个参数时，它加1
        std::size_t opt_args_num = 0;

        for (int i = 1; i < argc; i ++){
            std::string arg = argv[i];
            if (arg[0] == '-'){
                // 如果当前有选项等待参数，且当前参数是负数字，将其视为参数值
                if (opt_ptr && helper::is_negative_number(arg)){
                    // 将负数字视为参数值，跳转到 else 分支处理
                    // 这里我们手动处理参数值，然后继续循环
                    std::string msg;
                    if (!opt_ptr->check(arg, msg)){
                        // 检查失败
                        if (msg.empty())
                        {
                            msg = "Invalid argument(" + arg + ")";
                        }
                        std::cout << "***Option('" << opt_ptr->keys[0] << "'): " << msg << std::endl;
                        std::exit(1); 
                    }

                    if (opt_ptr->mode == Option::Mode::Single){
                        // 单值参数，每次将值放到前面
                        opt_ptr->values.insert(opt_ptr->values.begin(), arg);
                        // 单值参数仅接收一个值
                        opt_ptr = nullptr;
                        opt_args_num = 0;
                    } else if (opt_ptr->mode == Option::Mode::Multi){
                        opt_ptr->values.push_back(arg);
                        opt_args_num ++;
                    }
                    continue; // 继续处理下一个参数
                }

                // 保存值
                // 出现参数时：
                // 1.首先要判断上一个参数是否已正常结束：
                //    条件是，单值参数或多值参数，如果未设定过参数，提示错误并退出
                if (opt_ptr){
                    if (opt_args_num == 0){
                        std::cout << "***Option('" << argv[i - 1] << "'): No argument" << std::endl;
                        std::exit(1);
                    }
                }

                // 2.查找是否已定义的参数，如果没有，退出 
                //     找到 设定opt_ptr
                //       如果是无值参数，入值true， 并清空
                //       如果是单值或多值参数，不做什么事情 
                opt_ptr = nullptr;
                for (auto & kv : options_){
                    auto & opt = kv.second;
                    if (opt.is_matched(arg)){
                        opt_ptr = &opt;
                        opt_args_num = 0;
                    }
                }    
                // 如果没有找到程序退出 
                if (opt_ptr == nullptr){
                    std::cout << "***Unknown option '" << arg << "'" << std::endl;
                    std::exit(1);
                } 

                // 如果是无值参数，入一个值true, 然后清空
                if (opt_ptr) {
                    if (opt_ptr->mode == Option::Mode::NotAny){
                        opt_ptr->values.push_back("1");// 方便as_integer
                        opt_ptr = nullptr;
                        opt_args_num = 0;
                    }else {
                        // 如果是有值参数，但是最后一参数了，提示错误
                        if (i == argc - 1){
                            std::cout << "***Option('" << arg << "'): No argument" << std::endl;
                            std::exit(1);
                        }
                    }
                }

            } else  {
                // 这里有两种情况
                // 不在key-range 时，保存到unmatched_args
                // 在key-range时： 
                //                 如果是单值参数，保存值，重置指针
                //                 如果是多值参数，保存值
                // 在key-range的条件：
                //  单值参数 或多值参数
                if (opt_ptr){

                    // 有值参数，使用用户定义的方法检查是否合规
                    std::string msg;
                    if (!opt_ptr->check(arg, msg)){
                        // 检查失败
                        if (msg.empty())
                        {
                            msg = "Invalid argument(" + arg + ")";
                        }
                        std::cout << "***Option('" << opt_ptr->keys[0] << "'): " << msg << std::endl;
                        std::exit(1); 
                    }

                    if (opt_ptr->mode == Option::Mode::Single){
                        // 单值参数，每次将值放到前面
                        opt_ptr->values.insert(opt_ptr->values.begin(), arg);
                        // 单值参数仅接收一个值
                        opt_ptr = nullptr;
                        opt_args_num = 0;
                    } else if (opt_ptr->mode == Option::Mode::Multi){
                        opt_ptr->values.push_back(arg);
                        opt_args_num ++;
                    }
                } else {
                    unmatched_args_.push_back(arg);
                }
            }
        }

        // 是否需要打印帮助
        if (has_help_id_ && count(help_id_) > 0){
            print_usage();
            std::exit(0);
        } 
    }

    /// @brief 返回一个选项
    /// @param opt_id 
    /// @return Option
    Option const & get(OptionIdType opt_id) const 
    {
        //return options_[opt_id];
        // 这个才会抛出异常
        return options_.at(opt_id);
    }

    /// @brief 返回指定参数的值出现的数量
    /// @param opt_id 
    /// @return 
    std::size_t count(OptionIdType opt_id) const
    {
        for (auto & kv : options_){
            if (opt_id == kv.first){
                return kv.second.values.size();
            }
        }

        return 0;
    }

    /// @brief 获取未匹配参数
    /// @return 
    std::vector<std::string> const & get_unmatched() const
    {
        return unmatched_args_;
    }

    /// @brief 打印帮助
    void print_usage() const 
    {
        /*
        Usage:
        app_name [options] 
        Options:
        -v,--key        tips  
        */
        size_t mark_size = 0;
        for (auto & kv : options_){
            auto opt = kv.second;
            if (mark_size < opt.origin.size()){
                mark_size = opt.origin.size();
            }
        }
        // 如果mark比较短，就使用8个空格，如果比较长就使用4个
        mark_size += ((mark_size < 16) ? 6 : 4);

        if (!app_description_.empty()){
            std::string prefix = app_name_;
            if (!app_version_.empty()){
                prefix += "(version:" + app_version_ + ")";
            }
            std::cout << prefix << " - " << app_description_ << std::endl;
        }

        std::cout << "Usage:" << std::endl;
        std::cout << "  " << app_name_ << " [Options]" << std::endl;
        std::cout << "Options:" << std::endl;

        for (auto & kv : options_){
            auto opt = kv.second;
            std::cout << "  " << opt.origin << std::setfill(' ') << std::setw(mark_size - opt.origin.size()) << "" << opt.tip << std::endl; 
        }        
    }

    /// @brief 显示解析到的信息，调试使用
    void dump() const 
    {
        std::cout << " ---" << std::endl;
        for (auto &kv : options_){
            kv.second.dump();
        }
        std::cout << " ---" << std::endl;
        std::cout << "unmatched args:";
        for (auto &arg : unmatched_args_){
            std::cout << arg << " ";
        }
        std::cout << std::endl;
    }

private:
    std::string app_name_;
    std::string app_description_;
    std::string app_version_;
    std::map<OptionIdType, Option> options_;
    std::vector<std::string> unmatched_args_;
    OptionIdType help_id_;
    bool has_help_id_ = false;

    // 打印选项
};


} // end cxxargs

#endif // _CXXARGS_H_

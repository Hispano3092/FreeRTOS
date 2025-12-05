#ifndef CONFIG_PARSER_H
#define CONFIG_PARSER_H

#include <string>

std::string find_define_value(const std::string& file_content, const std::string& define_name);
std::string find_define_value_from_file(const std::string& config_path, const std::string& define_name);
bool smart_modify_config(const std::string& config_path,
    const std::string& define_name,
    const std::string& desired_value,
    bool add_if_missing = true);

// Вспомогательные функции для нормализации
std::string normalize_define_value(const std::string& value);
bool values_match(const std::string& val1, const std::string& val2);

#endif // CONFIG_PARSER_H
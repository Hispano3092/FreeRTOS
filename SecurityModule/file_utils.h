#ifndef FILE_UTILS_H
#define FILE_UTILS_H

#include <string>

bool path_exists(const std::string& path);
bool find_freertos_config(const std::string& base_path, std::string& config_path);

#endif // FILE_UTILS_H
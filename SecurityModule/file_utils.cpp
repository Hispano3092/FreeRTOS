#include "file_utils.h"
#include <filesystem>
#include <iostream>
#include <vector>
#include <fstream>

using namespace std;
namespace fs = std::filesystem;

bool path_exists(const string& path) {
    return fs::exists(path);
}

bool find_freertos_config(const string& base_path, string& config_path) {
    cout << "Поиск FreeRTOSConfig.h в: " << base_path << endl;

    if (!path_exists(base_path)) {
        cout << "ОШИБКА: Указанный путь не существует: " << base_path << endl;
        return false;
    }

    vector<string> possible_paths = {
        base_path + "/FreeRTOSConfig.h",
        base_path + "/include/FreeRTOSConfig.h",
        base_path + "/Source/include/FreeRTOSConfig.h",
        base_path + "/Config/FreeRTOSConfig.h",
        base_path + "/FreeRTOS/Source/include/FreeRTOSConfig.h",
        base_path + "/FreeRTOS/Config/FreeRTOSConfig.h"
    };

    for (const string& path : possible_paths) {
        if (path_exists(path)) {
            config_path = path;
            cout << "Найден: " << path << endl;
            return true;
        }
    }

    cout << "ОШИБКА: FreeRTOSConfig.h не найден в указанной директории" << endl;
    cout << "Искали в следующих местах:" << endl;
    for (const string& path : possible_paths) {
        cout << "  - " << path << endl;
    }

    return false;
}
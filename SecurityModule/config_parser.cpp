#include "config_parser.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

using namespace std;

// Вспомогательная функция для нормализации значения
string normalize_define_value(const string& value) {
    string normalized = value;

    // Удаляем комментарии
    size_t comment_pos = normalized.find("//");
    if (comment_pos != string::npos) {
        normalized = normalized.substr(0, comment_pos);
    }

    comment_pos = normalized.find("/*");
    if (comment_pos != string::npos) {
        normalized = normalized.substr(0, comment_pos);
    }

    // Удаляем пробелы, табы, переносы строк
    normalized.erase(remove_if(normalized.begin(), normalized.end(),
        [](unsigned char c) {
            return isspace(c) && c != '\n' && c != '\r';
        }),
        normalized.end());

    // Удаляем внешние скобки если есть
    if (normalized.length() >= 2 &&
        normalized[0] == '(' && normalized[normalized.length() - 1] == ')') {
        // Проверяем что это не выражение типа ( ( size_t ) ( 1024 ) )
        size_t open_count = count(normalized.begin(), normalized.end(), '(');
        size_t close_count = count(normalized.begin(), normalized.end(), ')');
        if (open_count == 1 && close_count == 1) {
            normalized = normalized.substr(1, normalized.length() - 2);
        }
    }

    return normalized;
}

// Функция для сравнения значений
bool values_match(const string& val1, const string& val2) {
    string norm1 = normalize_define_value(val1);
    string norm2 = normalize_define_value(val2);

    // Прямое сравнение
    if (norm1 == norm2) {
        return true;
    }

    // Попробуем числовое сравнение
    try {
        // Удаляем нецифровые символы для числового сравнения
        string num1_str, num2_str;
        copy_if(norm1.begin(), norm1.end(), back_inserter(num1_str), ::isdigit);
        copy_if(norm2.begin(), norm2.end(), back_inserter(num2_str), ::isdigit);

        if (!num1_str.empty() && !num2_str.empty()) {
            long num1 = stol(num1_str);
            long num2 = stol(num2_str);
            return num1 == num2;
        }
    }
    catch (...) {
        // Не числа, оставляем как есть
    }

    return false;
}

string find_define_value(const string& file_content, const string& define_name) {
    string search_pattern = "#define " + define_name;
    size_t pos = file_content.find(search_pattern);

    if (pos == string::npos) {
        return "";
    }

    size_t value_start = file_content.find_first_not_of(" \t", pos + search_pattern.length());
    if (value_start == string::npos) {
        return "";
    }

    size_t value_end = file_content.find_first_of("\r\n", value_start);
    if (value_end == string::npos) {
        value_end = file_content.length();
    }

    return file_content.substr(value_start, value_end - value_start);
}

string find_define_value_from_file(const string& config_path, const string& define_name) {
    ifstream file(config_path);
    if (!file.is_open()) return "";

    stringstream buffer;
    buffer << file.rdbuf();
    string content = buffer.str();
    file.close();

    return find_define_value(content, define_name);
}

bool smart_modify_config(const string& config_path,
    const string& define_name,
    const string& desired_value,
    bool add_if_missing) {

    cout << "  Анализ: " << define_name << endl;

    ifstream input_file(config_path);
    if (!input_file.is_open()) {
        cout << "  ОШИБКА: Не удалось открыть файл" << endl;
        return false;
    }

    stringstream buffer;
    buffer << input_file.rdbuf();
    string file_content = buffer.str();
    input_file.close();

    string current_value = find_define_value(file_content, define_name);

    if (current_value.empty()) {
        cout << "  " << define_name << " не найден в конфиге" << endl;

        if (!add_if_missing) {
            cout << "  Пропускаем (добавление запрещено)" << endl;
            return true;
        }

        cout << "  Добавляем: #define " << define_name << " " << desired_value << endl;

        size_t insert_pos = file_content.find("#endif");
        if (insert_pos != string::npos) {
            string new_define = "#define " + define_name + " " + desired_value + "\n";
            file_content.insert(insert_pos, new_define);
        }
        else {
            file_content += "\n#define " + define_name + " " + desired_value + "\n";
        }
    }
    else {
        cout << "  Текущее значение: " << define_name << " = " << current_value << endl;

        // Проверяем совпадение значений
        if (values_match(current_value, desired_value)) {
            cout << "  ✓ Значение уже установлено правильно" << endl;
            return true;
        }

        // Значение отличается - спрашиваем пользователя
        cout << "  Текущее значение отличается от желаемого (" << desired_value << ")" << endl;
        cout << "  Изменить? (y/n): ";
        char choice;
        cin >> choice;

        if (choice != 'y' && choice != 'Y') {
            cout << "  Изменение отменено пользователем" << endl;
            return true;
        }

        // Заменяем значение
        string search_pattern = "#define " + define_name + " " + current_value;
        size_t pos = file_content.find(search_pattern);

        if (pos != string::npos) {
            file_content.replace(pos, search_pattern.length(),
                "#define " + define_name + " " + desired_value);
        }
        else {
            search_pattern = "#define " + define_name;
            pos = file_content.find(search_pattern);
            if (pos != string::npos) {
                size_t value_start = file_content.find_first_not_of(" \t", pos + search_pattern.length());
                size_t value_end = file_content.find_first_of("\r\n", value_start);

                if (value_start != string::npos && value_end != string::npos) {
                    file_content.replace(value_start, value_end - value_start, desired_value);
                }
            }
        }

        cout << "  Значение изменено на: " << desired_value << endl;
    }

    ofstream output_file(config_path);
    if (!output_file.is_open()) {
        cout << "  ОШИБКА: Не удалось сохранить изменения" << endl;
        return false;
    }

    output_file << file_content;
    output_file.close();

    cout << "  Изменения сохранены" << endl;
    return true;
}
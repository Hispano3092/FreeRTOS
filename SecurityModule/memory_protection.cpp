#include "memory_protection.h"
#include "file_utils.h"
#include "config_parser.h"
#include <iostream>
#include <fstream>
#include <string>

using namespace std;

void install_memory_protection() {
    cout << "=== УСТАНОВКА ЗАЩИТЫ ДИНАМИЧЕСКОЙ ПАМЯТИ ===" << endl;

    cout << "Укажите путь к папке с FreeRTOS: ";
    string freertos_path;
    cin >> freertos_path;

    string config_path;
    if (!find_freertos_config(freertos_path, config_path)) {
        cout << "ОШИБКА: Не удалось найти FreeRTOSConfig.h" << endl;
        return;
    }

    cout << "Конфигурационный файл найден: " << config_path << endl;

    cout << "\nСоздаем backup конфигурации..." << endl;
    ifstream src(config_path, ios::binary);
    ofstream dst(config_path + ".backup", ios::binary);
    dst << src.rdbuf();
    src.close();
    dst.close();
    cout << "Backup создан: " << config_path << ".backup" << endl;

    cout << "\n=== НАСТРОЙКА ПАРАМЕТРОВ КУЧИ ===" << endl;

    cout << "\n1. Включение динамического выделения памяти:" << endl;
    smart_modify_config(config_path, "configSUPPORT_DYNAMIC_ALLOCATION", "1");

    cout << "\n2. Настройка размера кучи:" << endl;
    string current_heap = find_define_value_from_file(config_path, "configTOTAL_HEAP_SIZE");

    if (!current_heap.empty()) {
        cout << "  Текущий размер кучи: " << current_heap << " байт" << endl;
        cout << "  Изменить размер? (y/n): ";
        char change_heap;
        cin >> change_heap;

        if (change_heap == 'y' || change_heap == 'Y') {
            cout << "  Введите новый размер в байтах: ";
            string new_heap_size;
            cin >> new_heap_size;
            try {
                size_t size = stoul(new_heap_size);
                if (size < 1024) {
                    cout << "  Предупреждение: размер меньше 1KB может быть недостаточным" << endl;
                }
                string new_value = "( ( size_t ) ( " + new_heap_size + " ) )";
                smart_modify_config(config_path, "configTOTAL_HEAP_SIZE", new_value, false);
            }
            catch (...) {
                cout << "  Ошибка: неверный формат числа. Размер не изменен." << endl;
            }
        }
    }
    else {
        cout << "  Размер кучи не задан" << endl;
        cout << "  Установить размер по умолчанию (17408 байт)? (y/n): ";
        char set_default;
        cin >> set_default;

        if (set_default == 'y' || set_default == 'Y') {
            string default_value = "( ( size_t ) ( 17408 ) )";
            smart_modify_config(config_path, "configTOTAL_HEAP_SIZE", default_value);
            cout << "  Установлен размер кучи по умолчанию: 17408 байт" << endl;
        }
    }

    cout << "\n3. Хук при ошибке выделения памяти:" << endl;
    cout << "  Включить обработчик ошибок malloc? (y/n): ";
    char enable_hook;
    cin >> enable_hook;

    if (enable_hook == 'y' || enable_hook == 'Y') {
        smart_modify_config(config_path, "configUSE_MALLOC_FAILED_HOOK", "1");
        cout << "  Обработчик ошибок malloc включен" << endl;
        cout << "  Реализуйте функцию vApplicationMallocFailedHook() в своем коде" << endl;
    }
    else {
        smart_modify_config(config_path, "configUSE_MALLOC_FAILED_HOOK", "0");
        cout << "  Обработчик ошибок malloc отключен" << endl;
    }

    cout << "\n4. Статистика использования памяти:" << endl;
    cout << "  Включить отслеживание минимального свободного размера кучи? (y/n): ";
    char enable_stats;
    cin >> enable_stats;

    if (enable_stats == 'y' || enable_stats == 'Y') {
        smart_modify_config(config_path, "configUSE_TRACE_FACILITY", "1");
        smart_modify_config(config_path, "configGENERATE_RUN_TIME_STATS", "0");
        cout << "  Статистика включена. Доступны функции:" << endl;
        cout << "    - xPortGetFreeHeapSize()" << endl;
        cout << "    - xPortGetMinimumEverFreeHeapSize()" << endl;
    }
    else {
        cout << "  Статистика отключена" << endl;
    }

    cout << "\n=== РЕКОМЕНДАЦИИ ===" << endl;
    cout << "\nДля максимальной защиты от фрагментации памяти:" << endl;
    cout << "1. Используйте heap_4.c (рекомендуется)" << endl;
    cout << "2. Или heap_5.c для нескольких областей RAM" << endl;
    cout << "\nПодробная инструкция по выбору и интеграции файла кучи" << endl;
    cout << "представлена в Руководстве Пользователя." << endl;

    cout << "\n=== НАСТРОЙКА ЗАВЕРШЕНА ===" << endl;
    cout << "✓ Механизм защиты динамической памяти настроен" << endl;
    cout << "✓ Файл " << config_path << " обновлен" << endl;
    cout << "✓ Backup конфигурации создан" << endl;
    cout << "✓ Инструкция по выбору файла кучи представлена в Руководстве Пользователя" << endl;
}
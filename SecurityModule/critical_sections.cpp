#include "critical_sections.h"
#include "file_utils.h"
#include "config_parser.h"
#include <iostream>
#include <fstream>
#include <string>

using namespace std;

void install_critical_sections() {
    cout << "\n==========================================================" << endl;
    cout << "      КОНТРОЛЬ КРИТИЧЕСКИХ СЕКЦИЙ (taskENTER/EXIT_CRITICAL)" << endl;
    cout << "==========================================================" << endl;

    cout << "\nУкажите путь к папке с FreeRTOS: ";
    string freertos_path;
    cin >> freertos_path;

    string config_path;
    if (!find_freertos_config(freertos_path, config_path)) {
        cout << "ОШИБКА: Не удалось найти FreeRTOSConfig.h" << endl;
        return;
    }

    cout << "[OK] Конфигурационный файл найден: " << config_path << endl;

    // Создаем backup
    cout << "\n[BACKUP] Создаем backup конфигурации..." << endl;
    ifstream src(config_path, ios::binary);
    ofstream dst(config_path + ".backup_critical", ios::binary);
    dst << src.rdbuf();
    src.close();
    dst.close();
    cout << "[OK] Backup создан: " << config_path << ".backup_critical" << endl;

    CriticalSectionsConfig config;

    cout << "\n=== КОНФИГУРАЦИЯ МОДУЛЯ КРИТИЧЕСКИХ СЕКЦИЙ ===" << endl;

    // 1. Безопасные обертки (RAII)
    cout << "\n1. БЕЗОПАСНЫЕ ОБЕРТКИ (RAII-СТИЛЬ)" << endl;
    cout << "   Генерировать обертки для автоматического выхода?" << endl;
    cout << "   Предотвращает ошибку 'забыли taskEXIT_CRITICAL()'." << endl;
    cout << "\n   Сгенерировать безопасные обертки? (y/n): ";
    char enable_wrappers;
    cin >> enable_wrappers;
    config.enable_safe_wrappers = (enable_wrappers == 'y' || enable_wrappers == 'Y');

    // 2. Настройка приоритетов прерываний
    cout << "\n2. НАСТРОЙКА ПРИОРИТЕТОВ ПРЕРЫВАНИЙ" << endl;
    cout << "   Важный параметр: configMAX_SYSCALL_INTERRUPT_PRIORITY" << endl;

    cout << "\n   Настроить приоритеты прерываний? (y/n): ";
    char enable_irq;
    cin >> enable_irq;
    config.enable_interrupt_checks = (enable_irq == 'y' || enable_irq == 'Y');

    if (config.enable_interrupt_checks) {
        cout << "\n   ТИПИЧНЫЕ ЗНАЧЕНИЯ ДЛЯ CORTEX-M:" << endl;
        cout << "   (меньше число = выше приоритет)" << endl;
        cout << "   - 5: стандарт для большинства систем" << endl;
        cout << "   - 10-15: если есть high-priority прерывания" << endl;
        cout << "   - 1-3: для safety-critical систем" << endl;
        cout << "\n   Введите значение (рекомендуемо 5): ";
        cin >> config.syscall_interrupt_priority;
    }

    cout << "\n=== ВЫПОЛНЕНИЕ НАСТРОЙКИ ===" << endl;

    // 1. Настройка приоритетов прерываний
    if (config.enable_interrupt_checks) {
        cout << "\n1. НАСТРОЙКА ПРИОРИТЕТОВ ПРЕРЫВАНИЙ" << endl;
        string current_priority = find_define_value_from_file(config_path, "configMAX_SYSCALL_INTERRUPT_PRIORITY");
        if (current_priority.empty()) {
            cout << "   [INFO] configMAX_SYSCALL_INTERRUPT_PRIORITY не настроен" << endl;
            smart_modify_config(config_path, "configMAX_SYSCALL_INTERRUPT_PRIORITY",
                to_string(config.syscall_interrupt_priority));
            cout << "   [OK] Установлено значение: " << config.syscall_interrupt_priority << endl;
        }
        else {
            cout << "   [OK] Текущее значение: " << current_priority << endl;
            if (!values_match(current_priority, to_string(config.syscall_interrupt_priority))) {
                cout << "   Изменить на " << config.syscall_interrupt_priority << "? (y/n): ";
                char change;
                cin >> change;
                if (change == 'y' || change == 'Y') {
                    smart_modify_config(config_path, "configMAX_SYSCALL_INTERRUPT_PRIORITY",
                        to_string(config.syscall_interrupt_priority));
                }
            }
        }
    }

    // 2. Генерация безопасных оберток
    if (config.enable_safe_wrappers) {
        cout << "\n2. ГЕНЕРАЦИЯ БЕЗОПАСНЫХ ОБЕРОТОК" << endl;
        string wrapper_path = freertos_path + "/critical_section_safe.h";
        ofstream wrapper(wrapper_path);

        if (wrapper.is_open()) {
            wrapper << "/*\n";
            wrapper << " * БЕЗОПАСНЫЕ ОБЕРТКИ ДЛЯ КРИТИЧЕСКИХ СЕКЦИЙ\n";
            wrapper << " * Автоматически генерировано Security Module\n";
            wrapper << " * \n";
            wrapper << " * Использование:\n";
            wrapper << " *   SAFE_CRITICAL_SECTION() {\n";
            wrapper << " *       // защищенный код\n";
            wrapper << " *   }\n";
            wrapper << " */\n\n";
            wrapper << "#ifndef CRITICAL_SECTION_SAFE_H\n";
            wrapper << "#define CRITICAL_SECTION_SAFE_H\n\n";
            wrapper << "#include \"FreeRTOS.h\"\n";
            wrapper << "#include \"task.h\"\n\n";

            // Простой RAII-класс
            wrapper << "class SafeCriticalSection {\n";
            wrapper << "private:\n";
            wrapper << "    bool entered;\n";
            wrapper << "    \n";
            wrapper << "    // Запрещаем копирование и присваивание\n";
            wrapper << "    SafeCriticalSection(const SafeCriticalSection&) = delete;\n";
            wrapper << "    SafeCriticalSection& operator=(const SafeCriticalSection&) = delete;\n";
            wrapper << "    \n";
            wrapper << "public:\n";
            wrapper << "    SafeCriticalSection() : entered(true) {\n";
            wrapper << "        taskENTER_CRITICAL();\n";
            wrapper << "    }\n";
            wrapper << "    \n";
            wrapper << "    ~SafeCriticalSection() {\n";
            wrapper << "        if (entered) {\n";
            wrapper << "            taskEXIT_CRITICAL();\n";
            wrapper << "        }\n";
            wrapper << "    }\n";
            wrapper << "    \n";
            wrapper << "    // Можно выйти раньше, если нужно\n";
            wrapper << "    void exitEarly() {\n";
            wrapper << "        if (entered) {\n";
            wrapper << "            taskEXIT_CRITICAL();\n";
            wrapper << "            entered = false;\n";
            wrapper << "        }\n";
            wrapper << "    }\n";
            wrapper << "};\n\n";

            // Удобный макрос
            wrapper << "#define SAFE_CRITICAL_SECTION() \\\n";
            wrapper << "    for (SafeCriticalSection __safe_critical; \\\n";
            wrapper << "         __safe_critical.exitEarly(), false; )\n\n";

            wrapper << "#endif // CRITICAL_SECTION_SAFE_H\n";

            wrapper.close();
            cout << "   [OK] Файл с безопасными обертками создан: " << wrapper_path << endl;
        }
        else {
            cout << "   [ERROR] Не удалось создать файл оберток" << endl;
        }
    }

    cout << "\n=== НАСТРОЙКА ЗАВЕРШЕНА ===" << endl;
    cout << "[OK] Модуль контроля критических секций настроен" << endl;
    cout << "[OK] Основной конфиг: " << config_path << endl;

    if (config.enable_safe_wrappers) {
        cout << "[OK] Безопасные обертки: critical_section_safe.h" << endl;
        cout << "[INFO] Добавьте #include \"critical_section_safe.h\" в ваш проект" << endl;
    }

    cout << "[OK] Backup создан: " << config_path << ".backup_critical" << endl;

    cout << "\nПодробные инструкции по использованию смотрите в руководстве пользователя." << endl;
}
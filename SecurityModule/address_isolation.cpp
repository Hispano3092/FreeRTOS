#include "address_isolation.h"
#include "memory_management.h"
#include "file_utils.h"
#include "config_parser.h"
#include <iostream>
#include <fstream>
#include <string>
#include <stdexcept>

using namespace std;

void install_address_space_isolation() {
    cout << "\n==========================================================" << endl;
    cout << "   ИЗОЛЯЦИЯ АДРЕСНОГО ПРОСТРАНСТВА ЗАДАЧ" << endl;
    cout << "==========================================================" << endl;

    // Запрашиваем папку с FreeRTOS
    cout << "\nУкажите путь к папке с FreeRTOS: ";
    string freertos_path;
    cin >> freertos_path;

    // Ищем конфиг файл
    string config_path;
    if (!find_freertos_config(freertos_path, config_path)) {
        cout << "ОШИБКА: Не удалось найти FreeRTOSConfig.h" << endl;
        return;
    }

    cout << "[OK] Конфигурационный файл найден: " << config_path << endl;

    // Создаем backup
    cout << "\n[BACKUP] Создаем backup конфигурации..." << endl;
    ifstream src(config_path, ios::binary);
    ofstream dst(config_path + ".backup_isolation", ios::binary);
    dst << src.rdbuf();
    src.close();
    dst.close();
    cout << "[OK] Backup создан: " << config_path << ".backup_isolation" << endl;

    cout << "\n=== ИЗОЛЯЦИЯ АДРЕСНОГО ПРОСТРАНСТВА ЗАДАЧ ===" << endl;

    // 1. Проверяем, включен ли MPU
    cout << "\n1. ПРОВЕРКА ПОДДЕРЖКИ MPU" << endl;
    string mpu_enabled = find_define_value_from_file(config_path, "configENABLE_MPU");

    if (mpu_enabled.empty() || !values_match(mpu_enabled, "1")) {
        cout << "   [WARNING] MPU не включен в конфигурации!" << endl;
        cout << "   Изоляция задач требует включения MPU." << endl;
        cout << "\n   Включить MPU сейчас? (y/n): ";
        char enable_mpu_now;
        cin >> enable_mpu_now;

        if (enable_mpu_now == 'y' || enable_mpu_now == 'Y') {
            cout << "\n   [INFO] Запускается модуль настройки MPU..." << endl;
            cout << "   -----------------------------------------" << endl;

            // Сохраняем текущий путь для возврата
            string saved_freertos_path = freertos_path;

            try {
                // Вызываем модуль настройки MPU
                install_process_memory_management();

                cout << "\n   -----------------------------------------" << endl;

                // Проверяем, успешно ли завершилась настройка MPU
                string new_config_path;
                if (!find_freertos_config(saved_freertos_path, new_config_path)) {
                    cout << "   [ERROR] Не удалось найти FreeRTOSConfig.h после настройки MPU" << endl;
                    cout << "   Изоляция задач отменена." << endl;
                    cout << "\n=== НАСТРОЙКА ПРЕРВАНА ===" << endl;
                    return;
                }

                // Обновляем путь к конфигу
                config_path = new_config_path;
                cout << "   [OK] Настройка MPU завершена" << endl;
                cout << "   Продолжаем настройку изоляции задач..." << endl;

                // Проверяем, что MPU теперь включен
                mpu_enabled = find_define_value_from_file(config_path, "configENABLE_MPU");
                if (mpu_enabled.empty() || !values_match(mpu_enabled, "1")) {
                    cout << "   [WARNING] MPU всё ещё не включен после настройки" << endl;
                    cout << "   Возможно, пользователь отменил настройку MPU." << endl;
                    cout << "   Изоляция задач отменена." << endl;
                    cout << "\n=== НАСТРОЙКА ПРЕРВАНА ===" << endl;
                    return;
                }

            }
            catch (const exception& e) {
                cout << "\n   -----------------------------------------" << endl;
                cout << "   [ERROR] Ошибка при настройке MPU: " << e.what() << endl;
                cout << "   Изоляция задач отменена." << endl;
                cout << "\n=== НАСТРОЙКА ПРЕРВАНА ===" << endl;
                return;
            }
            catch (...) {
                cout << "\n   -----------------------------------------" << endl;
                cout << "   [ERROR] Неизвестная ошибка при настройке MPU" << endl;
                cout << "   Изоляция задач отменена." << endl;
                cout << "\n=== НАСТРОЙКА ПРЕРВАНА ===" << endl;
                return;
            }
        }
        else {
            cout << "   [INFO] Изоляция задач невозможна без MPU" << endl;
            cout << "\n=== НАСТРОЙКА ПРЕРВАНА ===" << endl;
            return;
        }
    }
    else {
        cout << "   [OK] MPU уже включен" << endl;
    }

    // 2. Основной вопрос об изоляции
    cout << "\n2. ВКЛЮЧЕНИЕ ИЗОЛЯЦИИ ЗАДАЧ" << endl;
    cout << "   Изоляция позволяет задачам работать в собственных" << endl;
    cout << "   защищённых областях памяти (песочницах)." << endl;
    cout << "\n   Включить изоляцию адресного пространства задач? (y/n): ";
    char enable_isolation;
    cin >> enable_isolation;

    if (enable_isolation != 'y' && enable_isolation != 'Y') {
        smart_modify_config(config_path, "configUSE_TASK_MPU_REGIONS", "0");
        cout << "   [OK] Изоляция задач отключена" << endl;
        cout << "\n=== НАСТРОЙКА ЗАВЕРШЕНA ===" << endl;
        return;
    }

    // 3. Детали конфигурации
    cout << "\n3. ПАРАМЕТРЫ ИЗОЛЯЦИИ" << endl;

    // 3.1. Число защищённых регионов на задачу
    cout << "   Сколько регионов MPU выделить для каждой задачи?" << endl;
    cout << "   Рекомендуется минимум 2 региона на задачу:" << endl;
    cout << "   - 1 регион для кода/констант (только чтение)" << endl;
    cout << "   - 1 регион для данных/стека (чтение/запись)" << endl;
    cout << "   Введите количество (рекомендуемо 2-3): ";

    int regions_per_task;
    cin >> regions_per_task;

    if (regions_per_task < 2) {
        cout << "   [WARNING] Меньше 2 регионов может быть недостаточно" << endl;
    }

    // 3.2. Привилегированный режим
    cout << "\n4. РЕЖИМ ВЫПОЛНЕНИЯ ЗАДАЧ" << endl;
    cout << "   Задачи должны выполняться в привилегированном режиме?" << endl;
    cout << "   - Да: полный доступ к системе" << endl;
    cout << "   - Нет: ограниченный доступ (рекомендуемо для безопасности)" << endl;
    cout << "   (y/n): ";
    char privileged_mode;
    cin >> privileged_mode;
    bool use_privileged = (privileged_mode == 'y' || privileged_mode == 'Y');

    // 3.3. Стартовый индекс регионов
    cout << "\n5. РАСПРЕДЕЛЕНИЕ РЕГИОНОВ MPU" << endl;

    // Определяем сколько системных регионов уже используется
    string total_regions_str = find_define_value_from_file(config_path, "configTOTAL_MPU_REGIONS");
    int total_regions = 8; // По умолчанию для Cortex-M3/M4

    if (!total_regions_str.empty()) {
        try {
            total_regions = stoi(total_regions_str);
        }
        catch (...) {
            // Оставляем значение по умолчанию
        }
    }

    // Типично: 3 региона для системы (Flash, RAM, Periph)
    int system_regions = 3;
    int available_for_tasks = total_regions - system_regions;
    int max_tasks = available_for_tasks / regions_per_task;

    cout << "   Доступно регионов MPU: " << total_regions << endl;
    cout << "   Системные регионы: " << system_regions << endl;
    cout << "   Доступно для задач: " << available_for_tasks << endl;
    cout << "   Максимум задач при " << regions_per_task << " регионах на задачу: " << max_tasks << endl;

    if (max_tasks <= 0) {
        cout << "   [ERROR] Недостаточно регионов MPU для изоляции задач!" << endl;
        cout << "   Увеличьте configTOTAL_MPU_REGIONS или уменьшите регионы на задачу." << endl;
        cout << "\n=== НАСТРОЙКА ПРЕРВАНА ===" << endl;
        return;
    }

    cout << "\n=== ВЫПОЛНЕНИЕ НАСТРОЙКИ ===" << endl;

    // 1. Включаем изоляцию задач
    cout << "\n1. НАСТРОЙКА ИЗОЛЯЦИИ ЗАДАЧ" << endl;

    smart_modify_config(config_path, "configUSE_TASK_MPU_REGIONS", "1");
    cout << "   [OK] configUSE_TASK_MPU_REGIONS = 1" << endl;

    // 2. Число защищённых регионов на задачу
    smart_modify_config(config_path, "configNUM_PROTECTED_MEMORY_REGIONS",
        to_string(regions_per_task));
    cout << "   [OK] configNUM_PROTECTED_MEMORY_REGIONS = " << regions_per_task << endl;

    // 3. Привилегированный режим
    if (use_privileged) {
        smart_modify_config(config_path, "configUSE_PRIVILEGED_MODE", "1");
        cout << "   [OK] configUSE_PRIVILEGED_MODE = 1 (привилегированные задачи)" << endl;
    }
    else {
        smart_modify_config(config_path, "configUSE_PRIVILEGED_MODE", "0");
        cout << "   [OK] configUSE_PRIVILEGED_MODE = 0 (непривилегированные задачи)" << endl;
    }

    // 4. Увеличиваем размер стека (MPU требует больше стека)
    cout << "\n2. НАСТРОЙКА СТЕКА ДЛЯ ИЗОЛИРОВАННЫХ ЗАДАЧ" << endl;

    string current_stack = find_define_value_from_file(config_path, "configMINIMAL_STACK_SIZE");
    int recommended_stack = 512; // Для изолированных задач нужно больше

    if (!current_stack.empty()) {
        try {
            int stack_size = stoi(current_stack);
            if (stack_size < recommended_stack) {
                cout << "   Текущий размер стека: " << stack_size << " байт" << endl;
                cout << "   Рекомендуется увеличить до " << recommended_stack << "+ байт" << endl;
                cout << "   Увеличить configMINIMAL_STACK_SIZE? (y/n): ";
                char increase_stack;
                cin >> increase_stack;
                if (increase_stack == 'y' || increase_stack == 'Y') {
                    smart_modify_config(config_path, "configMINIMAL_STACK_SIZE",
                        to_string(recommended_stack));
                    cout << "   [OK] configMINIMAL_STACK_SIZE = " << recommended_stack << endl;
                }
            }
            else {
                cout << "   [OK] Размер стека достаточен: " << stack_size << " байт" << endl;
            }
        }
        catch (...) {
            // Не удалось преобразовать
        }
    }

    // 5. Настройка индекса начала регионов задач (опционально)
    cout << "\n3. ДОПОЛНИТЕЛЬНЫЕ НАСТРОЙКИ" << endl;
    cout << "   Установить начальный индекс для регионов задач?" << endl;
    cout << "   По умолчанию задачи используют регионы после системных." << endl;
    cout << "   Установить вручную? (y/n): ";
    char set_start_index;
    cin >> set_start_index;

    if (set_start_index == 'y' || set_start_index == 'Y') {
        cout << "   Введите начальный индекс (рекомендуемо " << system_regions << "): ";
        int start_index;
        cin >> start_index;

        if (start_index >= 0 && start_index < total_regions) {
            smart_modify_config(config_path, "configTASK_MPU_REGIONS_START_INDEX",
                to_string(start_index));
            cout << "   [OK] configTASK_MPU_REGIONS_START_INDEX = " << start_index << endl;
        }
        else {
            cout << "   [INFO] Некорректный индекс, оставлено по умолчанию" << endl;
        }
    }

    cout << "\n=== НАСТРОЙКА ЗАВЕРШЕНА ===" << endl;
    cout << "[OK] Модуль изоляции адресного пространства настроен" << endl;
    cout << "[OK] FreeRTOSConfig.h обновлен" << endl;
    cout << "[OK] Backup конфигурации создан" << endl;

    cout << "\nУСТАНОВЛЕННЫЕ ПАРАМЕТРЫ:" << endl;
    cout << "   • configUSE_TASK_MPU_REGIONS = 1" << endl;
    cout << "   • configNUM_PROTECTED_MEMORY_REGIONS = " << regions_per_task << endl;
    cout << "   • configUSE_PRIVILEGED_MODE = " << (use_privileged ? "1" : "0") << endl;

    cout << "\nОГРАНИЧЕНИЯ И РЕКОМЕНДАЦИИ:" << endl;
    cout << "   • Всего регионов MPU: " << total_regions << endl;
    cout << "   • Регионов на задачу: " << regions_per_task << endl;
    cout << "   • Максимум изолированных задач: " << max_tasks << endl;
    cout << "   • Для создания изолированных задач используйте xTaskCreateRestricted()" << endl;

    cout << "\nСЛЕДУЮЩИЕ ШАГИ:" << endl;
    cout << "1. Используйте xTaskCreateRestricted() для создания изолированных задач" << endl;
    cout << "2. Настройте Memory Management Fault Handler" << endl;
    cout << "3. Подробные примеры смотрите в руководстве пользователя" << endl;
}
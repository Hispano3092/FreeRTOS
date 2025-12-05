#include "memory_management.h"
#include "file_utils.h"
#include "config_parser.h"
#include <iostream>
#include <fstream>
#include <string>

using namespace std;

void install_process_memory_management() {
    cout << "\n==========================================================" << endl;
    cout << "   УПРАВЛЕНИЕ ПАМЯТЬЮ ПРОЦЕССОВ (MPU НАСТРОЙКА)" << endl;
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
    ofstream dst(config_path + ".backup_mpu", ios::binary);
    dst << src.rdbuf();
    src.close();
    dst.close();
    cout << "[OK] Backup создан: " << config_path << ".backup_mpu" << endl;

    cout << "\n=== НАСТРОЙКА MPU ДЛЯ FREERTOS ===" << endl;

    // 1. Основной вопрос про MPU
    cout << "\n1. ПОДДЕРЖКА MPU В ПРОЦЕССОРЕ" << endl;
    cout << "   MPU (Memory Protection Unit) позволяет защищать память." << endl;
    cout << "   Обычно есть в: Cortex-M3/M4/M7/M33, Cortex-R, Cortex-A," << endl;
    cout << "   некоторых RISC-V и других архитектурах." << endl;
    cout << "\n   Включить поддержку MPU в FreeRTOS? (y/n): ";
    char enable_mpu;
    cin >> enable_mpu;

    if (enable_mpu != 'y' && enable_mpu != 'Y') {
        // Отключаем MPU поддержку
        smart_modify_config(config_path, "configENABLE_MPU", "0");
        smart_modify_config(config_path, "configUSE_MPU_WRAPPERS", "0");
        cout << "\n   [OK] Поддержка MPU отключена в конфигурации" << endl;
        cout << "\n=== НАСТРОЙКА ЗАВЕРШЕНА ===" << endl;
        return;
    }

    // 2. Детали MPU (если включен)
    cout << "\n2. ДЕТАЛИ КОНФИГУРАЦИИ MPU" << endl;

    // 2.1. Количество регионов MPU
    cout << "   Сколько регионов MPU в вашем процессоре?" << endl;
    cout << "   Типичные значения:" << endl;
    cout << "   - 8: Cortex-M3, Cortex-M4" << endl;
    cout << "   - 12: Некоторые Cortex-M7" << endl;
    cout << "   - 16: Cortex-M7, Cortex-M33, Cortex-R" << endl;
    cout << "   - 0: Оставить значение по умолчанию FreeRTOS" << endl;
    cout << "\n   Введите количество регионов (0/8/12/16): ";

    int mpu_regions;
    cin >> mpu_regions;

    // 2.2. FPU поддержка
    cout << "\n3. ПОДДЕРЖКА FPU (FLOATING POINT UNIT)" << endl;
    cout << "   Есть ли в процессоре FPU (сопроцессор для чисел с плавающей точкой)?" << endl;
    cout << "   (y/n): ";
    char enable_fpu;
    cin >> enable_fpu;
    bool has_fpu = (enable_fpu == 'y' || enable_fpu == 'Y');

    // 2.3. TrustZone (для ARMv8-M)
    cout << "\n4. TRUSTZONE БЕЗОПАСНОСТЬ (ARMv8-M)" << endl;
    cout << "   Используется ли TrustZone (например в Cortex-M33)? (y/n): ";
    char enable_tz;
    cin >> enable_tz;
    bool has_trustzone = (enable_tz == 'y' || enable_tz == 'Y');

    // 2.4. Регионы для задач
    cout << "\n5. РЕГИОНЫ MPU ДЛЯ ЗАДАЧ" << endl;
    cout << "   Использовать отдельные регионы MPU для каждой задачи?" << endl;
    cout << "   Это позволяет изолировать задачи друг от друга. (y/n): ";
    char use_task_regions;
    cin >> use_task_regions;
    bool task_regions = (use_task_regions == 'y' || use_task_regions == 'Y');

    cout << "\n=== ВЫПОЛНЕНИЕ НАСТРОЙКИ ===" << endl;

    // 1. Основные параметры MPU
    cout << "\n1. НАСТРОЙКА ОСНОВНЫХ ПАРАМЕТРОВ MPU" << endl;

    smart_modify_config(config_path, "configENABLE_MPU", "1");
    cout << "   [OK] configENABLE_MPU = 1" << endl;

    smart_modify_config(config_path, "configUSE_MPU_WRAPPERS", "1");
    cout << "   [OK] configUSE_MPU_WRAPPERS = 1" << endl;

    // 2. Количество регионов (если указано)
    if (mpu_regions > 0) {
        smart_modify_config(config_path, "configTOTAL_MPU_REGIONS",
            to_string(mpu_regions));
        cout << "   [OK] configTOTAL_MPU_REGIONS = " << mpu_regions << endl;
    }
    else {
        cout << "   [INFO] Количество регионов оставлено по умолчанию FreeRTOS" << endl;
    }

    // 3. FPU
    if (has_fpu) {
        smart_modify_config(config_path, "configENABLE_FPU", "1");
        cout << "   [OK] configENABLE_FPU = 1" << endl;
    }
    else {
        smart_modify_config(config_path, "configENABLE_FPU", "0");
        cout << "   [OK] configENABLE_FPU = 0" << endl;
    }

    // 4. TrustZone
    if (has_trustzone) {
        smart_modify_config(config_path, "configENABLE_TRUSTZONE", "1");
        cout << "   [OK] configENABLE_TRUSTZONE = 1" << endl;
    }
    else {
        smart_modify_config(config_path, "configENABLE_TRUSTZONE", "0");
        cout << "   [OK] configENABLE_TRUSTZONE = 0" << endl;
    }

    // 5. Атрибуты памяти (значение по умолчанию)
    smart_modify_config(config_path, "configTEX_S_C_B_SRAM", "0x07");
    cout << "   [OK] configTEX_S_C_B_SRAM = 0x07" << endl;

    // 6. Регионы для задач
    if (task_regions) {
        smart_modify_config(config_path, "configUSE_TASK_MPU_REGIONS", "1");
        cout << "   [OK] configUSE_TASK_MPU_REGIONS = 1" << endl;

        // Проверка размера стека
        string current_stack = find_define_value_from_file(config_path, "configMINIMAL_STACK_SIZE");
        if (!current_stack.empty()) {
            try {
                int stack_size = stoi(current_stack);
                if (stack_size < 256) {
                    cout << "\n   [INFO] Текущий размер стека: " << stack_size << " байт" << endl;
                    cout << "   Рекомендуется увеличить до 256+ байт при использовании MPU." << endl;
                    cout << "   Увеличить configMINIMAL_STACK_SIZE до 256? (y/n): ";
                    char increase_stack;
                    cin >> increase_stack;
                    if (increase_stack == 'y' || increase_stack == 'Y') {
                        smart_modify_config(config_path, "configMINIMAL_STACK_SIZE", "256");
                        cout << "   [OK] configMINIMAL_STACK_SIZE = 256" << endl;
                    }
                }
            }
            catch (...) {
                // Не удалось преобразовать
            }
        }
    }
    else {
        smart_modify_config(config_path, "configUSE_TASK_MPU_REGIONS", "0");
        cout << "   [OK] configUSE_TASK_MPU_REGIONS = 0" << endl;
    }

    cout << "\n=== НАСТРОЙКА ЗАВЕРШЕНА ===" << endl;
    cout << "[OK] Модуль управления памятью процессов настроен" << endl;
    cout << "[OK] FreeRTOSConfig.h обновлен для поддержки MPU" << endl;
    cout << "[OK] Backup конфигурации создан" << endl;

    cout << "\nУСТАНОВЛЕННЫЕ ПАРАМЕТРЫ:" << endl;
    cout << "   • configENABLE_MPU = 1" << endl;
    cout << "   • configUSE_MPU_WRAPPERS = 1" << endl;
    if (mpu_regions > 0) {
        cout << "   • configTOTAL_MPU_REGIONS = " << mpu_regions << endl;
    }
    cout << "   • configENABLE_FPU = " << (has_fpu ? "1" : "0") << endl;
    cout << "   • configENABLE_TRUSTZONE = " << (has_trustzone ? "1" : "0") << endl;
    cout << "   • configTEX_S_C_B_SRAM = 0x07" << endl;
    cout << "   • configUSE_TASK_MPU_REGIONS = " << (task_regions ? "1" : "0") << endl;

    cout << "\nПодробные инструкции по использованию смотрите в руководстве пользователя." << endl;
}
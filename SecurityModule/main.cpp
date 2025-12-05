#include "security_module.h"
#include <iostream>
#include <string>
#include <vector>

using namespace std;

int main(int argc, char* argv[]) {
    setlocale(LC_ALL, "rus");

    if (argc == 1) {
        cout << "Используйте --help для просмотра доступных команд" << endl;
        return 0;
    }

    vector<string> args(argv + 1, argv + argc);

    // Проверка на --help
    for (size_t i = 0; i < args.size(); i++) {
        if (parseCommand(args[i]) == HELP) {
            show_help();
            return 0;
        }
    }

    cout << "\n=== НАЧАЛО УСТАНОВКИ МЕХАНИЗМОВ БЕЗОПАСНОСТИ ===\n" << endl;

    // Выполнение команд
    for (size_t i = 0; i < args.size(); i++) {
        Command cmd = parseCommand(args[i]);

        if (cmd == HELP) continue;

        switch (cmd) {
        case MEMORY_PROTECTION:
            install_memory_protection();
            break;
        case SIGNATURE_VERIFICATION:
            install_signature_verification();
            break;
        case SECURE_BOOT:
            install_secure_boot();
            break;
        case MEMORY_MANAGEMENT:
            install_process_memory_management();
            break;
        case ADDRESS_ISOLATION:
            install_address_space_isolation();
            break;
        case FS_INTEGRITY:
            install_fs_integrity();
            break;
        case CRITICAL_SECTIONS:
            install_critical_sections();
            break;
        case EVENT_LOGGING:
            install_event_logging();
            break;
        case ALL:
            cout << "Установка всех механизмов безопасности..." << endl;
            install_memory_protection();
            install_signature_verification();
            install_secure_boot();
            install_process_memory_management();
            install_address_space_isolation();
            install_fs_integrity();
            install_critical_sections();
            install_event_logging();
            break;
        case UNKNOWN:
            cout << "Неизвестная команда: " << args[i] << endl;
            break;
        }
    }

    cout << "\n=== УСТАНОВКА ЗАВЕРШЕНА ===" << endl;
    return 0;
}
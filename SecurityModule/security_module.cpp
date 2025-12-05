#include "security_module.h"
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// ==============================
// Реализация общих функций
// ==============================

void show_help() {
    cout << "Доступные команды:" << endl;
    cout << "  --enable-memory-protection    - защита динамической памяти" << endl;
    cout << "  --enable-signature-verification - верификация электронных подписей" << endl;
    cout << "  --enable-secure-boot          - безопасная загрузка" << endl;
    cout << "  --enable-memory-management    - управление памяти процессов" << endl;
    cout << "  --enable-address-isolation    - изоляция адресного пространства" << endl;
    cout << "  --enable-fs-integrity         - целостность файловой системы" << endl;
    cout << "  --enable-critical-sections    - контроль критических секций" << endl;
    cout << "  --enable-event-logging        - регистрация событий" << endl;
    cout << "  --enable-all                  - все механизмы" << endl;
    cout << "  --help                        - справка" << endl;
}

Command parseCommand(const string& arg) {
    if (arg == "--help") return HELP;
    if (arg == "--enable-memory-protection") return MEMORY_PROTECTION;
    if (arg == "--enable-signature-verification") return SIGNATURE_VERIFICATION;
    if (arg == "--enable-secure-boot") return SECURE_BOOT;
    if (arg == "--enable-memory-management") return MEMORY_MANAGEMENT;
    if (arg == "--enable-address-isolation") return ADDRESS_ISOLATION;
    if (arg == "--enable-fs-integrity") return FS_INTEGRITY;
    if (arg == "--enable-critical-sections") return CRITICAL_SECTIONS;
    if (arg == "--enable-event-logging") return EVENT_LOGGING;
    if (arg == "--enable-all") return ALL;
    return UNKNOWN;
}

// Остальные функции install_* теперь будут в отдельных модулях
// Здесь оставляем только их объявления
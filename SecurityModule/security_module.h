#ifndef SECURITY_MODULE_H
#define SECURITY_MODULE_H

#include <string>

// ==============================
// Объявления основных функций
// ==============================

void install_memory_protection();
void install_signature_verification();
void install_secure_boot();
void install_process_memory_management();
void install_address_space_isolation();
void install_fs_integrity();
void install_critical_sections();
void install_event_logging();

// ==============================
// Вспомогательные функции
// ==============================

void show_help();
enum Command {
    HELP,
    MEMORY_PROTECTION,
    SIGNATURE_VERIFICATION,
    SECURE_BOOT,
    MEMORY_MANAGEMENT,
    ADDRESS_ISOLATION,
    FS_INTEGRITY,
    CRITICAL_SECTIONS,
    EVENT_LOGGING,
    ALL,
    UNKNOWN
};

Command parseCommand(const std::string& arg);

#endif // SECURITY_MODULE_H
#ifndef CRITICAL_SECTIONS_H
#define CRITICAL_SECTIONS_H

#include <string>

void install_critical_sections();

struct CriticalSectionsConfig {
    bool enable_safe_wrappers = true;       // Генерация безопасных оберток
    bool enable_interrupt_checks = true;    // Проверка приоритетов прерываний
    uint32_t syscall_interrupt_priority = 5; // Приоритет для configMAX_SYSCALL_INTERRUPT_PRIORITY
};

#endif // CRITICAL_SECTIONS_H
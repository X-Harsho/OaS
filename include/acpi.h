#pragma once

using uint8_t   = unsigned char;
using uint16_t  = unsigned short;
using uint32_t  = unsigned int;
using uint64_t  = unsigned long long;
using uintptr_t = unsigned long long;
using size_t    = unsigned long long;

struct AcpiConfig {
    bool found_fadt = false;
    bool found_s5 = false;
    uint8_t revision = 0;

    // Адреси та типовий розмір регістрів керування живленням
    uint64_t pm1a_cnt_blk = 0;
    uint64_t pm1b_cnt_blk = 0;
    bool pm1a_is_mmio = false;
    bool pm1b_is_mmio = false;
    uint8_t pm1_cnt_len = 2;

    // Значення SLP_TYP для стану S5 (береться з \_S5 у DSDT/SSDT)
    uint16_t s5_slp_typ_a = 0;
    uint16_t s5_slp_typ_b = 0;
};

namespace acpi {
    // Ініціалізація таблиць (RSDP -> XSDT/RSDT -> FADT -> пошук _S5_)
    bool init();

    // Повертає поточну конфігурацію ACPI
    const AcpiConfig& config();

    // Виконує м'яке вимкнення живлення (S5).
    // Повертає false, якщо таблиці/S5 ще не розібрані (щоб шел міг вивести повідомлення).
    bool shutdown();
}
#include "acpi.h"

namespace {

constexpr uint16_t PM1_CNT_SLP_EN = (1u << 13);
constexpr uint16_t PM1_CNT_SLP_TYP_MASK = (0x7u << 10);

struct __attribute__((packed)) RsdpDescriptor {
    char signature[8];      // "RSD PTR "
    uint8_t checksum;
    char oem_id[6];
    uint8_t revision;
    uint32_t rsdt_address;
};

struct __attribute__((packed)) RsdpDescriptor20 {
    RsdpDescriptor v1;
    uint32_t length;
    uint64_t xsdt_address;
    uint8_t extended_checksum;
    uint8_t reserved[3];
};

struct __attribute__((packed)) AcpiSdtHeader {
    char signature[4];
    uint32_t length;
    uint8_t revision;
    uint8_t checksum;
    char oem_id[6];
    char oem_table_id[8];
    uint32_t oem_revision;
    uint32_t creator_id;
    uint32_t creator_revision;
};

struct __attribute__((packed)) GenericAddressStructure {
    uint8_t address_space_id; // 0 = System Memory, 1 = System I/O
    uint8_t register_bit_width;
    uint8_t register_bit_offset;
    uint8_t access_size;
    uint64_t address;
};

struct __attribute__((packed)) FadtTable {
    AcpiSdtHeader header;
    uint32_t firmware_ctrl;
    uint32_t dsdt_addr;
    uint8_t reserved1;
    uint8_t preferred_pm_profile;
    uint16_t sci_int;
    uint32_t smi_cmd;
    uint8_t acpi_enable;
    uint8_t acpi_disable;
    uint8_t s4bios_req;
    uint8_t pstate_cnt;
    uint32_t pm1a_evt_blk;
    uint32_t pm1b_evt_blk;
    uint32_t pm1a_cnt_blk;
    uint32_t pm1b_cnt_blk;
    uint32_t pm2_cnt_blk;
    uint32_t pm_tmr_blk;
    uint32_t gpe0_blk;
    uint32_t gpe1_blk;
    uint8_t pm1_evt_len;
    uint8_t pm1_cnt_len;
    uint8_t pm2_cnt_len;
    uint8_t pm_tmr_len;
    uint8_t gpe0_len;
    uint8_t gpe1_len;
    uint8_t gpe1_base;
    uint8_t cst_cnt;
    uint16_t p_lvl2_lat;
    uint16_t p_lvl3_lat;
    uint16_t flush_size;
    uint16_t flush_stride;
    uint8_t duty_offset;
    uint8_t duty_width;
    uint8_t day_alrm;
    uint8_t mon_alrm;
    uint8_t century;
    uint16_t iapc_boot_arch;
    uint8_t reserved2;
    uint32_t flags;
    GenericAddressStructure reset_reg;
    uint8_t reset_value;
    uint16_t arm_boot_arch;
    uint8_t fadt_minor_version;
    uint64_t x_firmware_ctrl;
    uint64_t x_dsdt;
    GenericAddressStructure x_pm1a_evt_blk;
    GenericAddressStructure x_pm1b_evt_blk;
    GenericAddressStructure x_pm1a_cnt_blk;
    GenericAddressStructure x_pm1b_cnt_blk;
};

AcpiConfig g_cfg;

static inline void outw(uint16_t port, uint16_t val) {
    __asm__ __volatile__("outw %0, %1" : : "a"(val), "Nd"(port));
}

static inline void mmio_write16(uint64_t addr, uint16_t val) {
    volatile uint16_t* ptr = reinterpret_cast<volatile uint16_t*>(addr);
    *ptr = val;
}

bool verify_checksum(const void* data, size_t len) {
    const uint8_t* bytes = static_cast<const uint8_t*>(data);
    uint8_t sum = 0;
    for (size_t i = 0; i < len; ++i) {
        sum = static_cast<uint8_t>(sum + bytes[i]);
    }
    return sum == 0;
}

bool match_sig(const char* a, const char* b, size_t n) {
    for (size_t i = 0; i < n; ++i) {
        if (a[i] != b[i]) return false;
    }
    return true;
}

const RsdpDescriptor* scan_rsdp_range(uintptr_t start, uintptr_t end) {
    for (uintptr_t addr = start; addr + sizeof(RsdpDescriptor) <= end; addr += 16) {
        const auto* rsdp = reinterpret_cast<const RsdpDescriptor*>(addr);
        if (!match_sig(rsdp->signature, "RSD PTR ", 8)) {
            continue;
        }
        if (!verify_checksum(rsdp, sizeof(RsdpDescriptor))) {
            continue;
        }
        if (rsdp->revision >= 2) {
            const auto* rsdp2 = reinterpret_cast<const RsdpDescriptor20*>(addr);
            if (rsdp2->length < sizeof(RsdpDescriptor20) || rsdp2->length > 4096) {
                continue;
            }
            if (!verify_checksum(rsdp2, rsdp2->length)) {
                continue;
            }
        }
        return rsdp;
    }
    return nullptr;
}

const RsdpDescriptor* find_rsdp() {
    // 1. EBDA (початок EBDA лежить за адресою 0x040E у BDA, зсунутий на 4)
    const uint16_t ebda_seg = *reinterpret_cast<const uint16_t*>(0x040E);
    const uintptr_t ebda_addr = static_cast<uintptr_t>(ebda_seg) << 4;
    if (ebda_addr >= 0x80000 && ebda_addr < 0xA0000) {
        const auto* found = scan_rsdp_range(ebda_addr, ebda_addr + 1024);
        if (found) return found;
    }

    // 2. Стандартний BIOS ROM діапазон 0x000E0000..0x000FFFFF
    return scan_rsdp_range(0x000E0000, 0x00100000);
}

const FadtTable* find_fadt_in_rsdt(uint32_t rsdt_addr) {
    if (rsdt_addr == 0) return nullptr;
    const auto* hdr = reinterpret_cast<const AcpiSdtHeader*>(static_cast<uintptr_t>(rsdt_addr));
    if (hdr->length < sizeof(AcpiSdtHeader) || !verify_checksum(hdr, hdr->length)) {
        return nullptr;
    }

    size_t entries = (hdr->length - sizeof(AcpiSdtHeader)) / sizeof(uint32_t);
    const auto* ptrs = reinterpret_cast<const uint32_t*>(
        reinterpret_cast<const uint8_t*>(hdr) + sizeof(AcpiSdtHeader)
    );

    for (size_t i = 0; i < entries; ++i) {
        if (ptrs[i] == 0) continue;
        const auto* entry = reinterpret_cast<const AcpiSdtHeader*>(static_cast<uintptr_t>(ptrs[i]));
        if (match_sig(entry->signature, "FACP", 4) && entry->length >= sizeof(AcpiSdtHeader)) {
            return reinterpret_cast<const FadtTable*>(entry);
        }
    }
    return nullptr;
}

const FadtTable* find_fadt_in_xsdt(uint64_t xsdt_addr) {
    if (xsdt_addr == 0) return nullptr;
    const auto* hdr = reinterpret_cast<const AcpiSdtHeader*>(static_cast<uintptr_t>(xsdt_addr));
    if (hdr->length < sizeof(AcpiSdtHeader) || !verify_checksum(hdr, hdr->length)) {
        return nullptr;
    }

    size_t entries = (hdr->length - sizeof(AcpiSdtHeader)) / sizeof(uint64_t);
    const auto* ptrs = reinterpret_cast<const uint64_t*>(
        reinterpret_cast<const uint8_t*>(hdr) + sizeof(AcpiSdtHeader)
    );

    for (size_t i = 0; i < entries; ++i) {
        if (ptrs[i] == 0) continue;
        const auto* entry = reinterpret_cast<const AcpiSdtHeader*>(static_cast<uintptr_t>(ptrs[i]));
        if (match_sig(entry->signature, "FACP", 4) && entry->length >= sizeof(AcpiSdtHeader)) {
            return reinterpret_cast<const FadtTable*>(entry);
        }
    }
    return nullptr;
}

void parse_pm1_registers(const FadtTable* fadt) {
    g_cfg.pm1_cnt_len = fadt->pm1_cnt_len ? fadt->pm1_cnt_len : 2;

    // PM1a_CNT: пріоритет X_PM1A_CNT_BLK (ACPI 2.0+), інакше legacy pm1a_cnt_blk (I/O port)
    if (fadt->header.revision >= 2 && fadt->x_pm1a_cnt_blk.address != 0) {
        g_cfg.pm1a_cnt_blk = fadt->x_pm1a_cnt_blk.address;
        g_cfg.pm1a_is_mmio = (fadt->x_pm1a_cnt_blk.address_space_id == 0);
    } else if (fadt->pm1a_cnt_blk != 0) {
        g_cfg.pm1a_cnt_blk = fadt->pm1a_cnt_blk;
        g_cfg.pm1a_is_mmio = false;
    }

    // PM1b_CNT (опціональний другий регістр)
    if (fadt->header.revision >= 2 && fadt->x_pm1b_cnt_blk.address != 0) {
        g_cfg.pm1b_cnt_blk = fadt->x_pm1b_cnt_blk.address;
        g_cfg.pm1b_is_mmio = (fadt->x_pm1b_cnt_blk.address_space_id == 0);
    } else if (fadt->pm1b_cnt_blk != 0) {
        g_cfg.pm1b_cnt_blk = fadt->pm1b_cnt_blk;
        g_cfg.pm1b_is_mmio = false;
    }
}

namespace {

// Зчитує довжину пакета (PkgLength) у форматі ACPI AML і повертає кількість з'їдених байтів.
size_t read_pkg_length(const uint8_t* p, size_t remaining, size_t& out_len) {
    if (remaining == 0) return 0;

    uint8_t lead = p[0];
    uint8_t follow_bytes = (lead >> 6) & 0x03;
    if (1 + follow_bytes > remaining) return 0;

    if (follow_bytes == 0) {
        out_len = lead & 0x3F;
        return 1;
    }

    size_t len = lead & 0x0F;
    for (uint8_t i = 1; i <= follow_bytes; ++i) {
        len |= (static_cast<size_t>(p[i]) << (4 + (i - 1) * 8));
    }
    out_len = len;
    return 1 + follow_bytes;
}

// Зчитує одне ціле значення з елемента AML-пакета і повертає байтовий розмір елемента.
size_t read_aml_int(const uint8_t* p, size_t remaining, uint16_t& out_val) {
    if (remaining == 0) return 0;

    if (p[0] == 0x00) { // ZeroOp
        out_val = 0;
        return 1;
    }
    if (p[0] == 0x01) { // OneOp
        out_val = 1;
        return 1;
    }
    if (p[0] == 0x0A && remaining >= 2) { // BytePrefix
        out_val = p[1];
        return 2;
    }
    if (p[0] == 0x0B && remaining >= 3) { // WordPrefix
        out_val = static_cast<uint16_t>(p[1] | (p[2] << 8));
        return 3;
    }
    if (p[0] == 0x0C && remaining >= 5) { // DwordPrefix
        out_val = static_cast<uint16_t>(p[1] | (p[2] << 8));
        return 5;
    }
    if (p[0] < 0x40) { // Short integer in AML
        out_val = p[0];
        return 1;
    }

    return 0;
}

} // namespace

bool parse_s5_from_dsdt(const FadtTable* fadt) {
    uint64_t dsdt_ptr = 0;
    if (fadt->header.revision >= 2 && fadt->x_dsdt != 0) {
        dsdt_ptr = fadt->x_dsdt;
    } else if (fadt->dsdt_addr != 0) {
        dsdt_ptr = fadt->dsdt_addr;
    }
    if (dsdt_ptr == 0) return false;

    const auto* dsdt = reinterpret_cast<const AcpiSdtHeader*>(static_cast<uintptr_t>(dsdt_ptr));
    if (dsdt->length <= sizeof(AcpiSdtHeader)) return false;

    const uint8_t* aml = reinterpret_cast<const uint8_t*>(dsdt) + sizeof(AcpiSdtHeader);
    size_t aml_len = dsdt->length - sizeof(AcpiSdtHeader);

    for (size_t i = 0; i + 6 < aml_len; ++i) {
        if (aml[i] == '_' && aml[i + 1] == 'S' && aml[i + 2] == '5' && aml[i + 3] == '_') {
            // Шукаємо PackageOp (0x12) одразу після імені "_S5_" (іноді між ними є зайві байти вирівнювання/префікси)
            size_t pkg_pos = 0;
            for (size_t k = i + 4; k + 2 < aml_len && k < i + 12; ++k) {
                if (aml[k] == 0x12) {
                    pkg_pos = k;
                    break;
                }
            }
            if (pkg_pos == 0) continue;

            size_t pkg_len = 0;
            size_t hdr_bytes = read_pkg_length(aml + pkg_pos + 1, aml_len - (pkg_pos + 1), pkg_len);
            if (hdr_bytes == 0) continue;

            size_t cur_pos = pkg_pos + 1 + hdr_bytes;
            if (cur_pos >= aml_len) continue;

            // NumElements у пакеті
            uint8_t num_elems = aml[cur_pos];
            cur_pos += 1;
            if (num_elems < 1 || cur_pos >= aml_len) continue;

            uint16_t typ_a = 0;
            uint16_t typ_b = 0;

            size_t used_a = read_aml_int(aml + cur_pos, aml_len - cur_pos, typ_a);
            if (used_a == 0) continue;
            cur_pos += used_a;
            typ_b = typ_a;

            if (num_elems >= 2 && cur_pos < aml_len) {
                uint16_t parsed_b = 0;
                size_t used_b = read_aml_int(aml + cur_pos, aml_len - cur_pos, parsed_b);
                if (used_b > 0) {
                    typ_b = parsed_b;
                }
            }

            g_cfg.s5_slp_typ_a = typ_a;
            g_cfg.s5_slp_typ_b = typ_b;
            return true;
        }
    }

    return false;
}

void write_pm1_cnt(uint64_t addr, bool is_mmio, uint16_t value) {
    if (addr == 0) return;
    if (is_mmio) {
        mmio_write16(addr, value);
    } else {
        outw(static_cast<uint16_t>(addr), value);
    }
}

} // namespace

namespace acpi {

bool init() {
    g_cfg = AcpiConfig{};

    const RsdpDescriptor* rsdp = find_rsdp();
    if (!rsdp) {
        return false;
    }

    g_cfg.revision = rsdp->revision;
    const FadtTable* fadt = nullptr;

    if (rsdp->revision >= 2) {
        const auto* rsdp2 = reinterpret_cast<const RsdpDescriptor20*>(rsdp);
        if (rsdp2->xsdt_address != 0) {
            fadt = find_fadt_in_xsdt(rsdp2->xsdt_address);
        }
    }

    if (!fadt && rsdp->rsdt_address != 0) {
        fadt = find_fadt_in_rsdt(rsdp->rsdt_address);
    }

    if (!fadt) {
        return false;
    }

    g_cfg.found_fadt = true;
    parse_pm1_registers(fadt);
    g_cfg.found_s5 = parse_s5_from_dsdt(fadt);

    return g_cfg.found_fadt && g_cfg.found_s5 && (g_cfg.pm1a_cnt_blk != 0);
}

const AcpiConfig& config() {
    return g_cfg;
}

bool shutdown() {
    if (!g_cfg.found_fadt || !g_cfg.found_s5 || g_cfg.pm1a_cnt_blk == 0) {
        return false;
    }

    uint16_t val_a = static_cast<uint16_t>(
        ((g_cfg.s5_slp_typ_a << 10) & PM1_CNT_SLP_TYP_MASK) | PM1_CNT_SLP_EN
    );
    write_pm1_cnt(g_cfg.pm1a_cnt_blk, g_cfg.pm1a_is_mmio, val_a);

    if (g_cfg.pm1b_cnt_blk != 0) {
        uint16_t val_b = static_cast<uint16_t>(
            ((g_cfg.s5_slp_typ_b << 10) & PM1_CNT_SLP_TYP_MASK) | PM1_CNT_SLP_EN
        );
        write_pm1_cnt(g_cfg.pm1b_cnt_blk, g_cfg.pm1b_is_mmio, val_b);
    }

    while (true) {
        __asm__ __volatile__("cli; hlt");
    }
}

} // namespace acpi
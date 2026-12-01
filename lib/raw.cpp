#define ATA_DATA         0x1F0
#define ATA_FEATURES     0x1F1
#define ATA_SECTOR_COUNT 0x1F2
#define ATA_LBA_LOW      0x1F3
#define ATA_LBA_MID      0x1F4
#define ATA_LBA_HIGH     0x1F5
#define ATA_DEVICE       0x1F6
#define ATA_COMMAND      0x1F7
#define ATA_STATUS       0x1F7
#define ATA_CMD_READ_PIO 0x20
#define ATA_CMD_WRITE_PIO 0x30
#define ATA_CMD_IDENTIFY 0xEC
using uint8_t  = unsigned char;
using uint32_t = unsigned int;
using size_t   = unsigned long long;
inline unsigned char inb(unsigned short port) {
    unsigned char result;
    __asm__ __volatile__("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

// --- Запис байта в порт ---
inline void outb(unsigned short port, unsigned char data) {
    __asm__ __volatile__("outb %0, %1" : : "a"(data), "Nd"(port));
}
inline void outw(unsigned short port, unsigned short data) {
    __asm__ __volatile__("outw %0, %1" : : "a"(data), "Nd"(port));
}
inline unsigned short inw(unsigned short port) {
    unsigned short result;
    __asm__ __volatile__("inw %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

void ata_write_sector(unsigned int lba, unsigned char* buffer) {
    while (inb(ATA_STATUS) & 0x80) { } // Чекаємо звільнення диска

    outb(ATA_DEVICE, 0xE0 | ((lba >> 24) & 0x0F));
    outb(ATA_FEATURES, 0x00);
    outb(ATA_SECTOR_COUNT, 1);
    outb(ATA_LBA_LOW, (unsigned char)lba);
    outb(ATA_LBA_MID, (unsigned char)(lba >> 8));
    outb(ATA_LBA_HIGH, (unsigned char)(lba >> 16));
    outb(ATA_COMMAND, ATA_CMD_WRITE_PIO); // Команда запису

    while (!(inb(ATA_STATUS) & 0x08)) { } // Чекаємо готовності буфера (DRQ)

    // Передаємо 256 слів (512 байт) на диск
    unsigned short* ptr = (unsigned short*)buffer;
    for (int i = 0; i < 256; i++) {
        outw(ATA_DATA, ptr[i]);
    }

    // --- Апаратна затримка 400ns (4 читки статус-порту), щоб диск підняв прапор BSY ---
    inb(0x1F7);
    inb(0x1F7);
    inb(0x1F7);
    inb(0x1F7);

    // Чекаємо завершення реального запису диском на носій (поки BSY не стане 0)
    while (inb(ATA_STATUS) & 0x80) { }
}
// Функція читання одного секта (512 байт) за LBA адресою
void ata_read_sector(unsigned int lba, unsigned char* buffer) {
    // 1. Чекаємо, поки диск зайнятий (поки біт BSY (7) не стане 0)
    while (inb(ATA_STATUS) & 0x80) {
        // Крутимося в циклі очікування (Polling)
    }

    // 2. Налаштовуємо параметри запиту
    outb(ATA_DEVICE, 0xE0 | ((lba >> 24) & 0x0F)); // Вибираємо Master-диск + 4 біти LBA
    outb(ATA_FEATURES, 0x00);
    outb(ATA_SECTOR_COUNT, 1);                     // Читаємо рівно 1 сектор
    outb(ATA_LBA_LOW, (unsigned char)lba);         // Молодші 8 біт LBA
    outb(ATA_LBA_MID, (unsigned char)(lba >> 8));  // Середні 8 біт LBA
    outb(ATA_LBA_HIGH, (unsigned char)(lba >> 16));// Старші 8 біт LBA

    // 3. Надсилаємо команду читання
    outb(ATA_COMMAND, ATA_CMD_READ_PIO);

    // 4. Чекаємо, поки диск підготує дані (біт DRQ (3) має стати 1)
    while (!(inb(ATA_STATUS) & 0x08)) {
        // Очікування готовності буфера диска
    }

    // 5. Читаємо 256 слів (512 байт) із порту даних у наш буфер
    unsigned short* ptr = (unsigned short*)buffer;
    for (int i = 0; i < 256; i++) {
        ptr[i] = inw(ATA_DATA);
    }
}
unsigned int tots() {
    // 1. Чекаємо, поки диск звільниться
    while (inb(ATA_STATUS) & 0x80) { }

    // 2. Вибираємо диск (Master: 0xA0)
    outb(ATA_DEVICE, 0xA0);
    
    // Очищаємо інші регістри перед командою (дехто вимагає нулі)
    outb(ATA_SECTOR_COUNT, 0);
    outb(ATA_LBA_LOW, 0);
    outb(ATA_LBA_MID, 0);
    outb(ATA_LBA_HIGH, 0);

    // 3. Надсилаємо команду IDENTIFY
    outb(ATA_COMMAND, ATA_CMD_IDENTIFY);

    // 4. Перевіряємо, чи є такий диск взагалі (якщо статус 0, диска немає)
    if (inb(ATA_STATUS) == 0) {
        return 0; 
    }

    // 5. Чекаємо, поки диск підготує дані (DRQ стає 1)
    while (1) {
        unsigned char status = inb(ATA_STATUS);
        if (status & 0x01) { // Біт ERR (помилка)
            return 0;
        }
        if (!(status & 0x80) && (status & 0x08)) { // BSY = 0, DRQ = 1
            break;
        }
    }

    // 6. Читаємо 256 слів (512 байт) буфера ідентифікації
    unsigned short identify_buffer[256];
    for (int i = 0; i < 256; i++) {
        identify_buffer[i] = inw(ATA_DATA);
    }

    // 7. Кількість секторів (LBA28) записана у словах 60 та 61
    unsigned int total_sectors = ((unsigned int)identify_buffer[61] << 16) | identify_buffer[60];
    
    return total_sectors;
}
// Читає значення 2 бітів (0..3) починаючи з біта bit_pos у секторі lba
// Повертає стан 1 біта для сектора `target_sector`:
// true  -> біт == 1
// false -> біт == 0
// Читає 1 біт для сектора `target_sector` з бітової карти, що починається з `bitmap_start_lba` (за замовчуванням сектор 18).
// Повертає true, якщо біт == 1, і false, якщо біт == 0.
bool read_sector_bit(uint32_t target_sector, uint32_t bitmap_start_lba = 18) {
    uint8_t buf[512];

    uint32_t lba = bitmap_start_lba + (target_sector / 4096);
    uint32_t bit_in_sector = target_sector % 4096;
    uint32_t byte_idx = bit_in_sector / 8;
    uint8_t mask = static_cast<uint8_t>(1u << (bit_in_sector & 0x7u));

    ata_read_sector(lba, buf);
    return (buf[byte_idx] & mask) != 0;
}

// Записує 1 біт (`bit_val`: true -> 1, false -> 0) для сектора `target_sector`
// у бітову карту, що починається з `bitmap_start_lba` (за замовчуванням сектор 18).
void write_sector_bit(uint32_t target_sector, bool bit_val, uint32_t bitmap_start_lba = 18) {
    uint8_t buf[512];

    uint32_t lba = bitmap_start_lba + (target_sector / 4096);
    uint32_t bit_in_sector = target_sector % 4096;
    uint32_t byte_idx = bit_in_sector / 8;
    uint8_t mask = static_cast<uint8_t>(1u << (bit_in_sector & 0x7u));

    ata_read_sector(lba, buf);

    if (bit_val) {
        buf[byte_idx] |= mask;
    } else {
        buf[byte_idx] &= static_cast<uint8_t>(~mask);
    }

    ata_write_sector(lba, buf);
}
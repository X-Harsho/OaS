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
unsigned char r2b(unsigned int lba, unsigned int bit_pos) {
    unsigned char buf[512];
    unsigned char val = 0;

    for (int i = 0; i < 2; i++) {
        unsigned int cur_bit = bit_pos + i;
        unsigned int sec = lba + (cur_bit / 4096);
        unsigned int sec_bit = cur_bit % 4096;
        unsigned int byte_idx = sec_bit / 8;
        unsigned int bit_idx = sec_bit % 8;

        ata_read_sector(sec, buf);
        unsigned char bit = (buf[byte_idx] >> bit_idx) & 0x01;
        val |= (bit << i);
    }

    return val; // повертає число від 0 до 3
}

// Записує значення val (0..3) у 2 біти починаючи з біта bit_pos у секторі lba
void w2b(unsigned int lba, unsigned int bit_pos, unsigned char val) {
    unsigned char buf[512];

    for (int i = 0; i < 2; i++) {
        unsigned int cur_bit = bit_pos + i;
        unsigned int sec = lba + (cur_bit / 4096);
        unsigned int sec_bit = cur_bit % 4096;
        unsigned int byte_idx = sec_bit / 8;
        unsigned int bit_idx = sec_bit % 8;
        unsigned char bit = (val >> i) & 0x01;

        ata_read_sector(sec, buf);
        buf[byte_idx] &= ~(1U << bit_idx); // очищаємо цільовий біт
        buf[byte_idx] |= (bit << bit_idx);  // записуємо новий біт (0 або 1)
        ata_write_sector(sec, buf);
    }
}
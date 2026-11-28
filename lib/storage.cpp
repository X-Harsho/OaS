#include "storage.h"

// --- Низкорівневі порт-інструкції ---
inline unsigned char inb(unsigned short port) {
    unsigned char result;
    __asm__ __volatile__("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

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

// --- ATA порти та команди ---
#define ATA_DATA         0x1F0
#define ATA_FEATURES     0x1F1
#define ATA_SECTOR_COUNT 0x1F2
#define ATA_LBA_LOW      0x1F3
#define ATA_LBA_MID      0x1F4
#define ATA_LBA_HIGH     0x1F5
#define ATA_DEVICE       0x1F6
#define ATA_COMMAND      0x1F7
#define ATA_STATUS       0x1F7

#define ATA_CMD_READ_PIO  0x20
#define ATA_CMD_WRITE_PIO 0x30

// --- Драйвер диска ---
void ata_write_sector(unsigned int lba, unsigned char* buffer) {
    while (inb(ATA_STATUS) & 0x80) { }

    outb(ATA_DEVICE, 0xE0 | ((lba >> 24) & 0x0F));
    outb(ATA_FEATURES, 0x00);
    outb(ATA_SECTOR_COUNT, 1);
    outb(ATA_LBA_LOW, (unsigned char)lba);
    outb(ATA_LBA_MID, (unsigned char)(lba >> 8));
    outb(ATA_LBA_HIGH, (unsigned char)(lba >> 16));
    outb(ATA_COMMAND, ATA_CMD_WRITE_PIO);

    while (!(inb(ATA_STATUS) & 0x08)) { }

    unsigned short* ptr = (unsigned short*)buffer;
    for (int i = 0; i < 256; i++) {
        outw(ATA_DATA, ptr[i]);
    }

    inb(0x1F7); inb(0x1F7); inb(0x1F7); inb(0x1F7);
    while (inb(ATA_STATUS) & 0x80) { }
}

void ata_read_sector(unsigned int lba, unsigned char* buffer) {
    while (inb(ATA_STATUS) & 0x80) { }

    outb(ATA_DEVICE, 0xE0 | ((lba >> 24) & 0x0F));
    outb(ATA_FEATURES, 0x00);
    outb(ATA_SECTOR_COUNT, 1);
    outb(ATA_LBA_LOW, (unsigned char)lba);
    outb(ATA_LBA_MID, (unsigned char)(lba >> 8));
    outb(ATA_LBA_HIGH, (unsigned char)(lba >> 16));
    outb(ATA_COMMAND, ATA_CMD_READ_PIO);

    while (!(inb(ATA_STATUS) & 0x08)) { }

    unsigned short* ptr = (unsigned short*)buffer;
    for (int i = 0; i < 256; i++) {
        ptr[i] = inw(ATA_DATA);
    }
}

// --- Публічні функції для ядра ---
void init_storage() {
    // Тут можна зробити ініціалізацію чи перевірку диска при старту
}

void write_char_to_sector(unsigned int lba, char c) {
    unsigned char sector[512];
    ata_read_sector(lba, sector);
    sector[0] = c;
    ata_write_sector(lba, sector);
}

char read_char_from_sector(unsigned int lba) {
    unsigned char sector[512];
    ata_read_sector(lba, sector);
    return sector[0];
}

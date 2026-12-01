#pragma once
using uint8_t  = unsigned char;
using uint32_t = unsigned int;
using size_t   = unsigned long long;
inline unsigned char inb(unsigned short port) ;
inline unsigned short inw(unsigned short port) ;
inline void outb(unsigned short port, unsigned char data) ;
inline void outw(unsigned short port, unsigned short data) ;
void ata_write_sector(unsigned int lba, unsigned char* buffer);
void ata_read_sector(unsigned int lba, unsigned char* buffer);
unsigned int tots();
void write_sector_bit(uint32_t target_sector, bool bit_val, uint32_t bitmap_start_lba = 18) ;
bool read_sector_bit(uint32_t target_sector, uint32_t bitmap_start_lba);
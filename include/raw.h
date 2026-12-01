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
bool read_bit_in_sector(uint32_t sector, uint32_t bit) ;
void write_bit_in_sector(uint32_t sector, uint32_t bit, bool val) ;
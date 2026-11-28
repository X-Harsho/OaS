#pragma once
inline unsigned char inb(unsigned short port) ;
inline unsigned short inw(unsigned short port) ;
inline void outb(unsigned short port, unsigned char data) ;
inline void outw(unsigned short port, unsigned short data) ;
void ata_write_sector(unsigned int lba, unsigned char* buffer);
void ata_read_sector(unsigned int lba, unsigned char* buffer);
unsigned int tots();
unsigned char r2b(unsigned int lba, unsigned int bit_pos);
void w2b(unsigned int lba, unsigned int bit_pos, unsigned char val);

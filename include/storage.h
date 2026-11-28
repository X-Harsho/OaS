#ifndef STORAGE_H
#define STORAGE_H

// Оголошуємо функції, які будуть доступні в ядрі
void init_storage();
void write_char_to_sector(unsigned int lba, char c);
char read_char_from_sector(unsigned int lba);

#endif

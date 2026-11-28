#pragma once

// Це наша ВЛАСНА міні-бібліотека (аналог стандартного <string.h>,
// якого в нас немає - ми компілюємось з -ffreestanding -nostdinc,
// бо під ядром немає ОС, яка б надавала стандартну бібліотеку).
// Назва kstring.h навмисно відрізняється від string.h, щоб не було
// плутанини зі "справжнім" системним заголовком.

void* memset(void* dest, int value, unsigned int count);
void* memcpy(void* dest, const void* src, unsigned int count);
void* memmove(void* dest, const void* src, unsigned int count);

unsigned int strlen(const char* str);
int strcmp(const char* a, const char* b);

// Перетворює ціле число в рядок (заміна стандартного itoa, якого в C++ нема).
// base: 10 - десяткове, 16 - шістнадцяткове.
// Повертає buffer (щоб можна було одразу передати результат далі).
char* itoa(int value, char* buffer, int base);

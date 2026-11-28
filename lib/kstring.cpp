#include "kstring.h"

void* memset(void* dest, int value, unsigned int count)
{
    unsigned char* d = (unsigned char*)dest;

    for (unsigned int i = 0; i < count; i++)
    {
        d[i] = (unsigned char)value;
    }

    return dest;
}

void* memcpy(void* dest, const void* src, unsigned int count)
{
    unsigned char* d = (unsigned char*)dest;
    const unsigned char* s = (const unsigned char*)src;

    for (unsigned int i = 0; i < count; i++)
    {
        d[i] = s[i];
    }

    return dest;
}

void* memmove(void* dest, const void* src, unsigned int count)
{
    unsigned char* d = (unsigned char*)dest;
    const unsigned char* s = (const unsigned char*)src;

    // На відміну від memcpy, memmove має коректно працювати навіть
    // якщо джерело й адресат перекриваються. Якщо dest лежить ПІСЛЯ
    // src в пам'яті - копіюємо ЗЗАДУ НАПЕРЕД, інакше ми затремо
    // байти src ще до того, як встигнемо їх прочитати.
    if (d < s)
    {
        for (unsigned int i = 0; i < count; i++)
        {
            d[i] = s[i];
        }
    }
    else
    {
        for (unsigned int i = count; i > 0; i--)
        {
            d[i - 1] = s[i - 1];
        }
    }

    return dest;
}

unsigned int strlen(const char* str)
{
    unsigned int len = 0;

    while (str[len] != '\0')
    {
        len++;
    }

    return len;
}

int strcmp(const char* a, const char* b)
{
    while (*a && (*a == *b))
    {
        a++;
        b++;
    }

    return (unsigned char)*a - (unsigned char)*b;
}

char* itoa(int value, char* buffer, int base)
{
    char* ptr = buffer;
    char* start = buffer;
    bool negative = false;

    if (value == 0)
    {
        buffer[0] = '0';
        buffer[1] = '\0';
        return buffer;
    }

    if (value < 0 && base == 10)
    {
        negative = true;
        value = -value;
    }

    // Цифри виходять у зворотному порядку (спочатку - молодший розряд),
    // тому спершу пишемо як є, а наприкінці розвертаємо рядок.
    while (value != 0)
    {
        int digit = value % base;
        *ptr++ = (digit < 10) ? ('0' + digit) : ('a' + digit - 10);
        value /= base;
    }

    if (negative)
    {
        *ptr++ = '-';
    }

    *ptr = '\0';
    ptr--;

    while (start < ptr)
    {
        char tmp = *start;
        *start = *ptr;
        *ptr = tmp;
        start++;
        ptr--;
    }

    return buffer;
}

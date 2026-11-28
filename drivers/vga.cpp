#include "vga.h"

namespace vga
{
    static volatile unsigned short* const video = (volatile unsigned short*)0xB8000;

    static inline void outb(unsigned short port, unsigned char val)
    {
        asm volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
    }

    void hide_hardware_cursor()
    {
        // Ховаємо мигаючий текстовий курсор (залишок з реального режиму)
        outb(0x3D4, 0x0A);
        outb(0x3D5, 0x20);
    }

    void clear_screen(unsigned char color)
    {
        unsigned short blank = (color << 8) | ' ';

        for (int i = 0; i < WIDTH * HEIGHT; i++)
        {
            video[i] = blank;
        }
    }

    void put_at(int col, int row, unsigned char ch, unsigned char color)
    {
        video[row * WIDTH + col] = (color << 8) | ch;
    }

    unsigned short get_at(int col, int row)
    {
        return video[row * WIDTH + col];
    }

    void set_raw_at(int col, int row, unsigned short value)
    {
        video[row * WIDTH + col] = value;
    }

    void print_at(int col, int row, const char* text, unsigned char color)
    {
        for (int i = 0; text[i] != '\0'; i++)
        {
            put_at(col + i, row, text[i], color);
        }
    }
}

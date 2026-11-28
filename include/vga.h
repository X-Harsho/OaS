#pragma once

namespace vga
{
    const int WIDTH = 80;
    const int HEIGHT = 25;

    void hide_hardware_cursor();
    void clear_screen(unsigned char color);

    void put_at(int col, int row, unsigned char ch, unsigned char color);
    unsigned short get_at(int col, int row);
    void set_raw_at(int col, int row, unsigned short value);
    void print_at(int col, int row, const char* text, unsigned char color);
}

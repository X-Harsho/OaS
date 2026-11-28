#include "print.h"
#include "vga.h"
void print(const char* string, int x, int y){
    vga::print_at(x, y, (char*)string, 0x17);
}
void print(char symbol, int x, int y){
    char text[2] = { symbol, '\0' };
    print(text, x, y);
}
void print(char string, int x, int y,char col){
    vga::print_at(x, y, (char*)string, col);
}
void print(char* string, int x, int y,char col){
    vga::print_at(x, y, (char*)string, col);
}
void print(const char* string, int x, int y, char col){
    vga::print_at(x, y, (char*)string, col);
}
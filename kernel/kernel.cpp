#include "vga.h"
#include "convert.h"
#include "raw.h"
#include "fs.h"
#include "print.h"
#include "acpi.h"
#define ATA_DATA         0x1F0
#define ATA_FEATURES     0x1F1
#define ATA_SECTOR_COUNT 0x1F2
#define ATA_LBA_LOW      0x1F3
#define ATA_LBA_MID      0x1F4
#define ATA_LBA_HIGH     0x1F5
#define ATA_DEVICE       0x1F6
#define ATA_COMMAND      0x1F7
#define ATA_STATUS       0x1F7
#define ATA_CMD_IDENTIFY 0xEC
    int x=0;
    int cur=0;
    char text[1500];
    int y=3;
char readm(int x, int y) {
    // Вказуємо на початок буфера відеопам'яті VGA
    // volatile потрібен, щоб компілятор не оптимізував читання і не кешував його
    volatile unsigned char* video_memory = (unsigned char*) 0xB8000;

    // Обчислюємо зміщення: кожен рядок має 80 символів, кожна клітинка займає 2 байти
    int offset = (y * 80 + x) * 2;

    // Читаємо і повертаємо перший байт (сам символ)
    return video_memory[offset];
}

// --- Допоміжна функція для перетворення байта у шістнадцятковий рядок ---
void byte_to_hex(unsigned char byte, char* buffer) {
    const char* hex_chars = "0123456789ABCDEF";
    buffer[0] = '0';
    buffer[1] = 'x';
    buffer[2] = hex_chars[(byte >> 4) & 0x0F];
    buffer[3] = hex_chars[byte & 0x0F];
    buffer[4] = '\0';
}

/*bool check_long_mode() {
    unsigned int eax, edx;
    unsigned int ecx = 0xC0000080; // Адреса EFER MSR

    // Читаємо MSR за допомогою асемблерної вставки
    __asm__ __volatile__("rdmsr" : "=a"(eax), "=d"(edx) : "c"(ecx));

    // Біт 10 (LMA - Long Mode Active) у регістрі EFER
    return (eax & (1 << 10)) != 0;
}*/
bool kstrcmp(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i]) return false;
        ++i;
    }
    return a[i] == b[i];
}
void run_command(const char* input) {
    if (input[0] == '\0') {
        return;
    }

    if (kstrcmp(input, "help")) {
        print("Commands: help, clear, install", x, y-1);
    } else if (kstrcmp(input, "clear")) {
        print(" ",cur+1,y);
        for(int i=0;i<cur;i++){
        text[i]='\0';
        }
          x=0;
          cur=0;
          y=3;
          vga::print_at(x, y, " ", 0x71);
        for (int i = 0; i < 1500; i++) {
            print(" ", i, y);
        }
    } 
    else if (kstrcmp(input, "install")) {
        install();
        print("install completed", x, y-1);
    }
else if (kstrcmp(input, "shutdown")) {
    if (!acpi::shutdown()) {
        print("ACPI S5 AML parser not yet enabled", x, y - 1);
    }
}
     else {
        print("Unknown command", x, y-1);
    }
}

extern "C" __attribute__((section(".entry"))) void kernel_main()
{
    vga::hide_hardware_cursor();
    vga::clear_screen(0x17);
    bool acpi_ok = acpi::init();
    superblock();
    vga::print_at(0, 0, "OaS kernel started!", 0x17);
    vga::print_at(0, 1, "Press any key (scancode will show):", 0x17);
    //func
    bool shift_pressed = false;
    vga::print_at(cur, y, " ", 0x71);

    // Буфер для текстового представлення числа
    char sectors_str[15];
    itos(tots(), sectors_str);

    // Виводимо на екран
    print("Total sectors: ", 0, 2);
    print(sectors_str, 16, 2);
    for(int i = 0;i<1500;i++){
        text[i]='\0';
    }
    while (true)
    {
        // Перевіряємо статус-порт (0x64): чи є готові дані від клавіатури?
        // Біт 0 (0x01) дорівнює 1, якщо буфер не порожній
        if (inb(0x64) & 0x01) {
            unsigned char scancode = inb(0x60);

            vga::print_at(cur, y, " ", 0x71);
            char hex_str[5];
            for(int i=0;i<5;i++){
            hex_str[i]='\0';
            }
            byte_to_hex(scancode, hex_str); // Перетворюємо у шістнадцятковий рядок
            if (scancode!=0x9C||scancode!=0x1C) {
              print(hex_str, 36, 1);
            }
            
            // Якщо текст доходить до кінця екрана, оновлюємо екран
            
            // PS/2 Set 1 scancode table: US English keyboard
const char scancode_table[128] = {
        0,   27,  '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', '\t',
        'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 0,   'a', 's',
        'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0,   '\\','z', 'x', 'c', 'v',
        'b', 'n', 'm', ',', '.', '/', 0,   '*', 0,   ' ', 0,   0,   0,   0,   0,   0,
        0,   0,   0,   0,   0,   0,   0,   '7', '8', '9', '-', '4', '5', '6', '+', '1',
        '2', '3', '0', '.', 0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
        // ... решта до 128 заповнені нулями
    };
    const char s_scancode_table[128] = {
        0,  27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
        '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
        0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
        0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0
    };
          if(scancode==0x0E){
            text[cur]='\0';
           x-=1;
          cur-=1;
         print(" ",cur+1,y);
          vga::print_at(cur, y, " ", 0x71);
              }
         
    else if (scancode==0x1D) {
    }
            else if (scancode==0x1C){
              x=0;
              print(" ",cur,y);
              y+=2;
              run_command(text);
               for(int i=0;i<cur;i++){
                   text[i]='\0';
               }
                cur=0;
                print(" ",cur,y);
                }
            

            else if (scancode==0x01) {
            for(int i = 0;i<1500;i++){
            print(" ",i,y);
            }
            }
              else{
            if (scancode == 0x2A) {
                shift_pressed = true;
    
                }

                if (scancode == 0xAA || scancode == 0xB6) {
                  shift_pressed = false;
    
                }        
                if (scancode <= 128){
                
                if (scancode_table[scancode] != 0) {
               vga::print_at(cur+1, y, " ", 0x71);
               
                }
               if (shift_pressed) {
                   print(s_scancode_table[scancode],x,y);
                   text[cur]=s_scancode_table[scancode];
               } 
               else {
               print(scancode_table[scancode],x,y);
               text[cur]=scancode_table[scancode];
               }
               if (scancode_table[scancode] != 0) {
                x+=1;
               cur+=1;
               }
             }
            }
          }
        }
    }
    
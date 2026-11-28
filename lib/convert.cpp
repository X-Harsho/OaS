#include "convert.h"

unsigned int stoi(const char* str) {
    unsigned int result = 0;
    
    // Проходимо по кожному символу рядка, поки це цифра
    while (*str >= '0' && *str <= '9') {
        result = result * 10 + (*str - '0');
        str++;
    }
    
    return result;
}


void itos(unsigned int n, char* buffer) {
    if (n == 0) {
        buffer[0] = '0';
        buffer[1] = '\0';
        return;
    }

    int i = 0;
    // Витягуємо цифри з кінця
    while (n > 0) {
        buffer[i++] = (n % 10) + '0';
        n /= 10;
    }
    buffer[i] = '\0'; // Закінчення рядка

    // Оскільки цифри записані задом наперед, розгортаємо рядок
    int start = 0;
    int end = i - 1;
    while (start < end) {
        char temp = buffer[start];
        buffer[start] = buffer[end];
        buffer[end] = temp;
        start++;
        end--;
    }
}

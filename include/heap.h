#pragma once
#include <stdint.h>
#include <stddef.h>


constexpr size_t HEAP_SIZE = 64 * 1024; // 64 КБ для старту
constexpr size_t ALIGNMENT = 8;

struct BlockHeader {
    size_t size;
    bool free;
    BlockHeader* next;
};
size_t align_up(size_t n);
void* kmalloc(size_t size);
void kfree(void* ptr);
void* krealloc(void* ptr, size_t new_size);
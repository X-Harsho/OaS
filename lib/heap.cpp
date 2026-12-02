#include <stdint.h>
#include <stddef.h>

namespace {

constexpr size_t HEAP_SIZE = 64 * 1024; // 64 КБ для старту
constexpr size_t ALIGNMENT = 8;

struct BlockHeader {
    size_t size;
    bool free;
    BlockHeader* next;
};

// У .bss — не займає стек ядра
uint8_t heap_area[HEAP_SIZE];
BlockHeader* heap_head = nullptr;
bool heap_initialized = false;

size_t align_up(size_t n) {
    return (n + (ALIGNMENT - 1)) & ~(ALIGNMENT - 1);
}

void heap_init() {
    if (heap_initialized) return;

    heap_head = reinterpret_cast<BlockHeader*>(heap_area);
    heap_head->size = HEAP_SIZE - sizeof(BlockHeader);
    heap_head->free = true;
    heap_head->next = nullptr;
    heap_initialized = true;
}

// Зливаємо сусідні вільні блоки, щоб зменшити фрагментацію
void coalesce() {
    BlockHeader* curr = heap_head;
    while (curr && curr->next) {
        if (curr->free && curr->next->free) {
            curr->size += sizeof(BlockHeader) + curr->next->size;
            curr->next = curr->next->next;
        } else {
            curr = curr->next;
        }
    }
}

void kmemcpy(void* dst, const void* src, size_t n) {
    uint8_t* d = static_cast<uint8_t*>(dst);
    const uint8_t* s = static_cast<const uint8_t*>(src);
    for (size_t i = 0; i < n; ++i) {
        d[i] = s[i];
    }
}

} // namespace

void* kmalloc(size_t size) {
    if (size == 0) return nullptr;
    heap_init();

    size_t req = align_up(size);
    BlockHeader* curr = heap_head;

    while (curr) {
        if (curr->free && curr->size >= req) {
            // Якщо залишок достатній для нового заголовка + мінімум 8 байт — ділимо блок
            if (curr->size >= req + sizeof(BlockHeader) + ALIGNMENT) {
                uint8_t* split_addr = reinterpret_cast<uint8_t*>(curr) + sizeof(BlockHeader) + req;
                BlockHeader* next_block = reinterpret_cast<BlockHeader*>(split_addr);

                next_block->size = curr->size - req - sizeof(BlockHeader);
                next_block->free = true;
                next_block->next = curr->next;

                curr->size = req;
                curr->next = next_block;
            }

            curr->free = false;
            return reinterpret_cast<uint8_t*>(curr) + sizeof(BlockHeader);
        }
        curr = curr->next;
    }

    return nullptr; // Не вистачило пам'яті в кучі
}

void kfree(void* ptr) {
    if (!ptr) return;

    uint8_t* raw = static_cast<uint8_t*>(ptr);
    BlockHeader* block = reinterpret_cast<BlockHeader*>(raw - sizeof(BlockHeader));
    block->free = true;

    coalesce();
}

void* krealloc(void* ptr, size_t new_size) {
    if (!ptr) return kmalloc(new_size);
    if (new_size == 0) {
        kfree(ptr);
        return nullptr;
    }

    uint8_t* raw = static_cast<uint8_t*>(ptr);
    BlockHeader* block = reinterpret_cast<BlockHeader*>(raw - sizeof(BlockHeader));

    if (block->size >= new_size) {
        return ptr; // Вже влазить у поточний блок
    }

    void* new_ptr = kmalloc(new_size);
    if (!new_ptr) return nullptr;

    kmemcpy(new_ptr, ptr, block->size);
    kfree(ptr);
    return new_ptr;
}
#include "alloc.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>  // memmove, memset
#include <sanitizer/asan_interface.h>

void* salloc(size_t size) __attribute__((malloc, alloc_size(1)));
void* salloc(size_t size) {
    if (size == 0) { 
        return NULL;
    }
    uintptr_t accepted_block = get_block(size);
    if (accepted_block == 0) {
        return NULL;
    }
    return (void*)accepted_block;
}

void* sfree(void* block) {
    if (block == NULL) return NULL;
    table_delete((uintptr_t)block);
    return NULL; 
}

static size_t min(size_t a, size_t b) {
    return a < b ? a : b; 
} 

void* ralloc(void* old_block, size_t new_size) {
    if (new_size == 0 || table_find((uintptr_t)old_block) == NULL) {
        return NULL;
    }
    void* new_block = salloc(new_size);
    if (new_block == NULL) {
        return NULL; 
    }

    // Копируем содержимое старого блока в новый (сохраняем данные)
    size_t old_size = get_block_size((uintptr_t)old_block); 
    ASAN_UNPOISON_MEMORY_REGION(old_block, old_size); 

    memmove(new_block, old_block, min(new_size, old_size));
    sfree(old_block);
    return new_block;
}

// Выделение и заполнение нулями (calloc-аналог)
void* zalloc(size_t n, size_t size) {
    if (n == 0 || size == 0) {
        return NULL;
    }
    void* block = salloc(n * size);
    if (block == NULL) {
        return NULL;
    }
    memset(block, 0, n * size);
    return block;
}

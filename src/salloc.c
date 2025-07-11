#include <stdint.h>
#include <stdio.h>
#include <string.h>  // memmove, memset

#include "alloc.h"

// Выделение памяти, возвращает указатель или NULL
void* salloc(size_t size) __attribute__((malloc, alloc_size(1)));
void* salloc(size_t size) {
    if (size == 0) { // нулевой размер — возврат NULL
        return NULL;
    }
    uintptr_t accepted_block = get_block(size);
    if (accepted_block == 0) { // не удалось выделить
        return NULL;
    }
    return (void*)accepted_block;
}

// Освобождение памяти, void возврат — free так обычно и делают
void* sfree(void* block) {
    if (block == NULL) return NULL; // безопасно вызывать с NULL
    table_delete((uintptr_t)block);
    return NULL; 
}

// Реаллоцирование — меняет размер блока
void* ralloc(void* old_block, size_t new_size) {
    if (new_size == 0 || table_find((uintptr_t)old_block) == NULL) {
        return NULL;
    }
    void* new_block = salloc(new_size);
    if (new_block == NULL) {
        return NULL; // не удалось выделить
    }
    // Копируем содержимое старого блока в новый (сохраняем данные)
    memmove(new_block, old_block, get_block_size((uintptr_t)old_block));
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

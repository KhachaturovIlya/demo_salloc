#include <stdint.h>
#include <stdio.h>

#include "alloc.h"

void* salloc(size_t size) __attribute__((malloc, alloc_size(1))) {
    if (size < 0) { // проверка на верность данных
        return NULL;
    }
    uintptr_t accepted_block = table_init(size);
    if (accepted_block == 0) {
        return NULL;
    }
    return (void*)accepted_block;
}

void* sfree(void* block) __attribute__((malloc(free))) {
    table_delete(block);
    return NULL;
}

void* ralloc(void* old_block, size_t new_size) __attribute__((access(read_only, 1))) {
    if (new_size <= 0) || (table_find(old_block) == NULL) {    // search_block - функция для проверки существования этой ссылки
        return NULL;                                             // в таблицы. возвращает NULL при отсутвии такового, иначе 1
    }
    void* new_block = salloc(new_size);
    memmove(new_block, old_block, size_check_block(old_block));       // size_check_block - функция, возращающая размер блока
    sfree(old_block);
    return new_block;
}

void* zalloc(size_t n, size_t size) {
    if (size <= 0) || (n <= 0) { // проверка на верность данных
        return NULL;
    }
    void* block = salloc(size*n);
    memset(block, 0, 1);
    return block;
}


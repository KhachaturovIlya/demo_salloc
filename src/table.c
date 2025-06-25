#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h> 

// Хеш-функция для вычисления индекса в таблице
static inline size_t ptr_hash(void* ptr, size_t capacity) {
    size_t key = (size_t)ptr;
    key ^= (key >> 33);  // Применение побитового сдвига и XOR
    key *= 0xff51afd7ed558ccdULL;  // Умножение на константу
    key ^= (key >> 33);
    key *= 0xc4ceb9fe1a85ec53ULL;
    key ^= (key >> 33);
    return key % capacity;  // Возвращаем индекс в пределах ёмкости таблицы
}

// Функция инициализации таблицы блоков
Block_table* init_table(size_t size) {
    size_t page_size = sysconf(_SC_PAGESIZE);  // Получаем размер страницы
    if (page_size == -1) { return NULL; }  // Ошибка получения размера страницы
    
    // Выделяем память для таблицы с использованием mmap
    Block_table* block_table = mmap( 
        NULL, 
        page_size, 
        PROT_READ | PROT_WRITE, 
        MAP_ANONYMOUS | MAP_PRIVATE, 
        -1, 
        0
    ); 
    if (block_table == MAP_FAILED) {
        // Если mmap не удался, возвращаем NULL
        return NULL; 
    } 

    // Устанавливаем таблицу блоков сразу после структуры Block_table
    block_table->table = (Block_table_line*)((char*)block_table + sizeof(Block_table));  
    block_table->size = 0;  // Инициализация размера таблицы
    block_table->capacity = (page_size - sizeof(Block_table)) / sizeof(Block_table_line);  // Вместимость таблицы

    // Инициализация всех блоков как свободных
    for (size_t i = 0; i < block_table->capacity; i++) {
        block_table->table[i].busy = FREE;  // Устанавливаем статус всех блоков в "свободный"
    } 

    return block_table;  // Возвращаем указатель на инициализированную таблицу
}

Block_table* upsize_table(Block_table* block_table) {
    if (block_table == NULL) { return NULL; }
    size_t page_size = sysconf(_SC_PAGESIZE);  // Получаем размер страницы
    if (page_size == -1) { return NULL; }  // Ошибка получения размера страницы
    
    Block_table* block_table_new = mmap( 
        NULL, 
        block_table->capacity * sizeof(Block_table_line) * 2 + sizeof(Block_table), 
        PROT_READ | PROT_WRITE,
        MAP_ANONYMOUS | MAP_PRIVATE, 
        -1, 
        0 
    ); 
    if (block_table_new == MAP_FAILED) { return NULL; }
    
    block_table_new->table = (Block_table_line*)((char*)block_table_new + sizeof(Block_table)); 
    block_table_new->size = 0; 
    block_table_new->capacity = block_table->capacity * 2; 

    for (size_t i = 0; i < block_table_new->capacity; i++) {
        block_table_new->table[i].busy = FREE; 
    } 

    for (size_t i = 0; i < block_table->capacity; i++) {
        Block_table_line* now_line = block_table->table + i;
        if (now_line->busy != FREE) { continue; } 
        table_insert(block_table_new, now_line->ptr_key, now_line->block_size, now_line->block_index); 
    } 

    munmap(block_table, ((block_table->capacity * sizeof(Block_table_line) + sizeof(Block_table)) / page_size + 1) * page_size); 
    return block_table_new; 
}

void free_table(Block_table* block_table) {
    if (block_table == NULL) { return ; }
    size_t page_size = sysconf(_SC_PAGESIZE);  // Получаем размер страницы
    if (page_size == -1) { return ; }  // Ошибка получения размера страницы
 
    munmap(block_table, ((block_table->capacity*sizeof(Block_table_line) + sizeof(Block_table)) / page_size + 1) * page_size); 
}    

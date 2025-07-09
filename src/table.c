#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h> 

static inline size_t ptr_hash1(uintptr_t ptr) {
    size_t key = (size_t)ptr;
    key ^= (key >> 33);  // Применение побитового сдвига и XOR
    key *= 0xff51afd7ed558ccdULL;  // Умножение на константу
    key ^= (key >> 33);
    key *= 0xc4ceb9fe1a85ec53ULL;
    key ^= (key >> 33);
    return key;
}

static inline size_t ptr_hash2(size_t key, size_t capacity) {
    size_t R = capacity - 2; 
    size_t step = R - (key % R);
    if (step == 0) step = 1; 
    return step;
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
        if (now_line->busy == FREE) { continue; }
        table_insert(block_table_new, now_line->ptr_key, now_line->chunk); 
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

void table_insert(Block_table **block_table_ptr, uintptr_t ptr_key, Chunk *chunk) {
    if (*block_table_ptr == NULL) { return; }

    if ((*block_table_ptr)->size >= (*block_table_ptr)->capacity * 0.7){
        Block_table *new_block_table = upsize_table(*block_table_ptr);
        if (new_block_table == NULL) { return; }
        *block_table_ptr = new_block_table;
    }
    
    size_t key = ptr_hash1(ptr_key);
    size_t hash1 = key % (*block_table_ptr)->capacity;
    size_t hash2 = ptr_hash2(key, (*block_table_ptr)->capacity);

    size_t index_table = hash1;
    size_t i = 0;

    while ((*block_table_ptr)->table[index_table].busy == BUSY) {
        i++;
        index_table = (hash1 + i * hash2) % (*block_table_ptr)->capacity;
    }

    Block_table_line* new_line = &(*block_table_ptr)->table[index_table];
    new_line->ptr_key = ptr_key;
    new_line->chunk = chunk;
    new_line->busy = BUSY;

    (*block_table_ptr)->size++;
}

void table_delete(Block_table *block_table, uintptr_t ptr_key) {
    if (block_table == NULL) { return; }

    Block_table_line *line = table_find_line(block_table, ptr_key);
    if (!line) { return; }

    line->busy = DELETED;
    block_table->size--;
}

Chunk *table_find(Block_table *block_table, uintptr_t ptr_key) {
    if (block_table == NULL) { return NULL; } 

    Block_table_line *line = table_find_line(block_table, ptr_key);
    if (!line) { return NULL; }

    return line->chunk;
}

static Block_table_line* table_find_line(Block_table *block_table, uintptr_t ptr_key) {
    if (block_table == NULL) { return NULL; } 

    size_t key = ptr_hash1(ptr_key);
    size_t hash1 = key % block_table->capacity;
    size_t hash2 = ptr_hash2(key, block_table->capacity);

    size_t index_table = hash1;
    size_t i = 0;
    
    while (block_table->table[index_table].busy != FREE){
        if (block_table->table[index_table].busy == BUSY && block_table->table[index_table].ptr_key == ptr_key){
            return &block_table->table[index_table];
        }
        i++;
        index_table = (hash1 + i * hash2) % block_table->capacity;
    }

    return NULL;
}
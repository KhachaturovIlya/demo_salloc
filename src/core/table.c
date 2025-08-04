#include "../alloc.h"
#include "table.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <fcntl.h> 

Block_table* block_table = NULL; 

const size_t CAPACITY_SIZES[] = {
    11, 23, 47, 97, 199, 401, 809, 1601, 3203, 6421,
    12853, 25717, 51437, 102877, 205759, 411527,
    823117, 1646237, 3292489, 6584983, 13169977,
    26339969, 52679969, 105359939, 210719881,
    421439783, 842879579, 1685759167, LOCK_TABLE_MAX
};

const size_t CAPACITY_SIZES_LEN = sizeof(CAPACITY_SIZES) / sizeof(CAPACITY_SIZES[0]);

static inline size_t ptr_hash1(uintptr_t ptr) {
    size_t key = (size_t)ptr;
    key ^= (key >> 33);
    key *= 0xff51afd7ed558ccdULL;
    key ^= (key >> 33);
    key *= 0xc4ceb9fe1a85ec53ULL;
    key ^= (key >> 33);
    return key;
}

static inline size_t ptr_hash2(uintptr_t ptr, size_t capacity) {
    size_t key = (size_t)ptr;

    key ^= (key >> 33);
    key *= 0x27d4eb2f165667c5ULL;
    key ^= (key >> 33);

    size_t step = 1 + (key % (capacity - 1));
    return step;
}


__attribute__((constructor(101)))
static void start_init() {
    block_table = table_init(START_TABLE_SIZE); 
} 

Block_table* table_init(size_t size) {
    Block_table* block_table = mmap( 
        NULL, 
        size * sizeof(Block_table_line) + sizeof(Block_table),  
        PROT_READ | PROT_WRITE, 
        MAP_ANONYMOUS | MAP_PRIVATE, 
        -1, 
        0
    ); 
    if (block_table == MAP_FAILED) {
        return NULL; 
    } 

    block_table->table = (Block_table_line*)(block_table + 1);  
    block_table->size = 0;
    block_table->capacity = size;

    for (size_t i = 0; i < block_table->capacity; i++) {
        block_table->table[i].busy = FREE;
    } 

    return block_table;
}

static Block_table_line* table_find_line(uintptr_t ptr_key) {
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

static void raw_insert(Block_table* block_table, uintptr_t ptr_key, Chunk *chunk) {
    size_t key   = ptr_hash1(ptr_key);
    size_t hash1 = key % block_table->capacity;
    size_t hash2 = ptr_hash2(key, block_table->capacity);

    size_t index_table = hash1;
    size_t i = 0;

    while (block_table->table[index_table].busy == BUSY) {
        i++;
        index_table = (hash1 + i * hash2) % block_table->capacity;
    }

    Block_table_line* new_line = &block_table->table[index_table];
    new_line->ptr_key = ptr_key;
    new_line->chunk   = chunk;
    new_line->busy    = BUSY;

    block_table->size += 1;
}
 
static void upsize_table() {
    if (block_table->capacity == LOCK_TABLE_MAX) { return ; }

    size_t new_capacity = 0; 

    for (size_t i = 0; i < CAPACITY_SIZES_LEN; i++){
        if (CAPACITY_SIZES[i] > block_table->capacity) {
            new_capacity = CAPACITY_SIZES[i];
            break;
        }
    }

    Block_table* block_table_new = table_init(new_capacity); 
    if (block_table_new == NULL) { return ; }

    for (size_t i = 0; i < block_table->capacity; i++) {
        Block_table_line* now_line = block_table->table + i;
        if (now_line->busy != BUSY) { continue ; }
        raw_insert(block_table_new, now_line->ptr_key, now_line->chunk); 
    }  

    free_table(); 
    block_table = block_table_new;
}

static void downsize_table() {
    if (block_table->capacity == START_TABLE_SIZE) { return ; }

    size_t new_capacity = 0; 

    for (size_t i = 0; i < CAPACITY_SIZES_LEN; i++){
        if (CAPACITY_SIZES[CAPACITY_SIZES_LEN - 1 - i] < block_table->capacity) {
            new_capacity = CAPACITY_SIZES[CAPACITY_SIZES_LEN - 1 - i];
            break;
        }
    }

    Block_table* block_table_new = table_init(new_capacity); 
    if (block_table_new == NULL) { return ; }

    for (size_t i = 0; i < block_table->capacity; i++) {
        Block_table_line* now_line = block_table->table + i;
        if (now_line->busy != BUSY) { continue ; }
        raw_insert(block_table_new, now_line->ptr_key, now_line->chunk); 
    }  

    free_table(); 
    block_table = block_table_new;

}

__attribute__((destructor(101)))
void free_table() {
    if (block_table == NULL) { return ; }

    munmap(block_table, block_table->capacity * sizeof(Block_table_line) + sizeof(Block_table));  
}  

void table_insert(uintptr_t ptr_key, Chunk *chunk) {
    if (block_table == NULL) { return ; } 

    Block_table_line *line = table_find_line(ptr_key);
    if (line) { return; }

    if (block_table->size >= block_table->capacity * 0.7) {
        upsize_table();
        if (block_table == NULL) { return ; }
    }
    
    raw_insert(block_table, ptr_key, chunk);    
}

void table_delete(uintptr_t ptr_key) {
    if (block_table == NULL) { return ; }

    Block_table_line *line = table_find_line(ptr_key);
    if (!line) { return; }

    line->busy = DELETED;
    block_table->size--;

    if (block_table->size <= block_table->capacity * 0.3) {
        downsize_table();
        if (block_table == NULL) { return ; }
    }
}

Chunk* table_find(uintptr_t ptr_key) {
    if (block_table == NULL) { return NULL ; } 

    Block_table_line *line = table_find_line(ptr_key);
    if (!line) { return NULL; }

    return line->chunk;
}



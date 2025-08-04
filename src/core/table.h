#ifndef TABLE_H
#define TABLE_H

#include "../alloc.h"

#include <stdio.h>
#include <stddef.h>

#define START_TABLE_SIZE 11
#define LOCK_TABLE_MAX 3371518343

extern const unsigned long CAPACITY_SIZES[];
extern const size_t CAPACITY_SIZES_LEN;

typedef enum {
    FREE,           
    BUSY,
    DELETED
} Busy_type; 

typedef struct Block_table_line {
    uintptr_t ptr_key;       ///< Pointer key (usually the allocated address)
    Chunk* chunk;            ///< Pointer to the chunk that owns the block, NULL if from arena?
    Busy_type busy;          ///< Status of the block
} Block_table_line;

typedef struct Block_table {
    Block_table_line* table; ///< Pointer to the array of table entries
    size_t size;             ///< Current number of used entries
    size_t capacity;         ///< Maximum capacity before reallocation is needed
} Block_table;

extern Block_table* block_table; 

Block_table* table_init(size_t size); 
void free_table(); 
void table_insert(uintptr_t ptr_key, Chunk *chunk); 
void table_delete(uintptr_t ptr_key); 
Chunk *table_find(uintptr_t ptr_key);   

#endif

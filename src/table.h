#include "alloc.h"

#include <stddef.h>
#include <stdio.h>

extern Block_table* block_table; 

Block_table* table_init(size_t size); 
void free_table(); 
void table_insert(uintptr_t ptr_key, Chunk *chunk); 
void table_delete(uintptr_t ptr_key); 
Chunk *table_find(uintptr_t ptr_key);   

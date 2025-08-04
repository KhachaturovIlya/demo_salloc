#ifndef DUMP_H
#define DUMP_H

#include "../alloc.h"

void allocator_dump_stats();
Chunk* allocator_dump_chunk(Chunk* chunk);  
Chunk* allocator_dump_chunk_full(Chunk* chunk); 
void allocator_dump_bitmap(Chunk* chunk); 
Chunk* allocator_dump_block(uintptr_t block); 
void allocator_dump_all_chunks(); 
void allocator_dump_table(); 
void allocator_dump_stats();

#endif

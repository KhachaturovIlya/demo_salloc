#ifndef CHUNK_H
#define CHUNK_H

#include "../alloc.h"

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

#define PRIVATE_BORDER_SIZE 102400 
#define CHUNK_VEC_SIZE      20
#define BLOCKS_IN_CHUNK     1024
#define BITMAP_VEC_SIZE     128
#define SHARED_CHUNK_SIZE   262144
#define START_BLOCK_SIZE    16

typedef enum {
    CHUNK_PRIVATE,  ///< Dedicated chunk for a single large allocation
    CHUNK_SHARED    ///< Shared chunk with multiple small allocations
} Chunk_type;

typedef struct Chunk {
    size_t block_size;       ///< Size of each block in this chunk
    uint8_t bitmap[BITMAP_VEC_SIZE];         ///< Bitmap tracking block usage
    uintptr_t ptr;           ///< Base pointer to the memory region
    Chunk_type type;         ///< Type of chunk (private or shared)
    struct Chunk* next;      ///< Pointer to next chunk in list
} Chunk;

typedef struct Arena {
    Chunk** chunks;             ///< Array of chunks lists
} Arena;

extern Arena arena; 

bool is_filled(const Chunk* chunk); 
bool is_empty(const Chunk* chunk); 
size_t get_taken_blocks(Chunk* chunk);  
uintptr_t get_block(size_t asked_size); 
void free_block(void* ptr); 
size_t get_block_size(uintptr_t ptr); 

#endif

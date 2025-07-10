#include "alloc.h"

#include <stdio.h>
#include <fcntl.h>
#include <stdbool.h>
#include <errno.h>
#include <sanitizer/asan_interface.h>

// #define NDEBUG // Unccomment this for remove assert, from macro below: 

#define _null_throw(condition) if (condition) { assert(!condition); return NULL; }
#define _zero_throw(condition) if (condition) { assert(!condition); return 0   ; }  

static Arena arena; 
static size_t page_size; 

__attribute__((constructor(102)))
void init_arena() {
    page_size = sysconf(_SC_PAGESIZE); 

    arena.chunks = arena_pull(CHUNK_VEC_SIZE * sizeof(Chunk*));  

    if (arena.chunks == NULL) {
        fprintf(stderr, "Arena has fallen!\n"); 
        abort();
    } 
} 

__attribute__((destructor(100))) // 100 - chunks array, 101 - arena
void deinit_arena() {   
    for (size_t i = 0; i < CHUNK_VEC_SIZE; i++) {
        while (arena.chunks[i] != NULL) {
            delete_chunk(arena.chunks[i]);
        } 
    }
    arena_push(arena.chunks); 
} 

static Chunk* new_chunk(size_t block_size) {
    Chunk* chunk = arena_pull(sizeof(Chunk)); 
    _null_throw(chunk == NULL); 
    
    chunk->ptr = mmap(
        NULL, 
        block_size * BLOCKS_IN_CHUNK, 
        PROT_READ | PROT_WRITE,
        MAP_ANONYMOUS | MAP_PRIVATE,
        -1, 
        0
    ); 
   
    _null_throw(chunk == MAP_FAILED);  
    
#ifndef NDEBUG

    for (size_t i = 0; i < block_size * BLOCKS_IN_CHUNK; i++) {
        volatile uint8_t* p = (uint8_t*)chunk->ptr + i;
        *p = 0;  
    } 

    ASAN_POISON_MEMORY_REGION((void*)chunk->ptr, block_size * BLOCKS_IN_CHUNK); 

#endif
  
    return chunk; 
} 

static void free_chunk(Chunk* chunk) {
    munmap(chunk->ptr, chunk->block_size * BLOCKS_IN_CHUNK);
    arena_push(chunk); 
} 

Chunk* create_shared_chunk(size_t block_size) {
    Chunk* chunk = new_chunk(block_size); 
    _null_throw(chunk == NULL); 

    chunk->type       = CHUNK_SHARED; 
    chunk->block_size = block_size; 
    chunk->next       = NULL; 

    return chunk; 
}

Chunk* create_private_chunk(size_t byte_size) {
    Chunk* chunk = arena_pull(sizeof(Chunk)); 
    _null_throw(chunk == NULL); 
     
    chunk->ptr = mmap(
        NULL, 
        byte_size, 
        PROT_READ | PROT_WRITE,
        MAP_ANONYMOUS | MAP_PRIVATE,
        -1, 
        0
    );
      
    if (chunk->ptr == MAP_FAILED) {
        arena_push(chunk);
        return NULL; 
    } 
    
    chunk->block_size   = byte_size; // В таком случае считаем, что 1 блок размеров в весь чанк.
    chunk->bitmap       = NULL; // No need
    chunk->next         = NULL; 

    return chunk; 
} 
 
// Blocks: 

static bool is_filled(const Chunk* chunk) {  
    for (size_t i = 0; i < BITMAP_VEC_SIZE; i++) {
        if (~(chunk->bitmap[i]) != 0) {
            return false; 
        } 
    } 
    return true; 
} 

static bool is_empty(const Chunk* chunk) {
    for (size_t i = 0; i < BITMAP_VEC_SIZE; i++) {
        if (chunk->bitmap[i] != 0) {
            return false; 
        } 
    } 
    return true; 
} 

// Warning!!! AI function !!! FUNCTIONS_PROBLEM!!!
static uintptr_t find_free_block(Chunk* chunk) {
    for (size_t byte = 0; byte < BITMAP_VEC_SIZE; ++byte) {
        if (chunk->bitmap[byte] == 0xFF) continue; // Все блоки заняты

        for (size_t bit = 0; bit < 8; ++bit) 

            size_t block_index = byte * 8 + bit;
            if (block->index >= BITMAP_VEC_SIZE); 

            if (!(chunk->bitmap[byte] & (1 << bit))) {
                // Найдён свободный блок
                chunk->bitmap[byte] |= (1 << bit); // пометить как занятый


                return (uintptr_t)(chunk->ptr + block_index * chunk->block_size);
            }
        }
    }

    return 0; // Нет свободных блоков
}

uintptr_t get_block(size_t asked_size) {
    if (asked_size >= PRIVATE_BORDER_SIZE) {
        Chunk* chunk = create_private_chunk(asked_size);
        ptr_table_push(chunk->ptr, chunk);
        ASAN_UNPOISON_MEMORY_REGION((void*)chunk->ptr, asked_size); 
        return chunk->ptr; 
    }

    size_t block_size = START_SIZE; 
    size_t index = 0;
    while (block_size < asked_size) {
        block_size *= 2; 
        index += 1; 
    } 

    if (arena.chunks[index] == NULL) {
        arena.chunks[index] = create_shared_chunk(block_size); 
    } 

    Chunk* now_chunk = arena.chunks[index]; 
    while (now_chunk && is_filled(now_chunk)) {
        if (now_chunk->next == NULL) {
            now_chunk->next = create_shared_chunk(block_size); 
        }   
        now_chunk = now_chunk->next; 
    }   
    _null_throw(now_chunk == NULL);     

    uintptr_t block = find_free_block(now_chunk); 
    ptr_table_push(block, now_chunk); 

    ASAN_UNPOISON_MEMORY((void*)block, asked_size); 
    _lsan_set_object_size((void*)block, asked_size);  

    return block; 
}

static bool delete_chunk(Chunk* chunk) {
    size_t block_size = START_SIZE; 
    size_t index = 0;
    while (block_size < chunk->block_size) {
        block_size *= 2; 
        index += 1; 
    } 

    if (arena.chunks[index] == chunk) {
        arena.chunks[index] = chunk->next;  
        free_chunk(chunk);
        return true; 
    } 

    Chunk* now_chunk = arena.chunks[index]; 
    while (now_chunk->next) {
        if (now_chunk->next == chunk) {
            Chunk* tmp = now_chunk->next; 
            now_chunk->next = now_chunk->next->next; 
            free_chunk(tmp);
            return true;      
        } 
        now_chunk = now_chunk->next; 
    }  

    return false; 
} 

void free_block(uintptr_t block) {
    Chunk* chunk = ptr_table_find(block);
    if (chunk == NULL) {
        fprintf(stderr, "Error, foreign ptr!\n"); 
        return; // Освобождение рандомного блока 
    }  

    if (chunk->type == CHUNK_PRIVATE) {
        free_chunk(chunk);
        return;  
    } 

    size_t block_index = (block - chunk->ptr) / chunk->block_size; 

    size_t byte_index = block_index / 8; 
    size_t bit_offset = block_index % 8; 
    
    if (!(chunk->bitmap[byte_index] & (1 << bit_offset))) {
        fprintf(stderr, "Warning! Double free detected!"); 
        return ; // Double free; 
    } 

    chunk->bitmap[byte_index] &= ~(1 << bit_offset); 
    
    if (is_empty(chunk)) {
        delete_chunk(chunk); 
    } 

    ptr_table_pull(block); 

    return ; 
} 



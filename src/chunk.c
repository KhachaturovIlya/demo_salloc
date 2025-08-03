#include "alloc.h"
#include "chunk.h"
#include "table.h"
#include "arena.h"
#include "log.h"

#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>
#include <stdbool.h>
#include <errno.h>
#include <sanitizer/asan_interface.h>
#include <sys/mman.h>
#include <assert.h>

// #define NDEBUG // Unccomment this for remove assert

Arena arena = {0}; 
static size_t page_size; 

__attribute__((constructor(104)))
static void init_arena() {
    page_size = get_page_size();  
    arena.chunks = vm_reserve(CHUNK_VEC_SIZE * sizeof(Chunk*));  

    if (arena.chunks == NULL) {
        LOG_WARN(LOG_FILE, "Failed to reserve arena chunks vector\n");
        LOG_ERROR(PAGING_ERROR);
    } 

    LOG_DEBUG(LOG_FILE, "Start arena was inited!\n"); 
} 

 
static void free_chunk(Chunk* chunk) {
    vm_release((void*)chunk->ptr, chunk->block_size * BLOCKS_IN_CHUNK);
    arena_push(chunk);
    LOG_TRACE_FMT(LOG_FILE, "Chunk with adress %p was freed!\n", chunk); 
} 

// Only needed for deinit now, instead of deleting chunk, now: decomiting his pages! 
static bool delete_chunk(Chunk* chunk) {
    size_t block_size = START_BLOCK_SIZE; 
    size_t index = 0;
    while (block_size < chunk->block_size) {
        block_size *= 2; 
        index += 1; 
    } 

    if (arena.chunks[index] == chunk) {
        arena.chunks[index] = chunk->next;  
        free_chunk(chunk);
        LOG_DEBUG_FMT(LOG_FILE, "Deleted chunk %p from arena at index %zu\n", chunk, index);
        return true; 
    } 

    Chunk* now_chunk = arena.chunks[index]; 
    while (now_chunk->next) {
        if (now_chunk->next == chunk) {
            Chunk* tmp = now_chunk->next; 
            now_chunk->next = now_chunk->next->next; 
            free_chunk(tmp);
            LOG_DEBUG_FMT(LOG_FILE, "Deleted chunk %p from arena linked list at index %zu\n", tmp, index);
            return true;      
        } 
        now_chunk = now_chunk->next; 
    }  

    LOG_WARN_FMT(LOG_FILE, "Failed to delete chunk %p: not found in arena\n", chunk);
    return false; 
} 

__attribute__((destructor(102))) 
static void deinit_arena() {   
    for (size_t i = 0; i < CHUNK_VEC_SIZE; i++) {
        while (arena.chunks[i] != NULL) {
            delete_chunk(arena.chunks[i]);
        } 
    }

    vm_release(arena.chunks, CHUNK_VEC_SIZE * sizeof(Chunk*)); 
    LOG_DEBUG(LOG_FILE, "Arena was destroit, programm end succesfully!\n"); 
} 

static Chunk* new_chunk(size_t block_size) {
    Chunk* chunk = arena_pull(); 
    
    chunk->ptr = (uintptr_t)vm_reserve(block_size * BLOCKS_IN_CHUNK); 
    if (chunk->ptr == 0) {
        assert(chunk->ptr != 0); 
        LOG_WARN(LOG_FILE, "Failed to reserve memory for new chunk\n");
        return NULL; 
    }   

#ifndef NDEBUG

    for (size_t i = 0; i < block_size * BLOCKS_IN_CHUNK; i++) {
        volatile uint8_t* p = (uint8_t*)chunk->ptr + i;
        *p = 0;  
    } 

    ASAN_POISON_MEMORY_REGION((void*)chunk->ptr, block_size * BLOCKS_IN_CHUNK); 

#endif

    LOG_TRACE_FMT(LOG_FILE, "New chunk %p allocated with block size %zu\n", chunk, block_size);
  
    return chunk; 
} 

static Chunk* create_shared_chunk(size_t block_size) {
    Chunk* chunk = new_chunk(block_size); 

    chunk->type       = CHUNK_SHARED; 
    chunk->block_size = block_size; 
    chunk->next       = NULL; 

    LOG_DEBUG_FMT(LOG_FILE, "Created shared chunk %p with block size %zu\n", chunk, block_size);
    return chunk; 
}

static Chunk* create_private_chunk(size_t byte_size) {
    Chunk* chunk = arena_pull(); 
    if (chunk == NULL) {
        assert(chunk != NULL); 
        LOG_WARN(LOG_FILE, "Failed to pull chunk for private allocation\n");
        return NULL; 
    } 
 
    chunk->ptr = (uintptr_t)vm_reserve(byte_size); 
      
    if (chunk->ptr == 0) {
        arena_push(chunk);
        LOG_DEBUG(LOG_FILE, "Failed to reserve memory for private chunk\n");
        return NULL; 
    } 
    
    chunk->block_size   = byte_size; // В таком случае считаем, что 1 блок размеров в весь чанк.
    chunk->next         = NULL; 

    LOG_DEBUG_FMT(LOG_FILE, "Created private chunk %p with byte size %zu\n", chunk, byte_size);
    return chunk; 
} 

// Blocks: 

static bool is_filled(const Chunk* chunk) {  
    for (size_t i = 0; i < BITMAP_VEC_SIZE; i++) {
        if (chunk->bitmap[i] != 0xFF) {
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

static uintptr_t find_free_block(Chunk* chunk) {
    for (size_t byte = 0; byte < BITMAP_VEC_SIZE; ++byte) {
        if (chunk->bitmap[byte] == 0xFF) continue; // Все 8 блоков заняты

        for (size_t bit = 0; bit < 8; ++bit) {
            if (!(chunk->bitmap[byte] & (1 << bit))) {
                size_t block_index = byte * 8 + bit;
                if (block_index >= BLOCKS_IN_CHUNK) break;

                chunk->bitmap[byte] |= (1 << bit); // пометить как занятый
                LOG_TRACE_FMT(LOG_FILE, "Found free block at index %zu in chunk %p\n", block_index, chunk);
                return chunk->ptr + block_index * chunk->block_size;
            }
        }
    }

    LOG_WARN(LOG_FILE, "No free blocks found in chunk\n");
    return 0; // Нет свободных блоков
}

uintptr_t get_block(size_t asked_size) {
    LOG_TRACE_FMT(LOG_FILE, "Request to get block of size %zu\n", asked_size);

    if (asked_size >= PRIVATE_BORDER_SIZE) {
        Chunk* chunk = create_private_chunk(asked_size);
        if (chunk == NULL) {
            LOG_WARN_FMT(LOG_FILE, "Failed to create private chunk for requested size %zu\n", asked_size);
            return 0;
        }
        table_insert(chunk->ptr, chunk);
        ASAN_UNPOISON_MEMORY_REGION((void*)chunk->ptr, asked_size); 
        LOG_TRACE_FMT(LOG_FILE, "Allocated private block at %p\n", (void*)chunk->ptr);
        return chunk->ptr; 
    }

    size_t block_size = START_BLOCK_SIZE; 
    size_t index = 0;
    while (block_size < asked_size) {
        block_size *= 2; 
        index += 1; 
    } 

    if (arena.chunks[index] == NULL) {
        arena.chunks[index] = create_shared_chunk(block_size); 
        LOG_DEBUG_FMT(LOG_FILE, "Initialized arena chunk at index %zu\n", index);
    } 

    Chunk* now_chunk = arena.chunks[index]; 
    while (now_chunk && is_filled(now_chunk)) {
        if (now_chunk->next == NULL) {
            now_chunk->next = create_shared_chunk(block_size);
            LOG_DEBUG_FMT(LOG_FILE, "Added new shared chunk at index %zu\n", index);
        }   
        now_chunk = now_chunk->next;  
    }   
    if (now_chunk == NULL) {
        assert(now_chunk != NULL); 
        LOG_DEBUG_FMT(LOG_FILE, "No available chunk found for block size %zu\n", block_size);
        return 0; 
    }   
    if (is_empty(now_chunk)) {
        vm_commit((void*)now_chunk->ptr, now_chunk->block_size * BITMAP_VEC_SIZE); 
    }  

    uintptr_t block = find_free_block(now_chunk); 
    table_insert(block, now_chunk); 

    ASAN_UNPOISON_MEMORY_REGION((void*)block, asked_size); 
    LOG_TRACE_FMT(LOG_FILE, "Allocated shared block at %p\n", (void*)block);

    return block; 
}

void free_block(void* in_block) {
    uintptr_t block = (uintptr_t)in_block; 
    LOG_DEBUG_FMT(LOG_FILE, "Request to free block at %p\n", in_block);
    Chunk* chunk = table_find(block);
    if (chunk == NULL) {
        LOG_WARN_FMT(LOG_FILE, "Attempt to free foreign pointer %p\n", in_block);
        return; // Освобождение рандомного блока 
    }  

    if (chunk->type == CHUNK_PRIVATE) {
        free_chunk(chunk);
        LOG_TRACE_FMT(LOG_FILE, "Freed private chunk %p\n", chunk);
        return;  
    } 

    size_t block_index = (block - chunk->ptr) / chunk->block_size; 

    size_t byte_index = block_index / 8; 
    size_t bit_offset = block_index % 8; 
    
    if (!(chunk->bitmap[byte_index] & (1 << bit_offset))) {
        fprintf(stderr, "Warning! Double free detected!"); 
        LOG_WARN_FMT(LOG_FILE, "Double free detected at block %p\n", in_block);
        return ; // Double free; 
    } 

    chunk->bitmap[byte_index] &= ~(1 << bit_offset); 
    LOG_TRACE_FMT(LOG_FILE, "Block at index %zu in chunk %p freed\n", block_index, chunk);
    
    if (is_empty(chunk)) {
        // delete_chunk(chunk); Now decomiting pages!!!
        vm_decommit((void*)chunk->ptr, chunk->block_size * BITMAP_VEC_SIZE);  
        LOG_DEBUG_FMT(LOG_FILE, "Decommiting empty chunk %p after freeing block\n", chunk);
    } 

    table_delete(block); 

    return ; 
} 

size_t get_block_size(uintptr_t ptr) {
    size_t size = table_find(ptr)->block_size;
    LOG_TRACE_FMT(LOG_FILE, "Requested block size for ptr %p: %zu\n", (void*)ptr, size);
    return size; 
} 

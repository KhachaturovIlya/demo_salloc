#include "../alloc.h"
#include "chunk.h"
#include "table.h"
#include "arena.h"
#include "../log/log.h"
#include "../debug/leak_sanitizer.h"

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
        LOG_PANIC(INIT_FAILED);
    } 

    LOG_DEBUG("Start arena was inited!\n"); 
} 

 
static void free_chunk(Chunk* chunk) {
    vm_release((void*)chunk->ptr, chunk->block_size * BLOCKS_IN_CHUNK);  
    if (get_last_error() != NO_ERROR) {
        LOG_ERROR(CHUNK_NOT_FREED);
        return ; 
    }
    
    LOG_TRACE_FMT("Chunk with adress %p was freed!\n", chunk); 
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
        LOG_DEBUG_FMT("Deleted chunk %p from arena at index %zu\n", chunk, index);
        return true; 
    } 

    Chunk* now_chunk = arena.chunks[index]; 
    while (now_chunk->next) {
        if (now_chunk->next == chunk) {
            Chunk* tmp = now_chunk->next; 
            now_chunk->next = now_chunk->next->next; 
            free_chunk(tmp);
            LOG_DEBUG_FMT("Deleted chunk %p from arena linked list at index %zu\n", tmp, index);
            return true;      
        } 
        now_chunk = now_chunk->next; 
    }  

    LOG_WARN_FMT("Failed to delete chunk %p: not found in arena\n", chunk);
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
    LOG_DEBUG("Arena was destroit, programm end succesfully!\n");
    SANITIZER_LEAK(); 
} 

static Chunk* new_chunk(size_t block_size) {
    Chunk* chunk = arena_pull(); 
    
    chunk->ptr = (uintptr_t)vm_reserve(block_size * BLOCKS_IN_CHUNK); 
    if (chunk->ptr == 0) {
        assert(chunk->ptr != 0); 
        LOG_WARN("Failed to reserve memory for new chunk\n");
        return NULL; 
    }   

#ifndef NDEBUG

    for (size_t i = 0; i < block_size * BLOCKS_IN_CHUNK; i++) {
        volatile uint8_t* p = (uint8_t*)chunk->ptr + i;
        *p = 0;  
    } 

    ASAN_POISON_MEMORY_REGION((void*)chunk->ptr, block_size * BLOCKS_IN_CHUNK); 

#endif

    LOG_TRACE_FMT("New chunk %p allocated with block size %zu\n", chunk, block_size);
  
    return chunk; 
} 

static Chunk* create_shared_chunk(size_t block_size) {
    Chunk* chunk = new_chunk(block_size); 

    chunk->type       = CHUNK_SHARED; 
    chunk->block_size = block_size; 
    chunk->next       = NULL; 

    LOG_DEBUG_FMT("Created shared chunk %p with block size %zu\n", chunk, block_size);
    return chunk; 
}

static Chunk* create_private_chunk(size_t byte_size) {
    Chunk* chunk = arena_pull(); 
    if (chunk == NULL) {
        assert(chunk != NULL); 
        LOG_WARN("Failed to pull chunk for private allocation\n");
        return NULL; 
    } 
 
    chunk->ptr = (uintptr_t)vm_reserve(byte_size); 
      
    if (chunk->ptr == 0) {
        arena_push(chunk);
        LOG_DEBUG("Failed to reserve memory for private chunk\n");
        return NULL; 
    } 
    
    chunk->block_size   = byte_size; // В таком случае считаем, что 1 блок размеров в весь чанк.
    chunk->next         = NULL; 

    LOG_DEBUG_FMT("Created private chunk %p with byte size %zu\n", chunk, byte_size);
    return chunk; 
} 

// Blocks: 

bool is_filled(const Chunk* chunk) {  
    for (size_t i = 0; i < BITMAP_VEC_SIZE; i++) {
        if (chunk->bitmap[i] != 0xFF) {
            return false; 
        } 
    } 
    return true; 
} 

bool is_empty(const Chunk* chunk) {
    for (size_t i = 0; i < BITMAP_VEC_SIZE; i++) {
        if (chunk->bitmap[i] != 0) {
            return false; 
        } 
    } 
    return true; 
} 

size_t get_taken_blocks(Chunk* chunk) {
    size_t count = 0;
    for (size_t i = 0; i < BITMAP_VEC_SIZE; i++) {
        uint8_t byte = chunk->bitmap[i];
        while (byte) {
            count += byte & 1;
            byte >>= 1;
        }
    }
    return count;
}

static uintptr_t find_free_block(Chunk* chunk) {
    for (size_t byte = 0; byte < BITMAP_VEC_SIZE; ++byte) {
        if (chunk->bitmap[byte] == 0xFF) continue; // Все 8 блоков заняты

        for (size_t bit = 0; bit < 8; ++bit) {
            if (!(chunk->bitmap[byte] & (1 << bit))) {
                size_t block_index = byte * 8 + bit;
                if (block_index >= BLOCKS_IN_CHUNK) break;

                chunk->bitmap[byte] |= (1 << bit); // пометить как занятый
                LOG_TRACE_FMT("Found free block at index %zu in chunk %p\n", block_index, chunk);
                return chunk->ptr + block_index * chunk->block_size;
            }
        }
    }

    LOG_WARN("No free blocks found in chunk\n");
    return 0; // Нет свободных блоков
}

uintptr_t get_block(size_t asked_size) {
    LOG_TRACE_FMT("Request to get block of size %zu\n", asked_size);

    if (asked_size >= PRIVATE_BORDER_SIZE) {
        Chunk* chunk = create_private_chunk(asked_size);
        if (chunk == NULL) {
            LOG_WARN_FMT("Failed to create private chunk for requested size %zu\n", asked_size);
            return 0;
        }
        tree_insert(chunk->ptr, chunk);
        SANITIZER_TRACK(chunk->ptr, asked_size); 
        ASAN_UNPOISON_MEMORY_REGION((void*)chunk->ptr, asked_size); 
        LOG_TRACE_FMT("Allocated private block at %p\n", (void*)chunk->ptr);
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
        LOG_DEBUG_FMT("Initialized arena chunk at index %zu\n", index);
    } 

    Chunk* now_chunk = arena.chunks[index]; 
    while (now_chunk && is_filled(now_chunk)) {
        if (now_chunk->next == NULL) {
            now_chunk->next = create_shared_chunk(block_size);
            LOG_DEBUG_FMT("Added new shared chunk at index %zu\n", index);
        }   
        now_chunk = now_chunk->next;  
    }   
    if (now_chunk == NULL) {
        assert(now_chunk != NULL); 
        LOG_DEBUG_FMT("No available chunk found for block size %zu\n", block_size);
        return 0; 
    }   
    if (is_empty(now_chunk)) {
        vm_commit((void*)now_chunk->ptr, now_chunk->block_size * BITMAP_VEC_SIZE);
        LOG_DEBUG_FMT("Commit pages of empty chunk at index %zu\n", index);  
    }  

    uintptr_t block = find_free_block(now_chunk); 
    tree_insert(block, now_chunk); 

    SANITIZER_TRACK(block, asked_size); 
    ASAN_UNPOISON_MEMORY_REGION((void*)block, asked_size); 
    LOG_TRACE_FMT("Allocated shared block at %p\n", (void*)block);

    return block; 
}

void free_block(void* in_block) {
    uintptr_t block = (uintptr_t)in_block; 
    LOG_TRACE_FMT("Request to free block at %p\n", in_block);
    Chunk* chunk = tree_search_info(block);
    if (chunk == NULL) {
        LOG_WARN_FMT("Attempt to free foreign pointer %p\n", in_block);
        return; // Освобождение рандомного блока 
    }  

    if (chunk->type == CHUNK_PRIVATE) {
        SANITIZER_UNTRACK(chunk->ptr); 
        LOG_TRACE_FMT("Freed private chunk %p\n", chunk);
        free_chunk(chunk);
        return;  
    } 

    size_t block_index = (block - chunk->ptr) / chunk->block_size; 

    size_t byte_index = block_index / 8; 
    size_t bit_offset = block_index % 8; 
    
    if (!(chunk->bitmap[byte_index] & (1 << bit_offset))) {
        LOG_WARN_FMT("Double free detected at block %p\n", in_block);
        return ; // Double free; 
    } 

    chunk->bitmap[byte_index] &= ~(1 << bit_offset); 
    LOG_TRACE_FMT("Block at index %zu in chunk %p freed\n", block_index, chunk);
    SANITIZER_UNTRACK(chunk->ptr + chunk->block_size * block_index); 
    ASAN_POISON_MEMORY_REGION((void*)(chunk->ptr + chunk->block_size * block_index), chunk->block_size);  

    if (is_empty(chunk)) {
        vm_decommit((void*)chunk->ptr, chunk->block_size * BITMAP_VEC_SIZE);  
        LOG_DEBUG_FMT("Decommiting empty chunk %p after freeing block\n", chunk);
    } 

    tree_remove(block); 

    return ; 
} 

size_t get_block_size(uintptr_t ptr) {
    size_t size = tree_search_info(ptr)->block_size;
    LOG_TRACE_FMT("Requested block size for ptr %p: %zu\n", (void*)ptr, size);
    return size; 
}  

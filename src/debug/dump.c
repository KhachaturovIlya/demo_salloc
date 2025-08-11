#include "dump.h"

#include <stdio.h>

Chunk* allocator_dump_chunk(Chunk* chunk) {
    log_message_simple(LOG_FILE, "\n===================DUMP-START===================\n"); 
    
    if (chunk->type == CHUNK_PRIVATE) {
        log_message_simple_fmt(LOG_FILE, "Type of this chunk: Private.\n");
    } else {    
        log_message_simple_fmt(LOG_FILE, "Type of this chunk: Shared.\n"); 
    }  
    log_message_simple_fmt(LOG_FILE, "Block size in chunk is: %zu.\n", chunk->block_size);
    log_message_simple_fmt(LOG_FILE, "There is %zu taken blocks, out of %zu.\n", get_taken_blocks(chunk), BLOCKS_IN_CHUNK);
    log_message_simple_fmt(LOG_FILE, "Chunk point to memmory region with adress: %p.\n", (void*) chunk->ptr);
    log_message_simple_fmt(LOG_FILE, "Next chunk in the list has adress: %p.\n", (void*) chunk->next); 
    
    log_message_simple(LOG_FILE, "\n====================DUMP-END====================\n");     
    return chunk->next; 
} 

void allocator_dump_bitmap(Chunk* chunk) {
    log_message_simple(LOG_FILE, "\n===================DUMP-START===================\n"); 
    
    log_message_simple_fmt(LOG_FILE, "There is bitmap of chunk %p: \n", (void*)chunk);
    for (size_t byte_index = 0; byte_index < BITMAP_VEC_SIZE; byte_index++) {
        uint8_t val = chunk->bitmap[byte_index]; 
        for (int i = 7; i >= 0; i--) {
            log_message_simple_fmt(LOG_FILE, "%c", (val & (1 << i)) ? '1' : '0'); 
        }        
        log_message_simple(LOG_FILE, " ");  
    } 
    log_message_simple(LOG_FILE, "\n");  
    
    log_message_simple(LOG_FILE, "\n====================DUMP-END====================\n");     
} 

Chunk* allocator_dump_chunk_full(Chunk* chunk) {
    Chunk* return_chunk = allocator_dump_chunk(chunk); 
    allocator_dump_bitmap(chunk);
    return return_chunk;  
} 

Chunk* allocator_dump_block(uintptr_t block) {
    log_message_simple(LOG_FILE, "\n===================DUMP-START===================\n"); 
    
    Chunk* chunk = tree_search_info(block);  
    if (chunk == NULL) {
        log_message_simple(LOG_FILE, "This is a foreign pointer!\n"); 
        return NULL; 
    }

    log_message_simple_fmt(LOG_FILE, "The block is laying in chunk: %p.\n", (void*)chunk);  
    log_message_simple_fmt(LOG_FILE, "At index: %zu.\n", (block - chunk->ptr) / chunk->block_size); 
    
    log_message_simple(LOG_FILE, "\n====================DUMP-END====================\n");     
    return chunk; 
}  

/*void allocator_dump_table() {
    log_message_simple(LOG_FILE, "\n===================DUMP-START===================\n"); 
    
    if (block_table == NULL) {
        log_message_simple(LOG_FILE, "Table not inited yet.\n"); 
        return ; 
    } 
    log_message_simple_fmt(LOG_FILE, "Table has size %zu, of capacity %zu.\n", block_table->size, block_table->capacity); 
    
    log_message_simple(LOG_FILE, "\n====================DUMP-END====================\n");     
}*/

void allocator_dump_all_chunks() {
    log_message_simple(LOG_FILE, "\n===================DUMP-START===================\n"); 
    
    if (arena.chunks == NULL) {
        log_message_simple(LOG_FILE, "Arena does not inited.\n");
        return ;  
    }     

    for (size_t i = 0; i < CHUNK_VEC_SIZE; i++) {
        Chunk* now_chunk = arena.chunks[i]; 
        while (now_chunk) {
            allocator_dump_chunk_full(now_chunk); 
            now_chunk = now_chunk->next;  
        } 
    } 
    
    log_message_simple(LOG_FILE, "\n====================DUMP-END====================\n");     
} 

void allocator_dump_stats() {
    log_message_simple(LOG_FILE, "\n===================DUMP-START===================\n"); 
    
    if (arena.chunks == NULL) {
        log_message_simple(LOG_FILE, "Arena does not inited.\n");
        return ;  
    } 

    size_t decommited_chunks = 0; 
    size_t commited_chunks   = 0;     
    log_message_simple(LOG_FILE, "There is a state of arena (0 - stated for decommited chunks):\n");  
    for (size_t i = 0; i < CHUNK_VEC_SIZE; i++) {
        log_message_simple_fmt(LOG_FILE, "[%zu]: ", i); 
        Chunk* now_chunk = arena.chunks[i];
        while (now_chunk) {
            if (is_empty(now_chunk)) {
                decommited_chunks += 1; 
                log_message_simple_fmt(LOG_FILE, "%p(0) ", (void*)now_chunk);
            } else {
                commited_chunks += 1; 
                log_message_simple_fmt(LOG_FILE, "%p ", (void*)now_chunk); 
            } 
            if (now_chunk->next) {
                log_message_simple(LOG_FILE, "-> "); 
            }  
            now_chunk = now_chunk->next; 
        }
        log_message_simple(LOG_FILE, "\n"); 
    } 

    log_message_simple_fmt(LOG_FILE, "Decommited: %zu. Commited: %zu. Total: %zu.",
        decommited_chunks, commited_chunks, decommited_chunks + commited_chunks);
    
    log_message_simple(LOG_FILE, "\n====================DUMP-END====================\n");     
}  

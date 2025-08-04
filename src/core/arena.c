#include "../alloc.h"
#include "arena.h"

#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

Arena_allocator arena_allocator = {0}; 
size_t static page_size; 

__attribute__((constructor(101)))
void init_arena_allocator() {
    page_size = sysconf(_SC_PAGESIZE); 

    arena_allocator.arena = mmap(
        NULL, 
        page_size, 
        PROT_READ | PROT_WRITE,
        MAP_ANONYMOUS | MAP_PRIVATE,
        -1, 
        0
    );  
    if (arena_allocator.arena == MAP_FAILED) {
        fprintf(stderr, "Arena-allocator has fallen!\n"); 
        abort();
    } 
    arena_allocator.now = arena_allocator.arena; 
} 

Chunk* arena_pull() {
    return arena_allocator.now++; 
} 

void arena_push(Chunk* chunk) {
    return ;
} 

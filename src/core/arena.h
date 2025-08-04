#ifndef ARENA_H
#define ARENA_H

#include "../alloc.h"

#include <stdio.h>

typedef struct Arena_allocator {
    Chunk* arena;
    Chunk* now; 
} Arena_allocator;  

extern Arena_allocator arena_allocator; 

Chunk* arena_pull(); 
void arena_push(Chunk* chunk); 

#endif 

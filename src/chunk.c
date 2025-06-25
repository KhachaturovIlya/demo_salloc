#include "alloc.h"

static Arena arena; 
static page_size; 

void init_arena() {
    page_size = sysconf(_SC_PAGESIZE); 

    // Возможно выделение стоит сделать с арена-аллокатора, целая страница - много. 
    arena.chunks = mmap(
        NULL, 
        page_size, 
        PROT_READ | PROT_WRITE, 
        MAP_ANONYMOUS | MAP_PRIVATE, 
        -1, 
        0    
    ); 
    if (arena.chunks == MAP_FAILED) {
        return NULL; 
    } 
} 

static Chunk* new_chunk() {
    Chunk* chunk = arena_pull(sizeof(Chunk)); 
    if (chunk == NULL) {
        return NULL; 
    } 
    
    chunk->ptr = mmap(
        NULL, 
        page_size * PAGES_IN_CHUNK, 
        PROT_READ | PROT_WRITE,
        MAP_ANONYMOUS | MAP_PRIVATE,
        -1, 
        0
    ); 
    if (chunk == MAP_FAILED) {
        arena_push(chunk); 
        return NULL; 
    } 
    
    return chunk; 
} 

static void free_chunk(Chunk* chunk) {
    if (munmap(chunk->ptr, page_size * PAGES_IN_CHUNK) == -1) {
        return ; // Здесь могла быть ваша обработка ошибок.  
    } 

    arena_push(chunk); 
} 

Chunk* create_shared_chunk(size_t block_size) {
    Chunk* chunk = get_chunk(); 
    if (chunk == NULL) {
        return NULL; 
    }

    size_t bitmap_size = (page_size / block_size / BITS_IN_BYTE - 1) / BITS_IN_BYTE; 
    chunk->bitmap = arena_pull(bitmap_size); // Get bitmaps from arena-allocator
    if (chunk->bitmap == NULL) {
        free_chunk(chunk); 
        return NULL; 
    } 

    chunk->type       = CHUNK_SHARED; 
    chunk->block_size = block_size; 
    chunk->next       = NULL; 

    return chunk; 
}

Chunk* create_private_chunk(size_t byte_size) {
    Chunk* chunk = arena_pull(sizeof(Chunk)); 
    if (chunk == NULL) {
        return NULL; 
    } 
    
    chunk->ptr = mmap(
        NULL, 
        byte_size, 
        PROT_READ | PROT_WRITE,
        MAP_ANONYMOUS | MAP_PRIVATE,
        -1, 
        0
    ); 
    if (chunk == MAP_FAILED) {
        arena_push(chunk); 
        return NULL; 
    } 
    
    chunk->block_size   = byte_size; // В таком случае считаем, что 1 блок размеров в весь чанк.
    chunk->bitmap       = NULL; // No need
    chunk->next         = NULL; 

    return chunk; 
} 
 

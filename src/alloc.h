#ifndef ALLOC_H 
#define ALLOC_H 

#include <stddef.h>   // For size_t
#include <stdint.h>   // For uintptr_t, uint8_t

// === Constants ===

#define START_TABLE_SIZE 7

/**
 * Allocation size threshold.
 * Allocations smaller than this go into shared chunks.
 * Larger allocations get their own private chunk.
 */
#define PRIVATE_BORDER_SIZE 102400 

/**
 * Size of the shared chunk vector (currently unused).
 */
#define CHUNK_VEC_SIZE 20

/**
 * Number of pages per large chunk.
 */
#define PAGES_IN_CHUNK 256

/**
 * Bits in a byte — used to calculate bitmap size.
 */
#define BITS_IN_BYTE 8

/**
 * Size of a shared chunk.
 * Shared chunks are subdivided into blocks for small allocations.
 */
#define SHARED_CHUNK_SIZE 262144

// === Enums ===

typedef enum {
    FREE,           
    BUSY,
    DELETED
} Busy_type; 

/**
 * Represents the type of memory chunk.
 */
typedef enum {
    CHUNK_PRIVATE,  ///< Dedicated chunk for a single large allocation
    CHUNK_SHARED    ///< Shared chunk with multiple small allocations
} Chunk_type;

// Forward declaration for self-reference
struct Chunk;

/**
 * Represents a memory chunk allocated via mmap.
 * Holds metadata about the chunk's origin and purpose.
 */
typedef struct Chunk {
    size_t block_size;       ///< Size of each block in this chunk
    uint8_t* bitmap;         ///< Bitmap tracking block usage
    uintptr_t ptr;           ///< Base pointer to the memory region
    Chunk_type type;         ///< Type of chunk (private or shared)
    struct Chunk* next;      ///< Pointer to next chunk in list
} Chunk;

/**
 * Arena allocator managing a list of reusable chunks.
 */
typedef struct Arena {
    Chunk* head;             ///< Array of chunks lists
} Arena;

/**
 * Represents a single entry in the allocation tracking table.
 */
typedef struct Block_table_line {
    uintptr_t ptr_key;       ///< Pointer key (usually the allocated address)
    Chunk* chunk;            ///< Pointer to the chunk that owns the block, NULL if from arena?
    Busy_type busy;          ///< Status of the block
} Block_table_line;

/**
 * Table used to track allocated memory blocks.
 * Helps with validating and freeing memory safely.
 */
typedef struct Block_table {
    Block_table_line* table; ///< Pointer to the array of table entries
    size_t size;             ///< Current number of used entries
    size_t capacity;         ///< Maximum capacity before reallocation is needed
} Block_table;

// === Allocation API ===

/**
 * Allocates a block of memory safely.
 * Automatically selects between shared and private chunks.
 *
 * @param size Number of bytes to allocate.
 * @return Pointer to allocated memory, or NULL on failure.
 */
void* salloc(size_t size);

/**
 * Allocates zero-initialized memory for an array.
 * Safer alternative to calloc.
 *
 * @param n Number of elements.
 * @param size Size of each element.
 * @return Pointer to allocated and zeroed memory, or NULL on failure.
 */
void* zalloc(size_t n, size_t size);

/**
 * Reallocates an existing block to a new size.
 * Data may be moved and copied.
 *
 * @param old_block Pointer to previously allocated memory.
 * @param new_size New size in bytes.
 * @return Pointer to new memory block, or NULL on failure.
 */
void* ralloc(void* old_block, size_t new_size);

/**
 * Frees a previously allocated memory block and returns NULL.
 * Can be used in a single assignment to safely nullify the pointer.
 *
 * @param free_block Pointer to memory block to free.
 * @return Always returns NULL.
 */
void* sfree(void* free_block);

#endif // ALLOC_H

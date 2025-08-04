#ifndef SALLOC_H 
#define SALLOC_H

#include "../alloc.h"

#include <stdio.h>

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

#endif

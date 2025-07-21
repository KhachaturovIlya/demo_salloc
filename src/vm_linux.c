#include "alloc.h"
#include "virtual.h"

#include <stdio.h>
#include <errno.h>
#include <stddef.h>
#include <sys/mman.h>
#include <unistd.h>

size_t get_page_size() {
    return sysconf(_SC_PAGESIZE);  
} 

void* vm_reserve(size_t size) {
    void* ptr = mmap(
        NULL, 
        size, 
        PROT_READ | PROT_WRITE,
        MAP_ANONYMOUS | MAP_PRIVATE,
        -1, 
        0
    );  
    if (ptr == MAP_FAILED) {
        perror("Problem with reserving virtual page!\n"); 
        abort();  
    } 

    return ptr; 
} 

// No need to commit pages in linux; 
void vm_commit(void* ptr, size_t size) {
    return ; 
} 

void vm_decommit(void* ptr, size_t size) {
    size_t page_size = get_page_size();  
    size_t alligned_size = ((size + page_size - 1) / page_size) * page_size; 
    void*  alligned_ptr  = (void*)((((size_t)ptr + page_size - 1) / page_size) * page_size); 

    if (madvise(alligned_ptr, alligned_size, MADV_DONTNEED) == -1) {
        perror("madvise failed!\n"); 
        abort(); 
    }  
} 

void vm_release(void* ptr, size_t size) {
    if (munmap(ptr, size) == -1) {
        perror("Problem with releasing virtual page!\n"); 
        abort();  
    } 
}  

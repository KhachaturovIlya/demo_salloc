#include "alloc.h"
#include "virtual.h"

#include <stdio.h>
#include <stddef.h>
#include <windows.h>
#include <sysinfoapi.h>
#include <memoryapi.h>

size_t get_page_size() {
    SYSTEM_INFO sys_info;
    GetSystenInfo(&sys_info); 
    return (size_t)sys_info->dwPageSize;  
} 

void* vm_reserve(size_t size) {
    void* ptr = VirtualAlloc(
        NULL, 
        size, 
        MEM_COMMIT | MEM_RESERVE,
        PAGE_NOACCESS
    );  
    if (ptr == NULL) {
        FormatMessage(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 
            NULL, 
            GetLastError(), 
            0, 
            NULL
        ); 
        abort();  
    } 

    return ptr; 
} 

// No need to commit pages in linux; 
void vm_commit(void* ptr, size_t size) {
    if (ptr == NULL) { return ; } // Should be error? 
    if (!VirtualAlloc(
        ptr, 
        size, 
        MEM_COMMIT, 
        PAGE_NOACCESS
    )) {
        FormatMessage(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 
            NULL, 
            GetLastError(), 
            0, 
            NULL
        ); 
        abort();  
    }         
} 

void vm_decommit(void* ptr, size_t size) {
    size_t page_size = get_page_size();  
    size_t aligned_size = ((size + page_size - 1) / page_size) * page_size; 

    if (VirtualFree(ptr, aligned_size, MEM_DECOMMIT) == 0) {
        FormatMessage(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 
            NULL, 
            GetLastError(), 
            0, 
            NULL
        ); 
        abort();  
    }         
} 

void vm_release(void* ptr, size_t size) {
    size_t page_size = get_page_size();  
    size_t aligned_size = ((size + page_size - 1) / page_size) * page_size; 

    if (VirtualFree(ptr, aligned_size, MEM_RELEASE) == 0) {
        FormatMessage(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, 
            NULL, 
            GetLastError(), 
            0, 
            NULL
        ); 
        abort();  
    }         
}  

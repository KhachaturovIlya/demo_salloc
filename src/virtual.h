#ifndef VIRTUAL_H 
#define VITNUAL_H 

#include "alloc.h"

#include <stdio.h>
#include <stddef.h>

void*  vm_reserve(size_t size); 
void   vm_commit(void* ptr, size_t size); 
void   vm_decommit(void* ptr, size_t size); 
void   vm_release(void* ptr, size_t size); 
size_t get_page_size(); 

#endif

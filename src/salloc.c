#include <stdio.h>

void* smalloc(size_t size) {
    

    if (size == NULL) { return NULL; }
    
    Chunk_type type = CHUNK_SHARED; 
    if (size >= PRIVATE_BORDE_SIZE) {
        type = CHUNK_PRIVATE;  
           
    } 

     

} 





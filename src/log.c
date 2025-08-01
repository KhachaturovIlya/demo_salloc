#include "log.h"
#include "alloc.h"

#include <stdio.h>
#include <unistd.h>
#include <string.h>

static Error errors[] = {
    {NO_ERROR, "OK!"}, 
    {ERROR, "There is undefined error!\n"}, 
    {PAGING_ERROR, "Paging error happened!\n"}, 
    {FILE_OPENING_ERROR, "Couldn't open the file!\n"}
}; 

void log_message(FILE* log_file, const char* str) {
    fwrite(str, sizeof(char), strlen(str), log_file); 
    fclose(log_file);  
}  

void log_error(ErrorCode error) {
    if ((size_t)error >= sizeof(errors)/sizeof(char*)) {
        log_message(ERROR_LOG_FILE, "Error with unknown code!\n");
        return ; 
    } 

    log_message(ERROR_LOG_FILE, errors[error].error_message);  
} 

void log_panic(ErrorCode error) {
    log_error(error); 
    abort(); 
} 

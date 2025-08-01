#ifndef LOG_H 
#define LOG_H 

#include <stdio.h>
#include <stdlib.h> 

#ifndef ERROR_LOG_FILE
#define ERROR_LOG_FILE stderr
#endif

#ifdef __cplusplus
extern "C" { 
#endif

typedef enum ErrorCode {
    NO_ERROR = 0, 
    ERROR, 
    PAGING_ERROR, 
    FILE_OPENING_ERROR
} ErrorCode; 

typedef struct Error {
    ErrorCode error_code; 
    char* error_message;     
} Error;

void log_panic(ErrorCode error); 
void log_error(ErrorCode error); 
void log_message(FILE* log_file, const char* message); 
 
#ifdef __cplusplus 
} 
#endif
    
#endif // LOG_H

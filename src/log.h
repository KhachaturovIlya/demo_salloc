#ifndef LOG_H 
#define LOG_H 

#include <stdio.h>
#include <stdlib.h> 

#ifdef __cplusplus
extern "C" { 
#endif

extern FILE* LOG_FILE; 
extern FILE* ERROR_LOG_FILE;  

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

void log_panic(ErrorCode error, const char* file_name, size_t line); 
void log_error(ErrorCode error, const char* file_name, size_t line); 
void log_message(FILE* log_file, const char* message, const char* file_name, size_t line); 

#define LOG_MESSAGE(log_file, message) log_message(log_file, message, __FILE__, __LINE__)
#define LOG_ERROR(error) log_error(error, __FILE__, __LINE__)
#define LOG_PANIC(error) log_panic(error, __FILE__, __LINE__)
 
#ifdef __cplusplus 
} 
#endif
    
#endif // LOG_H

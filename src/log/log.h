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
void log_message_fmt(FILE* log_file, const char* file_name, size_t line, const char* fmt, ...); 
void log_message_simple(FILE* log_file, const char* message); 
void log_message_simple_fmt(FILE* log_file, const char* file_name, ...); 

#ifndef LOG_LEVEL 
#define LOG_LEVEL 3 
#endif

#if LOG_LEVEL >= 3
#define LOG_TRACE(message) log_message(LOG_FILE, message, __FILE__, __LINE__)
#define LOG_TRACE_FMT(...) log_message_fmt(LOG_FILE, __FILE__, __LINE__, __VA_ARGS__)
#else 
#define LOG_TRACE(message) ((void) 0)
#define LOG_TRACE_FMT(...) ((void) 0)
#endif 

#if LOG_LEVEL >= 2
#define LOG_DEBUG(message) log_message(LOG_FILE, message, __FILE__, __LINE__)
#define LOG_DEBUG_FMT(...) log_message_fmt(LOG_FILE, __FILE__, __LINE__, __VA_ARGS__)
#else 
#define LOG_DEBUG(log_file, message) ((void) 0)
#define LOG_DEBUG_FMT(log_file, ...) ((void) 0)
#endif 

#if LOG_LEVEL >= 1
#define LOG_WARN(message) log_message(LOG_FILE, message, __FILE__, __LINE__)
#define LOG_WARN_FMT(...) log_message_fmt(LOG_FILE, __FILE__, __LINE__, __VA_ARGS__)
#else 
#define LOG_WARN(message) ((void) 0)
#define LOG_WARN_FMT(...) ((void) 0)
#endif 

#if LOG_LEVEL >= 0
#define LOG_ERROR(error) log_error(error, __FILE__, __LINE__)
#define LOG_PANIC(error) log_panic(error, __FILE__, __LINE__)
#else
#define LOG_ERROR(error) ((void) 0)
#define LOG_PANIC(error) ((void) 0)
#endif

#ifdef __cplusplus 
} 
#endif
    
#endif // LOG_H

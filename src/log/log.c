#include "log.h"
#include "alloc.h"

#include <stdio.h>
#include <time.h>
#include <string.h>
#include <stdarg.h>

FILE* LOG_FILE = NULL; 
FILE* ERROR_LOG_FILE = NULL; 

#ifdef __unix__ 

#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>

__attribute__((constructor(101)))
void create_logs_dir() {
    if (mkdir("/tmp/salloc", 0755) != 0) {
        if (errno != EEXIST) {
            perror("mkdir failed");
        }
    }
    if (mkdir("/tmp/salloc/work_logs", 0755) != 0) {
        if (errno != EEXIST) {
            perror("mkdir failed");
        }
    }
    if (mkdir("/tmp/salloc/error_logs", 0755) != 0) {
        if (errno != EEXIST) {
            perror("mkdir failed");
        }
    }
}

__attribute__((constructor(102))) 
static void logs_init() {
    time_t now = time(NULL); 
    struct tm* t = localtime(&now);
    char filename[256]; 
    snprintf(filename, sizeof(filename),
             "/tmp/salloc/work_logs/work_log_%04d-%02d-%02d_%02d-%02d-%02d.log",
             t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
             t->tm_hour, t->tm_min, t->tm_sec);

    LOG_FILE = fopen(filename, "w");
    if (!LOG_FILE) {
        perror("fopen() failed, writing to stderr workflow now!"); 
        LOG_FILE = stderr;
    }
 
#ifdef ERROR_TO_FILE 
 
    snprintf(filename, sizeof(filename),
             "/tmp/salloc/error_logs/error_log_%04d-%02d-%02d_%02d-%02d-%02d.log",
             t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
             t->tm_hour, t->tm_min, t->tm_sec);

    ERROR_LOG_FILE = fopen(filename, "w");
    if (!ERROR_LOG_FILE) {
        perror("fopen() failed, writing to stderr errorflow now!"); 
        ERROR_LOG_FILE = stderr;
    }

#else 

    ERROR_LOG_FILE = stderr; 

#endif 
}

__attribute__((destructor(101))) 
static void logs_deinit() {
    if (LOG_FILE != stderr) {
        fclose(LOG_FILE); 
    } 
    if (ERROR_LOG_FILE != stderr) {
        fclose(ERROR_LOG_FILE); 
    } 
}

#endif  

static Error errors[] = {
    {NO_ERROR, "OK!"}, 
    {ERROR, "There is undefined error!\n"}, 
    {PAGING_ERROR, "Paging error happened!\n"}, 
    {FILE_OPENING_ERROR, "Couldn't open the file!\n"}
}; 

void log_message_fmt(FILE* log_file, const char* file_name, size_t line, const char* fmt,...) {
    fprintf(log_file, "(%s:%zu): ", file_name, line);

    va_list args;
    va_start(args, fmt);
    vfprintf(log_file, fmt, args);
    va_end(args);

    fputc('\n', log_file);
    fflush(log_file); 
}

void log_message(FILE* log_file, const char* str, const char* file_name, size_t line) {
    fprintf(log_file, "(%s:%zu): %s", file_name, line, str); 
    fflush(log_file); 
}  

void log_message_simple_fmt(FILE* log_file, const char* fmt,...) {
    va_list args;
    va_start(args, fmt);
    vfprintf(log_file, fmt, args);
    va_end(args);

    fputc('\n', log_file);
    fflush(log_file); 
}

void log_message_simple(FILE* log_file, const char* str) {
    fprintf(log_file, "%s", str); 
    fflush(log_file); 
}  


void log_error(ErrorCode error, const char* file_name, size_t line) {
    if ((size_t)error >= sizeof(errors)/sizeof(errors[0])) {
        log_message(ERROR_LOG_FILE, "Error with unknown code!\n", file_name, line);
        return ; 
    } 

    log_message(LOG_FILE, errors[error].error_message, file_name, line);  
    log_message(ERROR_LOG_FILE, errors[error].error_message, file_name, line);  
} 

void log_panic(ErrorCode error, const char* file_name, size_t line) {
    log_error(error, file_name, line); 
    abort(); 
} 

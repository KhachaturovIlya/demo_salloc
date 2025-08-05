#ifndef ERROR_H
#define ERROR_H

typedef enum ErrorCode {
    // Общие
    NO_ERROR = 0,
    UNDEFINED_ERROR,
    NULL_POINTER,
    INVALID_ARGUMENT,
    NOT_INITIALIZED,
    OUT_OF_MEMORY,
    UNEXPECTED_BEHAVIOR,
    INIT_FAILED, 

    // Аллокация и память
    ALLOCATION_FAILED,
    DEALLOCATION_FAILED,
    INVALID_BLOCK_ACCESS,
    BLOCK_ALREADY_FREED,
    BLOCK_NOT_FOUND,
    CHUNK_NOT_FOUND,
    CHUNK_NOT_FREED,
    BLOCK_OUT_OF_RANGE,
    ARENA_FULL,

    // Виртуальная память
    VM_RESERVE_FAILED,
    VM_COMMIT_FAILED,
    VM_DECOMMIT_FAILED,
    VM_RELEASE_FAILED,
    VM_PROTECTION_FAILED,
    VM_ADDRESS_ERROR,

    // Файлы и логгирование
    FILE_OPEN_FAILED,
    FILE_WRITE_FAILED,
    FILE_CLOSE_FAILED,
    LOGGING_DISABLED,

    ERROR_COUNT // не использовать как код — только для подсчёта
} ErrorCode;

extern ErrorCode ERROR; 

const char* error_message(ErrorCode code);
void set_last_error(ErrorCode error); 
ErrorCode get_last_error(); 

#endif

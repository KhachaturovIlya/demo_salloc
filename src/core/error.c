#include "error.h"

ErrorCode ERROR = NO_ERROR; 

const char* error_message(ErrorCode code) {
    switch (code) {
        // Общие
        case NO_ERROR:            return "No error.";
        case UNDEFINED_ERROR:     return "Undefined error.";
        case NULL_POINTER:        return "Null pointer encountered.";
        case INVALID_ARGUMENT:    return "Invalid argument passed.";
        case NOT_INITIALIZED:     return "Subsystem or structure is not initialized.";
        case OUT_OF_MEMORY:       return "Out of memory.";
        case UNEXPECTED_BEHAVIOR: return "Unexpected internal behavior.";
        case INIT_FAILED:         return "Initialization failed.";

        // Аллокация и память
        case ALLOCATION_FAILED:     return "Memory allocation failed.";
        case DEALLOCATION_FAILED:   return "Memory deallocation failed.";
        case INVALID_BLOCK_ACCESS:  return "Attempted access to an invalid block.";
        case BLOCK_ALREADY_FREED:   return "Block has already been freed.";
        case BLOCK_NOT_FOUND:       return "Block not found in current context.";
        case CHUNK_NOT_FOUND:       return "Chunk not found.";
        case CHUNK_NOT_FREED:       return "Chunk wasn't freed properly."; 
        case BLOCK_OUT_OF_RANGE:    return "Block offset is outside of allowed range.";
        case ARENA_FULL:            return "Arena has no more room for allocation.";

        // Виртуальная память
        case VM_RESERVE_FAILED:     return "Virtual memory reservation failed.";
        case VM_COMMIT_FAILED:      return "Virtual memory commit failed.";
        case VM_DECOMMIT_FAILED:    return "Virtual memory decommit failed.";
        case VM_RELEASE_FAILED:     return "Virtual memory release failed.";
        case VM_PROTECTION_FAILED:  return "Failed to set memory protection.";
        case VM_ADDRESS_ERROR:      return "Invalid or misaligned memory address.";

        // Файлы и логгирование
        case FILE_OPEN_FAILED:      return "Failed to open file.";
        case FILE_WRITE_FAILED:     return "Failed to write to file.";
        case FILE_CLOSE_FAILED:     return "Failed to close file.";
        case LOGGING_DISABLED:      return "Logging is disabled or not available.";

        case ERROR_COUNT:           return "Invalid error code (internal use).";

        default:                    return "Unknown error code.";
    }
}

ErrorCode get_last_error() {
    ErrorCode ret_error = ERROR; 
    ERROR = NO_ERROR; 
    return ret_error; 
}

void set_last_error(ErrorCode error) {
    ERROR = error; 
}  

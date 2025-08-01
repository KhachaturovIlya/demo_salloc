cmake_minimum_required(VERSION 3.15)
project(my_allocator C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Сборка аллокатора (пример с платформенным vm_*.c)
file(GLOB ALL_SRC_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/src src/*.c)
list(FILTER ALL_SRC_FILES EXCLUDE REGEX "vm_.*\\.c")
set(SRC_FILES "")
foreach(file IN LISTS ALL_SRC_FILES)
    list(APPEND SRC_FILES "src/${file}")
endforeach()

if(WIN32)
    message(STATUS "Building for Windows...")
    list(APPEND SRC_FILES src/vm_windows.c)
elseif(UNIX)
    message(STATUS "Building for Linux...")
    list(APPEND SRC_FILES src/vm_linux.c)
else()
    message(FATAL_ERROR "Unsupported platform")
endif()

add_library(allocator STATIC ${SRC_FILES})
target_include_directories(allocator PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

enable_testing()

find_package(PkgConfig REQUIRED)
pkg_check_modules(CMOCKA REQUIRED cmocka)

add_executable(tests
    tests/all_test.c
#   tests/test_block_table.c
)

target_include_directories(tests PRIVATE ${CMOCKA_INCLUDE_DIRS})
target_link_libraries(tests PRIVATE allocator ${CMOCKA_LIBRARIES})
target_compile_options(tests PRIVATE ${CMOCKA_CFLAGS_OTHER})

add_test(NAME all_tests COMMAND tests)

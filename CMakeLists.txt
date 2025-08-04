cmake_minimum_required(VERSION 3.15)
project(my_allocator C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Уровень логирования
if(LOG_LEVEL)
    add_compile_definitions(LOG_LEVEL=${LOG_LEVEL})
else()  
    add_compile_definitions(LOG_LEVEL=3)
endif()

# Сканируем директории
file(GLOB_RECURSE CORE_SRC     RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/core/*.c)
file(GLOB_RECURSE DEBUG_SRC    RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/debug/*.c)
file(GLOB_RECURSE LOG_SRC      RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/log/*.c)

# Подключаем нужный платформенный файл
if(WIN32)
    message(STATUS "Building for Windows...")
    set(PLATFORM_SRC src/platform/vm_windows.c)
elseif(UNIX)
    message(STATUS "Building for Linux...")
    set(PLATFORM_SRC src/platform/vm_linux.c)
else()
    message(FATAL_ERROR "Unsupported platform")
endif()

# Собираем все исходники в одну переменную
set(SRC_FILES
    ${CORE_SRC}
    ${DEBUG_SRC}
    ${LOG_SRC}
    ${PLATFORM_SRC}
)

# Собираем статическую библиотеку
add_library(allocator STATIC ${SRC_FILES})
target_include_directories(allocator PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_SOURCE_DIR}/src/debug
    ${CMAKE_CURRENT_SOURCE_DIR}/src/log
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform
)

# AddressSanitizer — при необходимости
if(CHECK_LEAK)
    target_compile_options(allocator PRIVATE -fsanitize=address -g)
    target_link_libraries(allocator PRIVATE -fsanitize=address)
endif()

# Включаем тестирование
enable_testing()

# Находим cmocka через pkg-config
find_package(PkgConfig REQUIRED)
pkg_check_modules(CMOCKA REQUIRED cmocka)

# === Тест: all_test.c ===
add_executable(test_all tests/all_test.c)
target_include_directories(test_all PRIVATE ${CMOCKA_INCLUDE_DIRS})
target_link_libraries(test_all PRIVATE allocator ${CMOCKA_LIBRARIES})
target_compile_options(test_all PRIVATE ${CMOCKA_CFLAGS_OTHER})
add_test(NAME all_tests COMMAND $<TARGET_FILE:test_all>)

# === Тест: test_block_table.c ===
add_executable(test_block_table tests/test_block_table.c)
target_include_directories(test_block_table PRIVATE ${CMOCKA_INCLUDE_DIRS})
target_link_libraries(test_block_table PRIVATE allocator ${CMOCKA_LIBRARIES})
target_compile_options(test_block_table PRIVATE ${CMOCKA_CFLAGS_OTHER})
add_test(NAME block_table_tests COMMAND $<TARGET_FILE:test_block_table>)

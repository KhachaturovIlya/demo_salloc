cmake_minimum_required(VERSION 3.15)
project(my_allocator C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Устанавливаем единую папку для бинарников, чтобы избежать проблем с путями
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(LOG_LEVEL)
    add_compile_definitions(LOG_LEVEL=${LOG_LEVEL})
else()  
    add_compile_definitions(LOG_LEVEL=3)
endif()

# Сборка исходников аллокатора, исключая платформенно-зависимые vm_*.c
file(GLOB ALL_SRC_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/src src/*.c)
list(FILTER ALL_SRC_FILES EXCLUDE REGEX "vm_.*\\.c")

set(SRC_FILES "")
foreach(file IN LISTS ALL_SRC_FILES)
    list(APPEND SRC_FILES "src/${file}")
endforeach()

# Подключаем нужный файл под платформу
if(WIN32)
    message(STATUS "Building for Windows...")
    list(APPEND SRC_FILES src/vm_windows.c)
elseif(UNIX)
    message(STATUS "Building for Linux...")
    list(APPEND SRC_FILES src/vm_linux.c)
else()
    message(FATAL_ERROR "Unsupported platform")
endif()

# Собираем статическую библиотеку аллокатора
add_library(allocator STATIC ${SRC_FILES})
target_include_directories(allocator PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(CHECK_LEAK)
    target_compile_options(allocator PRIVATE -fsanitize=address -g)
    target_link_libraries(allocator PRIVATE -fsanitize=address)
endif() 

# Включаем тестирование
enable_testing()

# Находим cmocka через pkg-config
find_package(PkgConfig REQUIRED)
pkg_check_modules(CMOCKA REQUIRED cmocka)

# Тест: all_test.c
add_executable(test_all
    tests/all_test.c
)
target_include_directories(test_all PRIVATE ${CMOCKA_INCLUDE_DIRS})
target_link_libraries(test_all PRIVATE allocator ${CMOCKA_LIBRARIES})
target_compile_options(test_all PRIVATE ${CMOCKA_CFLAGS_OTHER})

add_test(NAME all_tests COMMAND $<TARGET_FILE:test_all>)

# Тест: test_block_table.c
add_executable(test_block_table
    tests/test_block_table.c
)
target_include_directories(test_block_table PRIVATE ${CMOCKA_INCLUDE_DIRS})
target_link_libraries(test_block_table PRIVATE allocator ${CMOCKA_LIBRARIES})
target_compile_options(test_block_table PRIVATE ${CMOCKA_CFLAGS_OTHER})

add_test(NAME block_table_tests COMMAND $<TARGET_FILE:test_block_table>)

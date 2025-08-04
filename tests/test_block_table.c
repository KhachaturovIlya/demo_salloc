#include "../src/alloc.h"
#include "../src/core/table.h"

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <cmocka.h>

static void test_solo_insert(void** state) {
    (void)state; 

    assert_non_null(block_table); 
    
    int num; 
    Chunk chunk; 

    table_insert((uintptr_t) &num, &chunk); 
    assert_ptr_equal(table_find((uintptr_t) &num), &chunk); 

    table_delete((uintptr_t) &num); 
    assert_null(table_find((uintptr_t) &num)); 
} 

static void test_double_key_insert(void** state) {
    (void)state; 

    assert_non_null(block_table); 
    
    int num; 
    Chunk chunk; 

    table_insert((uintptr_t) &num, &chunk); 
    table_insert((uintptr_t) &num, &chunk); 
    assert_ptr_equal(table_find((uintptr_t) &num), &chunk); 

    table_delete((uintptr_t) &num); 
    assert_null(table_find((uintptr_t) &num)); 
} 

static void test_stupid_upsize(void** state) {
    (void)state; 

    assert_non_null(block_table); 
 
    Chunk chunk; 

    for (uintptr_t i = 0; i < 100; i ++) {
        table_insert(i, &chunk);
        assert_non_null(block_table); 
    } 
} 

static void test_find_after_upsize(void** state) {
    (void)state; 

    assert_non_null(block_table); 

    Chunk chunk1, chunk2, chunk3, chunk4; 
    int num1, num2, num3, num4; 

    table_insert((uintptr_t) &num1, &chunk1); 
    table_insert((uintptr_t) &num2, &chunk2); 
    table_insert((uintptr_t) &num3, &chunk3);  
    table_insert((uintptr_t) &num4, &chunk4);

    assert_ptr_equal(table_find((uintptr_t) &num3), &chunk3); 
    assert_ptr_equal(table_find((uintptr_t) &num2), &chunk2); 
    assert_ptr_equal(table_find((uintptr_t) &num4), &chunk4); 
    assert_ptr_equal(table_find((uintptr_t) &num1), &chunk1); 
} 

static void test_hard_stupid_upsize(void** state) {
    (void)state; 

    assert_non_null(block_table); 
 
    Chunk chunk; 

    for (uintptr_t i = 0; i < 1000000; i++) {
        table_insert(i, &chunk);
        assert_non_null(block_table);
    }
} 

static void test_unbelievable_hard_stupid_upsize(void** state) {
    (void)state; 

    assert_non_null(block_table); 
 
    Chunk chunk; 

    for (uintptr_t i = 0; i < 100000000; i++) {
        table_insert(i, &chunk);
        assert_non_null(block_table);
    } 
} 

static void test_hard_find_after_upsize(void** state) {
    (void)state; 

    assert_non_null(block_table); 
 
    Chunk chunk[10000]; 
    int num[10000]; 

    for (uintptr_t i = 0; i < 10000; i++) {
        table_insert((uintptr_t) &num[i], &chunk[i]);
        assert_non_null(block_table);
    }

    for (uintptr_t i = 0; i < 10000; i++) {
        assert_ptr_equal(table_find((uintptr_t) &num[i]), &chunk[i]); 
    } 
} 

int main() {
    const struct CMUnitTest tests[] = {

        cmocka_unit_test(test_solo_insert),
        cmocka_unit_test(test_double_key_insert),
        cmocka_unit_test(test_stupid_upsize),
        cmocka_unit_test(test_hard_stupid_upsize),
        cmocka_unit_test(test_unbelievable_hard_stupid_upsize),
        cmocka_unit_test(test_find_after_upsize), 
        cmocka_unit_test(test_hard_find_after_upsize), 
    }; 
    return cmocka_run_group_tests(tests, NULL, NULL);  
} 

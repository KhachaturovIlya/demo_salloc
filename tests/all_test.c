#include "../src/alloc.h"
#include "../src/core/table.h"
#include "../src/core/arena.h"
#include "../src/core/salloc.h"
#include "../src/debug/dump.h"

#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <cmocka.h>

static void test_init(void** state) {
    (void)state; 
    
    assert_non_null(block_table); 
}

static void test_solo_alloc(void** state) {
    (void)state; 

    assert_non_null(block_table); 

    int* nums = salloc(sizeof(int) * 4);

    assert_non_null(nums); 

    for (size_t i = 0; i < 4; i++) {
        nums[i] = i * i; 
    } 
}  

static void test_full_cycle(void** state) {
    (void)state; 

    assert_non_null(block_table); 

    int* nums = salloc(sizeof(int) * 5);
    nums = ralloc(nums, sizeof(int) * 10); 
    assert_non_null(nums); 
    
    nums = sfree(nums);
    assert_null(nums); 
} 

static void test_zalloc(void** state) {
    (void)state; 

    assert_non_null(block_table); 

    int* nums = zalloc(10, sizeof(int)); 
    for (size_t i = 0; i < 10; i++) {
        assert_int_equal(nums[i], 0); 
    } 
} 

static void test_one_chunk(void** state) {
    (void)state;  

    assert_non_null(block_table); 

    int* nums[BLOCKS_IN_CHUNK]; 

    for (size_t i = 0; i < BLOCKS_IN_CHUNK; i++) {
        nums[i] = salloc(sizeof(int) * 100); 
    } 
    
    for (size_t i = 0; i < BLOCKS_IN_CHUNK; i++) {
        assert_non_null(nums[i]); 
    } 

    for (size_t i = 0; i < BLOCKS_IN_CHUNK; i++) {
        sfree(nums[i]); 
    } 
} 

static void test_many_chunks(void** state) {
    (void)state;  

    assert_non_null(block_table); 

    int* nums[BLOCKS_IN_CHUNK * 10]; 

    for (size_t i = 0; i < BLOCKS_IN_CHUNK * 10; i++) {
        nums[i] = salloc(sizeof(int) * 10); 
    } 
    
    for (size_t i = 0; i < BLOCKS_IN_CHUNK * 10; i++) {
        assert_non_null(nums[i]); 
    } 

    for (size_t i = 0; i < BLOCKS_IN_CHUNK * 10; i++) {
        sfree(nums[i]); 
    } 
} 

static void wave_test(void** state) {
    (void) state; 

    int* nums[BLOCKS_IN_CHUNK * 2]; 

    for (size_t i = 0; i < BLOCKS_IN_CHUNK * 2; i++) {
        nums[i] = salloc(sizeof(int) * 10); 
    } 
    
    for (size_t i = 0; i < BLOCKS_IN_CHUNK * 2; i++) {
        assert_non_null(nums[i]); 
    } 

    for (size_t i = 0; i < BLOCKS_IN_CHUNK * 2; i++) {
        sfree(nums[i]); 
    }  

    for (size_t i = 0; i < BLOCKS_IN_CHUNK * 2; i++) {
        nums[i] = salloc(sizeof(int) * 10); 
    } 
    
    for (size_t i = 0; i < BLOCKS_IN_CHUNK * 2; i++) {
        assert_non_null(nums[i]); 
    } 

    for (size_t i = 0; i < BLOCKS_IN_CHUNK * 2; i++) {
        sfree(nums[i]); 
    }  
    
    for (size_t i = 0; i < BLOCKS_IN_CHUNK * 2; i++) {
        nums[i] = salloc(sizeof(int) * 10); 
    } 
   
    allocator_dump_stats(); 
 
    for (size_t i = 0; i < BLOCKS_IN_CHUNK * 2; i++) {
        assert_non_null(nums[i]); 
    } 

    for (size_t i = 0; i < BLOCKS_IN_CHUNK * 2; i++) {
        sfree(nums[i]); 
    }  
} 

int main() {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_init),
        cmocka_unit_test(test_solo_alloc),
        cmocka_unit_test(test_full_cycle),
        cmocka_unit_test(test_zalloc),
        cmocka_unit_test(test_one_chunk), 
        cmocka_unit_test(test_many_chunks), 
        cmocka_unit_test(wave_test), 
    }; 
    return cmocka_run_group_tests(tests, NULL, NULL);  
} 

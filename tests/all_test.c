#include "../src/alloc.h"
#include "../src/table.h"
#include "../src/arena.h"
#include "../src/salloc.h"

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
    // nums = ralloc(nums, sizeof(int) * 10); 
    nums = sfree(nums); 
} 

int main() {
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(test_init),
        cmocka_unit_test(test_solo_alloc),
        cmocka_unit_test(test_full_cycle),
    }; 
    return cmocka_run_group_tests(tests, NULL, NULL);  
} 

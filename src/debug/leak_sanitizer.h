#ifndef LEAK_SANITIZER_H
#define LEAK_SANITIZER_H

#include "../alloc.h"

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef CHECK_LEAK
    #define SANITIZER_TRACK(ptr_key, block_size) leak_tree_insert(ptr_key, block_size) 
    #define SANITIZER_UNTRACK(ptr_key) leak_tree_remove(ptr_key)
    #define SANITIZER_LEAK() summary_leaks()
#else 
    #define SANITIZER_TRACK(ptr_key, block_size) ((void) 0) 
    #define SANITIZER_UNTRACK(ptr_key) ((void) 0)
    #define SANITIZER_LEAK() ((void) 0)
#endif

typedef struct BlockInfo {
    size_t block_size; 
} BlockInfo;

typedef struct LeakBTreeNode {
    size_t key_count;
    uintptr_t* ptr_keys; 
    BlockInfo* info;
    struct LeakBTreeNode** childrens; 
    bool is_leaf; 
} LeakBTreeNode; 

typedef struct LeakBTree {
    struct LeakBTreeNode* root; 
} LeakBTree;  

void summary_leaks(); 
BlockInfo* leak_tree_search_info(uintptr_t ptr_key);
void leak_tree_insert(uintptr_t ptr_key, size_t block_size); 
void leak_tree_remove(uintptr_t ptr_key); 

#endif

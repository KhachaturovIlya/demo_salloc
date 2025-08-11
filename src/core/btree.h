#ifndef BTREE_H 
#define BTREE_H 

#include "../alloc.h"
#include "chunk.h"

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct BTreeNode {
    int key_count;
    uintptr_t* ptr_keys; 
    Chunk** ptr_info; 
    struct BTreeNode** childrens; 
    bool is_leaf; 
} BTreeNode; 

typedef struct BTree {
    struct BTreeNode* root; 
} BTree; 

extern BTree tree; 

void tree_traverse(); 
BTreeNode* tree_search_node(uintptr_t ptr_key); 
Chunk* tree_search_info(uintptr_t ptr_key);
void tree_insert(uintptr_t ptr_key, Chunk* chunk); 
void tree_remove(uintptr_t ptr_key); 

#endif

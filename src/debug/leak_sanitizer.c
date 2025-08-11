#include "btree.h"
#include "leak_sanitizer.h"
#include "../alloc.h"

#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>

#define PAGES_FOR_NODE 1

extern size_t M;
extern size_t T; 
extern size_t page_size;

LeakBTree leak_tree = {NULL}; 

static void traverse(LeakBTreeNode* node);
static BlockInfo* search_info(LeakBTreeNode* node, uintptr_t ptr_key); 
static int find_key(LeakBTreeNode* node, uintptr_t ptr_key); 
static void insert_non_full(LeakBTreeNode* node, uintptr_t, size_t block_size); 
static void split_child(LeakBTreeNode* node, size_t child_index, LeakBTreeNode* parent); 
static void remove_node(LeakBTreeNode* node, uintptr_t ptr_key); 
static void remove_from_leaf(LeakBTreeNode* node, int index); 
static void remove_from_non_leaf(LeakBTreeNode* node, int index);
static uintptr_t get_predecessor(LeakBTreeNode* node, int index); 
static uintptr_t get_successor(LeakBTreeNode* node, int index); 
static void fill(LeakBTreeNode* node, int index); 
static void borrow_from_prev(LeakBTreeNode* node, int index); 
static void borrow_from_next(LeakBTreeNode* node, int index); 
static void merge(LeakBTreeNode* node, int index);

static LeakBTreeNode* init_node(bool is_leaf) {
    LeakBTreeNode* new_node = vm_reserve(page_size * PAGES_FOR_NODE); 
    if (new_node == NULL) {
        set_last_error(VM_RESERVE_FAILED); 
        return NULL; 
    }
    
    new_node->ptr_keys  = (uintptr_t*)(new_node + 1); 
    new_node->info  = (BlockInfo*)(new_node->ptr_keys + (M - 1)); 
    new_node->childrens = (LeakBTreeNode**)(new_node->info + (M-1)); 
    new_node->is_leaf   = is_leaf; 
    new_node->key_count = 0;

    return new_node; 
}

static void deinit_node(LeakBTreeNode* node) {
    vm_release((void*)node, page_size * PAGES_FOR_NODE);
}

__attribute__((destructor(110)))
static void btree_deinit() {
    //printf("Total memmove size: %lf", MEM_TIME);
}

static int find_key(LeakBTreeNode* node, uintptr_t ptr_key) {
    int left = 0;
    int right = node->key_count;  // right — на один за пределом массива

    while (left < right) {
        int mid = left + (right - left) / 2;
        if (node->ptr_keys[mid] < ptr_key) {
            left = mid + 1;  // смещаем левую границу вправо
        } else {
            right = mid;     // сдвигаем правую границу к mid
        }
    }
    return left;  // left — индекс первого элемента >= ptr_key
}


static void remove_node(LeakBTreeNode* node, uintptr_t ptr_key) {
    int index = find_key(node, ptr_key);

    if (index < node->key_count && node->ptr_keys[index] == ptr_key) {
        if (node->is_leaf) {
            remove_from_leaf(node, index); 
        } else {
            remove_from_non_leaf(node, index); 
        }
    } else {
        if (node->is_leaf) {
            return ; // No such key; 
        }

        bool flag = (index == node->key_count) ? true : false; 

        if (node->childrens[index]->key_count < T) {
            fill(node, index); 
        }

        if (flag && index > node->key_count) {
            remove_node(node->childrens[index-1], ptr_key); 
        } else {
            remove_node(node->childrens[index], ptr_key);
        }
    }
}

static void remove_from_leaf(LeakBTreeNode* node, int index) {
    memmove(node->ptr_keys + index, node->ptr_keys + index + 1, sizeof(uintptr_t) * (node->key_count - index - 1));
    memmove(node->info + index, node->info + index + 1, sizeof(Chunk*) * (node->key_count - index - 1));

    node->key_count -= 1; 
}

static void remove_from_non_leaf(LeakBTreeNode* node, int index) {
    uintptr_t ptr_key = node->ptr_keys[index]; 

    if (node->childrens[index]->key_count >= T) {
        uintptr_t pred = get_predecessor(node, index); 
        node->ptr_keys[index] = pred;
        remove_node(node->childrens[index], pred);  
    } else if (node->childrens[index+1]->key_count >= T) {
        uintptr_t succ = get_successor(node, index); 
        node->ptr_keys[index] = succ; 
        remove_node(node->childrens[index+1], succ);
    } else {
        merge(node, index);
        remove_node(node->childrens[index], ptr_key);
    }
} 

static uintptr_t get_predecessor(LeakBTreeNode* node, int index) {
    LeakBTreeNode* current = node->childrens[index]; 
    while (!current->is_leaf) {
        current = current->childrens[current->key_count]; 
    }
    return current->ptr_keys[current->key_count-1]; 
}

static uintptr_t get_successor(LeakBTreeNode* node, int index) {
    LeakBTreeNode* current = node->childrens[index+1]; 
    while (!current->is_leaf) {
        current = current->childrens[0]; 
    }
    return current->ptr_keys[0];     
}

static void fill(LeakBTreeNode* node, int index) {
    if (index != 0 && node->childrens[index-1]->key_count >= T) {
        borrow_from_prev(node, index); 
    } else if (index != node->key_count && node->childrens[index+1]->key_count >= T) {
        borrow_from_next(node, index); 
    } else {
        if (index != node->key_count) {
            merge(node, index); 
        } else {
            merge(node, index - 1); 
        }
    }
}

static void borrow_from_prev(LeakBTreeNode* node, int index) {
    LeakBTreeNode* child = node->childrens[index]; 
    LeakBTreeNode* sibling = node->childrens[index-1]; 

    memmove(child->ptr_keys + 1, child->ptr_keys, child->key_count * sizeof(uintptr_t));
    memmove(child->info + 1, child->info, child->key_count * sizeof(Chunk*));

    if (!child->is_leaf) {
        memmove(child->childrens + 1, child->childrens, (child->key_count + 1) * sizeof(LeakBTreeNode*));
    }

    child->ptr_keys[0] = node->ptr_keys[index-1];
    child->info[0] = node->info[index-1]; 

    if (!child->is_leaf) {
        child->childrens[0] = sibling->childrens[sibling->key_count];
    }

    node->ptr_keys[index-1] = sibling->ptr_keys[sibling->key_count-1];
    node->info[index-1] = sibling->info[sibling->key_count-1];

    child->key_count += 1;
    sibling->key_count -= 1;
} 

static void borrow_from_next(LeakBTreeNode* node, int index) {
    LeakBTreeNode* child = node->childrens[index]; 
    LeakBTreeNode* sibling = node->childrens[index+1]; 
    
    child->ptr_keys[child->key_count] = node->ptr_keys[index];
    child->info[child->key_count] = node->info[index];

    if (!child->is_leaf) {
        child->childrens[child->key_count+1] = sibling->childrens[0];
    }

    node->ptr_keys[index] = sibling->ptr_keys[0];
    node->info[index] = sibling->info[0];

    memmove(sibling->ptr_keys, sibling->ptr_keys + 1, (sibling->key_count - 1) * sizeof(uintptr_t));
    memmove(sibling->info, sibling->info + 1, (sibling->key_count - 1) * sizeof(Chunk*)); 

    if (!sibling->is_leaf) {
        memmove(sibling->childrens, sibling->childrens + 1, (sibling->key_count) * sizeof(LeakBTreeNode*));
    }

    child->key_count += 1;
    sibling->key_count -= 1;
} 

static void merge(LeakBTreeNode* node, int index) {
    LeakBTreeNode* child = node->childrens[index];
    LeakBTreeNode* sibling = node->childrens[index+1];

    child->ptr_keys[T-1] = node->ptr_keys[index];
    child->info[T-1] = node->info[index];

    memmove(child->ptr_keys + T, sibling->ptr_keys, sibling->key_count * sizeof(uintptr_t));
    memmove(child->info + T, sibling->info, sibling->key_count * sizeof(Chunk*));

    if (!child->is_leaf) {
        memmove(child->childrens + T, sibling->childrens, (sibling->key_count + 1) * sizeof(LeakBTreeNode*));
    }

    memmove(node->ptr_keys + index, node->ptr_keys + index + 1, (node->key_count - index - 1) * sizeof(uintptr_t));
    memmove(node->info + index, node->info + index + 1, (node->key_count - index - 1) * sizeof(Chunk*));

    memmove(node->childrens + index + 1, node->childrens + index + 2, (node->key_count - index) * sizeof(LeakBTreeNode*));

    child->key_count += sibling->key_count + 1; 
    node->key_count  -= 1;

    deinit_node(sibling);
} 

void leak_tree_insert(uintptr_t ptr_key, size_t block_size) {
    if (leak_tree.root == NULL) {
        leak_tree.root = init_node(true);
        leak_tree.root->ptr_keys[0] = ptr_key; 
        leak_tree.root->info[0].block_size = block_size;
        leak_tree.root->key_count = 1;
    } else {
        if (leak_tree.root->key_count == 2 * T - 1) {
            LeakBTreeNode* new_node = init_node(false);

            new_node->childrens[0] = leak_tree.root; 
            split_child(new_node, 0, leak_tree.root);

            size_t i = 0; 
            if (new_node->ptr_keys[0] < ptr_key) {
                i++;
            }
            insert_non_full(new_node->childrens[i], ptr_key, block_size);

            leak_tree.root = new_node;
        } else {
            insert_non_full(leak_tree.root, ptr_key, block_size);
        }
    }
}

static void insert_non_full(LeakBTreeNode* node, uintptr_t ptr_key, size_t block_size) {
    int index = (int)(node->key_count) - 1; 

    if (node->is_leaf) {
        while (index >= 0 && node->ptr_keys[index] > ptr_key) {
            node->ptr_keys[index+1] = node->ptr_keys[index]; 
            node->info[index+1] = node->info[index];
            index -= 1; 
        }

        node->ptr_keys[index+1] = ptr_key; 
        node->info[index+1].block_size = block_size;
        node->key_count += 1; 
    } else {
        while (index >= 0 && node->ptr_keys[index] > ptr_key) {
            index -= 1; 
        }

        if (node->childrens[index+1]->key_count == 2 * T - 1)
        {
            split_child(node, index + 1, node->childrens[index+1]);
            
            if (node->ptr_keys[index+1] < ptr_key) {
                index += 1; 
            }
        }
        insert_non_full(node->childrens[index+1], ptr_key, block_size); 
    }
}

static void split_child(LeakBTreeNode* node, size_t index, LeakBTreeNode* child) {
    LeakBTreeNode* new_child = init_node(child->is_leaf);
    new_child->key_count = T - 1;

    for (size_t j = 0; j < T - 1; j++) {
        new_child->ptr_keys[j] = child->ptr_keys[T+j];
        new_child->info[j] = child->info[T+j];
    }

    if (!child->is_leaf) {
        for (size_t j = 0; j < T; j++) {
            new_child->childrens[j] = child->childrens[T+j];
        }
    }

    child->key_count = T - 1;

    for (int j = (int)node->key_count; j >= (int)index + 1; j--) {
        node->childrens[j+1] = node->childrens[j];
    }

    node->childrens[index+1] = new_child;

    for (int j = (int)(node->key_count) - 1; j >= (int)index; j--) {
        node->ptr_keys[j+1] = node->ptr_keys[j];
        node->info[j+1] = node->info[j];
    }

    node->ptr_keys[index] = child->ptr_keys[T-1];
    node->info[index] = child->info[T-1];

    node->key_count += 1;
}

static LeakBTreeNode* search_node(LeakBTreeNode* node, uintptr_t ptr_key) {
    size_t i = 0;
    while (i < node->key_count && ptr_key > node->ptr_keys[i]) {
        i += 1;
    }

    if (node->ptr_keys[i] == ptr_key) {
        return node;
    }
    if (node->is_leaf) {
        return NULL;
    }

    return search_node(node->childrens[i], ptr_key);

}

static BlockInfo* search_info(LeakBTreeNode* node, uintptr_t ptr_key) {
    if (!node) return NULL;

    int left = 0;
    int right = node->key_count - 1;
    int mid;

    // Бинарный поиск ключа внутри узла
    while (left <= right) {
        mid = left + (right - left) / 2;

        if (node->ptr_keys[mid] == ptr_key) {
            return &node->info[mid];
        } else if (node->ptr_keys[mid] < ptr_key) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }

    if (node->is_leaf) {
        return NULL;  // Ключ не найден и это лист
    } else {
        return search_info(node->childrens[left], ptr_key);
    }
}

void leak_tree_remove(uintptr_t ptr_key) {
    if (!leak_tree.root) {
        return ; // Tree empty!
    }

    remove_node(leak_tree.root, ptr_key);
    if (leak_tree.root->key_count == 0) {
        LeakBTreeNode* tmp = leak_tree.root;
        if (leak_tree.root->is_leaf) { 
            leak_tree.root = NULL; 
        } else {
            leak_tree.root = leak_tree.root->childrens[0];
        }

        deinit_node(tmp);
    } 
}

static void leak_traverse(LeakBTreeNode* node, size_t* leaks_count, size_t* leaks_size) {
    for (int i = 0; i < node->key_count; i++) {
        *leaks_count += 1;
        *leaks_size  += node->info[i].block_size;
        printf("Find block %zu leak with size %zu.\n", (size_t)node->ptr_keys[i], node->info[i].block_size);
    } 
 
    if (!node->is_leaf) {
        for (int i = 0; i <= node->key_count; i++) {
            leak_traverse(node->childrens[i], leaks_count, leaks_size);
        }
    }
}

void summary_leaks() {
    size_t leaks_count = 0;
    size_t leaks_size = 0;

    printf("\n================LEAK=SANITIZER=================\n");
    printf("\nLeak sanitizer: summary of memory leaks:\n");

    leak_traverse(leak_tree.root, &leaks_count, &leaks_size);  

    if (leaks_count == 0) {
        printf("  No memory leaks detected.\n");
    } else {
        printf("Total leaks: %zu blocks, %zu bytes.\n", leaks_count, leaks_size);
    }
}

BlockInfo* leak_tree_search_info(uintptr_t ptr_key) {
    return (leak_tree.root == NULL) ? NULL : search_info(leak_tree.root, ptr_key);
}

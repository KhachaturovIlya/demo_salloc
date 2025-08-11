#include "btree.h"
#include "../alloc.h"

#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>

#define PAGES_FOR_NODE 1

#define MEMMOVE(to, from, size)     start_memmove = clock(); \
                                    memmove(to, from, size); \
                                    end_memmove = clock(); \
                                    MEM_TIME += (double)(end_memmove - start_memmove) / CLOCKS_PER_SEC;

static clock_t start_memmove; 
static clock_t end_memmove;
static double MEM_TIME = 0;

size_t M, T;
size_t page_size;
BTree tree = {NULL}; 

static void traverse(BTreeNode* node);
static BTreeNode* search_node(BTreeNode* node, uintptr_t ptr_key); 
static Chunk* search_info(BTreeNode* node, uintptr_t ptr_key); 
static int find_key(BTreeNode* node, uintptr_t ptr_key); 
static void insert_non_full(BTreeNode* node, uintptr_t, Chunk* chunk); 
static void split_child(BTreeNode* node, size_t child_index, BTreeNode* parent); 
static void remove_node(BTreeNode* node, uintptr_t ptr_key); 
static void remove_from_leaf(BTreeNode* node, int index); 
static void remove_from_non_leaf(BTreeNode* node, int index);
static uintptr_t get_predecessor(BTreeNode* node, int index); 
static uintptr_t get_successor(BTreeNode* node, int index); 
static void fill(BTreeNode* node, int index); 
static void borrow_from_prev(BTreeNode* node, int index); 
static void borrow_from_next(BTreeNode* node, int index); 
static void merge(BTreeNode* node, int index);

static BTreeNode* init_node(bool is_leaf) {
    BTreeNode* new_node = vm_reserve(page_size * PAGES_FOR_NODE); 
    if (new_node == NULL) {
        set_last_error(VM_RESERVE_FAILED); 
        return NULL; 
    }
    
    new_node->ptr_keys  = (uintptr_t*)(new_node + 1); 
    new_node->ptr_info  = (Chunk**)(new_node->ptr_keys + (M - 1)); 
    new_node->childrens = (BTreeNode**)(new_node->ptr_info + (M-1)); 
    new_node->is_leaf   = is_leaf; 
    new_node->key_count = 0;

    return new_node; 
}

static void deinit_node(BTreeNode* node) {
    vm_release((void*)node, page_size * PAGES_FOR_NODE);
}

__attribute__((constructor(103)))
static void btree_stat_init() {
    page_size = get_page_size(); 
    M = (PAGES_FOR_NODE * page_size - sizeof(BTreeNode*) - sizeof(BTreeNode)) /
        (sizeof(BTreeNode*) + sizeof(uintptr_t) * 2); 

    M = ((M + 1) / 2 != M / 2) ? M - 1 : M; // Делаем M - чётным.
    T = M / 2; 
}

__attribute__((destructor(110)))
static void btree_deinit() {
    //printf("Total memmove size: %lf", MEM_TIME);
}

static int find_key(BTreeNode* node, uintptr_t ptr_key) {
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


static void remove_node(BTreeNode* node, uintptr_t ptr_key) {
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

static void remove_from_leaf(BTreeNode* node, int index) {
    memmove(node->ptr_keys + index, node->ptr_keys + index + 1, sizeof(uintptr_t) * (node->key_count - index - 1));
    memmove(node->ptr_info + index, node->ptr_info + index + 1, sizeof(Chunk*) * (node->key_count - index - 1));

    node->key_count -= 1; 
}

static void remove_from_non_leaf(BTreeNode* node, int index) {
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

static uintptr_t get_predecessor(BTreeNode* node, int index) {
    BTreeNode* current = node->childrens[index]; 
    while (!current->is_leaf) {
        current = current->childrens[current->key_count]; 
    }
    return current->ptr_keys[current->key_count-1]; 
}

static uintptr_t get_successor(BTreeNode* node, int index) {
    BTreeNode* current = node->childrens[index+1]; 
    while (!current->is_leaf) {
        current = current->childrens[0]; 
    }
    return current->ptr_keys[0];     
}

static void fill(BTreeNode* node, int index) {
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

static void borrow_from_prev(BTreeNode* node, int index) {
    BTreeNode* child = node->childrens[index]; 
    BTreeNode* sibling = node->childrens[index-1]; 

    memmove(child->ptr_keys + 1, child->ptr_keys, child->key_count * sizeof(uintptr_t));
    memmove(child->ptr_info + 1, child->ptr_info, child->key_count * sizeof(Chunk*));

    if (!child->is_leaf) {
        memmove(child->childrens + 1, child->childrens, (child->key_count + 1) * sizeof(BTreeNode*));
    }

    child->ptr_keys[0] = node->ptr_keys[index-1];
    child->ptr_info[0] = node->ptr_info[index-1]; 

    if (!child->is_leaf) {
        child->childrens[0] = sibling->childrens[sibling->key_count];
    }

    node->ptr_keys[index-1] = sibling->ptr_keys[sibling->key_count-1];
    node->ptr_info[index-1] = sibling->ptr_info[sibling->key_count-1];

    child->key_count += 1;
    sibling->key_count -= 1;
} 

static void borrow_from_next(BTreeNode* node, int index) {
    BTreeNode* child = node->childrens[index]; 
    BTreeNode* sibling = node->childrens[index+1]; 
    
    child->ptr_keys[child->key_count] = node->ptr_keys[index];
    child->ptr_info[child->key_count] = node->ptr_info[index];

    if (!child->is_leaf) {
        child->childrens[child->key_count+1] = sibling->childrens[0];
    }

    node->ptr_keys[index] = sibling->ptr_keys[0];
    node->ptr_info[index] = sibling->ptr_info[0];

    memmove(sibling->ptr_keys, sibling->ptr_keys + 1, (sibling->key_count - 1) * sizeof(uintptr_t));
    memmove(sibling->ptr_info, sibling->ptr_info + 1, (sibling->key_count - 1) * sizeof(Chunk*)); 

    if (!sibling->is_leaf) {
        memmove(sibling->childrens, sibling->childrens + 1, (sibling->key_count) * sizeof(BTreeNode*));
    }

    child->key_count += 1;
    sibling->key_count -= 1;
} 

static void merge(BTreeNode* node, int index) {
    BTreeNode* child = node->childrens[index];
    BTreeNode* sibling = node->childrens[index+1];

    child->ptr_keys[T-1] = node->ptr_keys[index];
    child->ptr_info[T-1] = node->ptr_info[index];

    memmove(child->ptr_keys + T, sibling->ptr_keys, sibling->key_count * sizeof(uintptr_t));
    memmove(child->ptr_info + T, sibling->ptr_info, sibling->key_count * sizeof(Chunk*));

    if (!child->is_leaf) {
        memmove(child->childrens + T, sibling->childrens, (sibling->key_count + 1) * sizeof(BTreeNode*));
    }

    memmove(node->ptr_keys + index, node->ptr_keys + index + 1, (node->key_count - index - 1) * sizeof(uintptr_t));
    memmove(node->ptr_info + index, node->ptr_info + index + 1, (node->key_count - index - 1) * sizeof(Chunk*));

    memmove(node->childrens + index + 1, node->childrens + index + 2, (node->key_count - index) * sizeof(BTreeNode*));

    child->key_count += sibling->key_count + 1; 
    node->key_count  -= 1;

    deinit_node(sibling);
} 

void tree_insert(uintptr_t ptr_key, Chunk* chunk) {
    if (tree.root == NULL) {
        tree.root = init_node(true);
        tree.root->ptr_keys[0] = ptr_key; 
        tree.root->ptr_info[0] = chunk;
        tree.root->key_count = 1;
    } else {
        if (tree.root->key_count == 2 * T - 1) {
            BTreeNode* new_node = init_node(false);

            new_node->childrens[0] = tree.root; 
            split_child(new_node, 0, tree.root);

            size_t i = 0; 
            if (new_node->ptr_keys[0] < ptr_key) {
                i++;
            }
            insert_non_full(new_node->childrens[i], ptr_key, chunk);

            tree.root = new_node;
        } else {
            insert_non_full(tree.root, ptr_key, chunk);
        }
    }
}

static void insert_non_full(BTreeNode* node, uintptr_t ptr_key, Chunk* chunk) {
    int index = (int)(node->key_count) - 1; 

    if (node->is_leaf) {
        while (index >= 0 && node->ptr_keys[index] > ptr_key) {
            node->ptr_keys[index+1] = node->ptr_keys[index]; 
            node->ptr_info[index+1] = node->ptr_info[index];
            index -= 1; 
        }

        node->ptr_keys[index+1] = ptr_key; 
        node->ptr_info[index+1] = chunk;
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
        insert_non_full(node->childrens[index+1], ptr_key, chunk); 
    }
}

static void split_child(BTreeNode* node, size_t index, BTreeNode* child) {
    BTreeNode* new_child = init_node(child->is_leaf);
    new_child->key_count = T - 1;

    for (size_t j = 0; j < T - 1; j++) {
        new_child->ptr_keys[j] = child->ptr_keys[T+j];
        new_child->ptr_info[j] = child->ptr_info[T+j];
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
        node->ptr_info[j+1] = node->ptr_info[j];
    }

    node->ptr_keys[index] = child->ptr_keys[T-1];
    node->ptr_info[index] = child->ptr_info[T-1];

    node->key_count += 1;
}

static void traverse(BTreeNode* node) {
    size_t i; 
    for (i = 0; i < node->key_count; i++) {
        if (!node->is_leaf) {
            traverse(node->childrens[i]);
        }
        fprintf(stdout, " %zu", (size_t)node->ptr_keys[i]); 
    }

    if (!node->is_leaf) {
        traverse(node->childrens[i]);
    }
}

static BTreeNode* search_node(BTreeNode* node, uintptr_t ptr_key) {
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

static Chunk* search_info(BTreeNode* node, uintptr_t ptr_key) {
    if (!node) return NULL;

    int left = 0;
    int right = node->key_count - 1;
    int mid;

    // Бинарный поиск ключа внутри узла
    while (left <= right) {
        mid = left + (right - left) / 2;

        if (node->ptr_keys[mid] == ptr_key) {
            return node->ptr_info[mid];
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

void tree_remove(uintptr_t ptr_key) {
    if (!tree.root) {
        return ; // Tree empty!
    }

    remove_node(tree.root, ptr_key);
    if (tree.root->key_count == 0) {
        BTreeNode* tmp = tree.root;
        if (tree.root->is_leaf) { 
            tree.root = NULL; 
        } else {
            tree.root = tree.root->childrens[0];
        }

        deinit_node(tmp);
    } 
}

void tree_traverse() {
    if (tree.root != NULL) { traverse(tree.root); }
}

BTreeNode* tree_search_node(uintptr_t ptr_key) {
    return (tree.root == NULL) ? NULL : search_node(tree.root, ptr_key);
}

Chunk* tree_search_info(uintptr_t ptr_key) {
    return (tree.root == NULL) ? NULL : search_info(tree.root, ptr_key);
}

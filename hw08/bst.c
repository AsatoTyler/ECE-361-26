#include <stdlib.h>
#include "bst.h"

/* Node struct ported from Tutorials Point's BinarySearchTree.c */
struct node {
    int data;
    struct node *leftChild;
    struct node *rightChild;
};

/* Tree wrapper struct replacing the original's global 'root' pointer */
struct bst {
    struct node *root;
    size_t size;
};

/* New helper for bst_destroy (original had no free/cleanup) */
static void destroy_nodes(struct node *n) {
    if (!n) return;
    destroy_nodes(n->leftChild);
    destroy_nodes(n->rightChild);
    free(n);
}

/* New helper for bst_height (original had no height function) */
static size_t node_height(const struct node *n) {
    if (!n) return 0;
    size_t left_h = node_height(n->leftChild);
    size_t right_h = node_height(n->rightChild);
    return 1 + (left_h > right_h ? left_h : right_h);
}

/* New ADT constructor (replaces global 'struct node *root = NULL;') */
bst_t *bst_create(void) {
    bst_t *t = malloc(sizeof(bst_t));
    if (!t) return NULL;

    t->root = NULL;
    t->size = 0;
    return t;
}

/* New ADT destructor (original BinarySearchTree.c never freed memory) */
void bst_destroy(bst_t *t) {
    if (!t) return;
    destroy_nodes(t->root);
    free(t);
}

/* Ported from insert() in BinarySearchTree.c */
int bst_insert(bst_t *t, int key) {
    if (!t) return -1;

    struct node *tempNode = malloc(sizeof(struct node));
    if (!tempNode) return -1;

    tempNode->data = key;
    tempNode->leftChild = NULL;
    tempNode->rightChild = NULL;

    /* If tree is empty */
    if (t->root == NULL) {
        t->root = tempNode;
        t->size++;
        return 0;
    }

    struct node *current = t->root;
    struct node *parent = NULL;

    while (1) {
        parent = current;

        /* Smaller keys go left; equal or greater keys go right */
        if (key < parent->data) {
            current = current->leftChild;
            if (current == NULL) {
                parent->leftChild = tempNode;
                t->size++;
                return 0;
            }
        } else {
            current = current->rightChild;
            if (current == NULL) {
                parent->rightChild = tempNode;
                t->size++;
                return 0;
            }
        }
    }
}

/* Ported from search() in BinarySearchTree.c (fixed NULL root dereference) */
bool bst_contains(const bst_t *t, int key, size_t *visits) {
    if (visits) *visits = 0;
    if (!t) return false;

    struct node *current = t->root;

    while (current != NULL) {
        if (visits) (*visits)++;

        if (current->data == key) {
            return true;
        } else if (current->data > key) {
            current = current->leftChild;
        } else {
            current = current->rightChild;
        }
    }

    return false;
}

/* New ADT accessor (original did not track size) */
size_t bst_size(const bst_t *t) {
    if (!t) return 0;
    return t->size;
}

/* New ADT accessor (original did not compute height) */
size_t bst_height(const bst_t *t) {
    if (!t) return 0;
    return node_height(t->root);
}
#ifndef BST_H
#define BST_H

#include <stdbool.h>
#include <stddef.h>

/* Opaque type declaration for the binary search tree */
typedef struct bst bst_t;

/*
 * bst_create
 * Takes: void
 * Returns: A pointer to a new, empty binary search tree, or NULL if memory runs out.
 * Assumes: The caller owns the returned tree and will eventually call bst_destroy().
 */
bst_t *bst_create(void);

/*
 * bst_destroy
 * Takes: A pointer to the tree 't'.
 * Returns: void
 * Assumes: Frees every node in the tree and the tree struct itself.
 *          If 't' is NULL, does nothing.
 */
void bst_destroy(bst_t *t);

/*
 * bst_insert
 * Takes: A pointer to the tree 't' and an integer 'key' to insert.
 * Returns: 0 on success, or -1 if 't' is NULL or memory allocation fails.
 * Assumes: Smaller keys go left, and equal or greater keys go right (duplicates are kept).
 *          If insertion fails, the tree is left unchanged.
 */
int bst_insert(bst_t *t, int key);

/*
 * bst_contains
 * Takes: A const pointer to the tree 't', an integer 'key' to search for,
 *        and an optional pointer 'visits' to record node comparisons.
 * Returns: true if 'key' is in the tree, false otherwise. Returns false if 't' is NULL.
 * Assumes: If 'visits' is not NULL, *visits is set to the number of nodes compared
 *          (or 0 if 't' is NULL). 'visits' may be NULL.
 */
bool bst_contains(const bst_t *t, int key, size_t *visits);

/*
 * bst_size
 * Takes: A const pointer to the tree 't'.
 * Returns: The number of keys currently stored in the tree, or 0 if 't' is NULL.
 * Assumes: 't' is a valid tree pointer or NULL.
 */
size_t bst_size(const bst_t *t);

/*
 * bst_height
 * Takes: A const pointer to the tree 't'.
 * Returns: The number of nodes on the longest path from the root down
 *          (0 for an empty tree or NULL, 1 for a single-node tree).
 * Assumes: 't' is a valid tree pointer or NULL.
 */
size_t bst_height(const bst_t *t);

#endif
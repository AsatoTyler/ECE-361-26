#include <stdio.h>
#include <stdlib.h>
#include "../bst.h"

static int passes = 0;
static int fails = 0;

static void check(bool condition, const char *test_name) {
    if (condition) {
        printf("PASS: %s\n", test_name);
        passes++;
    } else {
        printf("FAIL: %s\n", test_name);
        fails++;
    }
}

int main(void) {
    size_t visits = 999;

    /* 1. The input that crashes the faithful port: searching an empty tree */
    bst_t *empty = bst_create();
    bool found = bst_contains(empty, 42, &visits);
    check(!found && visits == 0, "Search on empty tree returns false with 0 visits");
    check(bst_size(empty) == 0 && bst_height(empty) == 0, "Empty tree has size 0 and height 0");
    bst_destroy(empty);

    /* 2. The original's seven keys: 27 14 35 10 19 31 42 */
    bst_t *orig = bst_create();
    int keys[] = {27, 14, 35, 10, 19, 31, 42};
    for (size_t i = 0; i < 7; i++) {
        bst_insert(orig, keys[i]);
    }
    check(bst_size(orig) == 7, "Original 7 keys: size is 7");
    check(bst_height(orig) == 3, "Original 7 keys: height is 3");

    found = bst_contains(orig, 31, &visits);
    check(found && visits == 3, "Original 7 keys: 31 found in 3 visits");

    found = bst_contains(orig, 15, &visits);
    check(!found && visits == 3, "Original 7 keys: 15 not found in 3 visits");

    /* Verify visits == NULL is handled safely */
    check(bst_contains(orig, 27, NULL), "Search with NULL visits pointer works");

    /* 3. Destroying a full tree */
    bst_destroy(orig);
    check(true, "Destroyed full tree without crashing");

    /* 4. Duplicate key is kept (size 2, goes right) */
    bst_t *dup = bst_create();
    bst_insert(dup, 10);
    bst_insert(dup, 10);
    check(bst_size(dup) == 2, "Duplicate key is kept (size 2)");
    check(bst_height(dup) == 2, "Duplicate key increases height to 2");
    bst_destroy(dup);

    /* 5. Keys inserted in increasing order give height == count */
    bst_t *inc = bst_create();
    for (int i = 1; i <= 10; i++) {
        bst_insert(inc, i);
    }
    check(bst_size(inc) == 10 && bst_height(inc) == 10, "Increasing order: height equals number of keys");
    bst_destroy(inc);

    /* 6. NULL tree arguments */
    visits = 999;
    check(bst_insert(NULL, 5) == -1, "Insert handles NULL");
    check(!bst_contains(NULL, 5, &visits) && visits == 0, "Contains handles NULL");
    check(bst_size(NULL) == 0, "Size handles NULL");
    check(bst_height(NULL) == 0, "Height handles NULL");
    bst_destroy(NULL);
    check(true, "Destroy handles NULL");

    printf("\nTest Summary: %d Passed, %d Failed\n", passes, fails);
    return (fails > 0) ? 1 : 0;
}
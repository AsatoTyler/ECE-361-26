#include <stdio.h>
#include <stdlib.h>
#include "bst.h"

int main(void) {
    bst_t *t = bst_create();
    if (!t) {
        return 1;
    }

    int val;
    int rc;

    while ((rc = scanf("%d", &val)) == 1) {
        if (bst_insert(t, val) != 0) {
            bst_destroy(t);
            return 1;
        }
    }

    /* scanf returns 0 if it encounters non-numeric input before EOF */
    if (rc == 0) {
        printf("not a number after %zu values\n", bst_size(t));
        bst_destroy(t);
        return 1;
    }

    if (bst_size(t) == 0) {
        printf("empty tree\n");
    } else {
        printf("n %zu, height %zu\n", bst_size(t), bst_height(t));
    }

    bst_destroy(t);
    return 0;
}
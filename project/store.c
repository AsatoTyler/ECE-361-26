#include "store.h"
#include <stdlib.h>

struct node {
    record_t rec;
    struct node *left;
    struct node *right;
};

struct store {
    struct node *root;
    size_t count;
};

static int key_rh(float rh_pct) {
    return (int)rh_pct;
}

int record_compare(const record_t *a, const record_t *b) {
    int ka = key_rh(a->reading.rh_pct);
    int kb = key_rh(b->reading.rh_pct);
    if (ka < kb) return -1;
    if (ka > kb) return 1;
    return 0;
}

static void free_nodes(struct node *n) {
    if (n == NULL) {
        return;
    }
    free_nodes(n->left);
    free_nodes(n->right);
    free(n);
}

static void walk_inorder(const struct node *n,
                         void (*callback)(const record_t *, void *),
                         void *ctx) {
    if (n == NULL) {
        return;
    }
    walk_inorder(n->left, callback, ctx);
    callback(&n->rec, ctx);
    walk_inorder(n->right, callback, ctx);
}

static size_t node_height(const struct node *n) {
    if (n == NULL) {
        return 0;
    }
    size_t lh = node_height(n->left);
    size_t rh = node_height(n->right);
    return 1 + (lh > rh ? lh : rh);
}

store_t *store_create(void) {
    store_t *s = malloc(sizeof(store_t));
    if (s == NULL) {
        return NULL;
    }
    s->root = NULL;
    s->count = 0;
    return s;
}

void store_destroy(store_t *s) {
    if (s == NULL) {
        return;
    }
    free_nodes(s->root);
    free(s);
}

int store_insert(store_t *s, const record_t *rec) {
    if (s == NULL || rec == NULL) {
        return -1;
    }

    struct node *fresh = malloc(sizeof(struct node));
    if (fresh == NULL) {
        return -1;
    }
    fresh->rec = *rec;
    fresh->left = NULL;
    fresh->right = NULL;

    if (s->root == NULL) {
        s->root = fresh;
        s->count++;
        return 0;
    }

    int k = key_rh(rec->reading.rh_pct);
    struct node *cur = s->root;

    for (;;) {
        if (k < key_rh(cur->rec.reading.rh_pct)) {
            if (cur->left == NULL) {
                cur->left = fresh;
                break;
            }
            cur = cur->left;
        } else {
            // Equal or greater keys go right
            if (cur->right == NULL) {
                cur->right = fresh;
                break;
            }
            cur = cur->right;
        }
    }

    s->count++;
    return 0;
}

const record_t *store_find_by_key(const store_t *s, float rh_target) {
    if (s == NULL) {
        return NULL;
    }

    int target = key_rh(rh_target);
    const struct node *cur = s->root;

    while (cur != NULL) {
        int cur_k = key_rh(cur->rec.reading.rh_pct);
        if (target == cur_k) {
            return &cur->rec;
        } else if (target < cur_k) {
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }

    return NULL;
}

void store_walk(const store_t *s,
                void (*callback)(const record_t *, void *),
                void *ctx) {
    if (s == NULL || callback == NULL) {
        return;
    }
    walk_inorder(s->root, callback, ctx);
}

size_t store_count(const store_t *s) {
    if (s == NULL) {
        return 0;
    }
    return s->count;
}

size_t store_height(const store_t *s) {
    if (s == NULL) {
        return 0;
    }
    return node_height(s->root);
}
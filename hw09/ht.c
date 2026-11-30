#include "ht.h"

#include <stdlib.h>

typedef struct node {
    int key;
    size_t count;
    struct node *next;
} node_t;

struct ht {
    node_t **buckets;
    size_t nbuckets;
    size_t size;
};

static size_t bucket_index(const ht_t *t, int key) {
    return (size_t)key % t->nbuckets;
}

ht_t *ht_create(size_t nbuckets) {
    if (nbuckets == 0) {
        return NULL;
    }

    ht_t *t = malloc(sizeof(*t));
    if (t == NULL) {
        return NULL;
    }

    t->buckets = calloc(nbuckets, sizeof(*t->buckets));
    if (t->buckets == NULL) {
        free(t);
        return NULL;
    }

    t->nbuckets = nbuckets;
    t->size = 0;
    return t;
}

void ht_destroy(ht_t *t) {
    if (t == NULL) {
        return;
    }

    for (size_t i = 0; i < t->nbuckets; i++) {
        node_t *curr = t->buckets[i];
        while (curr != NULL) {
            node_t *next = curr->next;
            free(curr);
            curr = next;
        }
    }

    free(t->buckets);
    free(t);
}

int ht_add(ht_t *t, int key) {
    if (t == NULL) {
        return -1;
    }

    size_t idx = bucket_index(t, key);
    for (node_t *curr = t->buckets[idx]; curr != NULL; curr = curr->next) {
        if (curr->key == key) {
            curr->count++;
            return 0;
        }
    }

    node_t *n = malloc(sizeof(*n));
    if (n == NULL) {
        return -1;
    }

    n->key = key;
    n->count = 1;
    n->next = t->buckets[idx];
    t->buckets[idx] = n;
    t->size++;
    return 0;
}

size_t ht_count(const ht_t *t, int key) {
    if (t == NULL) {
        return 0;
    }

    size_t idx = bucket_index(t, key);
    for (node_t *curr = t->buckets[idx]; curr != NULL; curr = curr->next) {
        if (curr->key == key) {
            return curr->count;
        }
    }

    return 0;
}

size_t ht_size(const ht_t *t) {
    if (t == NULL) {
        return 0;
    }
    return t->size;
}

size_t ht_longest_chain(const ht_t *t) {
    if (t == NULL) {
        return 0;
    }

    size_t longest = 0;
    for (size_t i = 0; i < t->nbuckets; i++) {
        size_t len = 0;
        for (node_t *curr = t->buckets[i]; curr != NULL; curr = curr->next) {
            len++;
        }
        if (len > longest) {
            longest = len;
        }
    }

    return longest;
}
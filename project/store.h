#ifndef STORE_H
#define STORE_H

#include <stddef.h>
#include <stdint.h>
#include "fsm.h"
#include "sensor.h"

typedef struct {
    reading_t reading;
    state_t state;
    uint32_t status_word;
} record_t;

typedef struct store store_t;

// Compares two records by 1%-quantized relative humidity (Key K4).
// Returns < 0 if a < b, 0 if equal, > 0 if a > b.
int record_compare(const record_t *a, const record_t *b);

// Takes: nothing.
// Returns: a new, empty store_t, or NULL if memory runs out.
store_t *store_create(void);

// Takes: pointer to store_t (may be NULL).
// Returns: nothing. Frees all nodes and the store itself.
void store_destroy(store_t *s);

// Takes: pointer to store_t and pointer to a record_t to copy in.
// Returns: 0 on success, or -1 if s or rec is NULL or memory runs out.
// Keys by 1%-quantized rh_pct; smaller keys go left, equal or greater go right.
int store_insert(store_t *s, const record_t *rec);

// Takes: pointer to store_t and a target humidity value.
// Returns: pointer to the first matching record_t (by 1%-quantized rh_pct), or NULL.
const record_t *store_find_by_key(const store_t *s, float rh_target);

// Takes: pointer to store_t, callback function, and user context pointer `ctx`.
// Performs an in-order traversal, calling callback(&rec, ctx) for each record.
void store_walk(const store_t *s, void (*callback)(const record_t *, void *), void *ctx);

// Takes: pointer to store_t (may be NULL).
// Returns: number of stored records, or 0 if s is NULL.
size_t store_count(const store_t *s);

// Takes: pointer to store_t (may be NULL).
// Returns: height of the BST (0 if empty or NULL, 1 for a single node).
size_t store_height(const store_t *s);

#endif
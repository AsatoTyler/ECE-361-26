#ifndef AUX_H
#define AUX_H

#include <stddef.h>

#define AUX_START 4

typedef struct aux aux_t;

// Takes: nothing.
// Returns: a new, empty aux_t with room for AUX_START readings, or NULL on OOM.
aux_t *aux_create(void);

// Takes: pointer to aux_t (may be NULL).
// Returns: nothing. Frees all memory owned by `a`.
void aux_destroy(aux_t *a);

// Takes: pointer to aux_t and a humidity reading `rh_pct`.
// Returns: 0 on success, or -1 if `a` is NULL or memory runs out (leaving `a` unchanged).
// Keeps the internal array sorted in ascending order, doubling capacity when full.
int aux_insert(aux_t *a, float rh_pct);

// Takes: pointer to aux_t (may be NULL).
// Returns: number of readings stored, or 0 if `a` is NULL.
size_t aux_count(const aux_t *a);

// Takes: pointer to aux_t (may be NULL).
// Returns: current allocated capacity, or 0 if `a` is NULL.
size_t aux_capacity(const aux_t *a);

// Takes: pointer to aux_t and a threshold (e.g., 95.0f).
// Returns: number of stored readings strictly greater than `threshold`,
//          computed via binary search. Returns 0 if `a` is NULL or empty.
size_t aux_count_above(const aux_t *a, float threshold);

#endif
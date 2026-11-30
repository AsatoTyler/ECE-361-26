#ifndef HT_H
#define HT_H

#include <stddef.h>

typedef struct ht ht_t;

/*
Creates a new, empty hash table with the given number of buckets.
Takes:   nbuckets - number of buckets in the table.
Returns: pointer to the new table, or NULL if nbuckets is 0 or allocation fails.
Assumes: caller will eventually free the returned table with ht_destroy().
 */
ht_t *ht_create(size_t nbuckets);

/*
Frees all nodes, the bucket array, and the hash table itself.
Takes:   t - pointer to the hash table (may be NULL).
Returns: nothing.
Assumes: t was created by ht_create() or is NULL; t is not used after this call.
*/
void ht_destroy(ht_t *t);

/*
Increments the count for key, inserting a new node at the front of its bucket
chain with count 1 if key is not yet present.
Takes:   t   - pointer to the hash table (may be NULL).
         key - non-negative integer key to add.
Returns: 0 on success, or -1 if t is NULL or memory allocation fails
         (leaving the table unchanged).
Assumes: key >= 0.
*/
int ht_add(ht_t *t, int key);

/*
Looks up how many times key has been added to the table.
Takes:   t   - pointer to the hash table (may be NULL).
         key - non-negative integer key to look up.
Returns: the count for key, or 0 if key was never added or t is NULL.
Assumes: key >= 0.
*/
size_t ht_count(const ht_t *t, int key);

/*
Returns the number of distinct keys currently stored in the table.
Takes:   t - pointer to the hash table (may be NULL).
Returns: number of unique keys, or 0 if t is NULL.
Assumes: nothing.
*/
size_t ht_size(const ht_t *t);

/*
Computes the length of the longest bucket chain in the table.
Takes:   t - pointer to the hash table (may be NULL).
Returns: number of nodes in the longest chain, or 0 if t is empty or NULL.
Assumes: nothing.
*/
size_t ht_longest_chain(const ht_t *t);

#endif
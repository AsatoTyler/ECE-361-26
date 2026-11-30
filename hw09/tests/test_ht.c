#include "ht.h"

#include <stdio.h>
#include <stdlib.h>

static int failures = 0;

static void report(const char *name, int passed) {
    if (passed) {
        printf("PASS: %s\n", name);
    } else {
        printf("FAIL: %s\n", name);
        failures++;
    }
}

static void test_zero_buckets(void) {
    ht_t *t = ht_create(0);
    report("zero buckets returns NULL", t == NULL);
}

static void test_empty_table(void) {
    ht_t *t = ht_create(10);
    int ok = (t != NULL) &&
             (ht_size(t) == 0) &&
             (ht_longest_chain(t) == 0) &&
             (ht_count(t, 0) == 0) &&
             (ht_count(t, 42) == 0);
    ht_destroy(t);
    report("empty table properties", ok);
}

static void test_single_key_repeated(void) {
    ht_t *t = ht_create(10);
    int ok = (t != NULL) &&
             (ht_add(t, 7) == 0) &&
             (ht_add(t, 7) == 0) &&
             (ht_add(t, 7) == 0) &&
             (ht_count(t, 7) == 3) &&
             (ht_size(t) == 1) &&
             (ht_longest_chain(t) == 1);
    ht_destroy(t);
    report("single key added three times", ok);
}

static void test_same_bucket_collisions(void) {
    ht_t *t = ht_create(10);
    int ok = (t != NULL) &&
             (ht_add(t, 5) == 0) &&
             (ht_add(t, 15) == 0) &&
             (ht_add(t, 5) == 0) &&
             (ht_count(t, 5) == 2) &&
             (ht_count(t, 15) == 1) &&
             (ht_count(t, 25) == 0) &&
             (ht_size(t) == 2) &&
             (ht_longest_chain(t) == 2);
    ht_destroy(t);
    report("same bucket keys (5, 15) and missing key (25)", ok);
}

static void test_one_to_thousand(void) {
    ht_t *t = ht_create(100);
    int ok = (t != NULL);

    for (int k = 1; ok && k <= 1000; k++) {
        if (ht_add(t, k) != 0) {
            ok = 0;
        }
    }
    for (int k = 1; ok && k <= 1000; k++) {
        if (ht_count(t, k) != 1) {
            ok = 0;
        }
    }
    ok = ok && (ht_size(t) == 1000) && (ht_count(t, 1001) == 0);

    ht_destroy(t);
    report("keys 1..1000 each counted once", ok);
}

static void test_table2_row(const char *name, int start, int step, int count,
                            size_t nbuckets, size_t expected_longest) {
    ht_t *t = ht_create(nbuckets);
    int ok = (t != NULL);

    for (int i = 0; ok && i < count; i++) {
        if (ht_add(t, start + i * step) != 0) {
            ok = 0;
        }
    }
    ok = ok &&
         (ht_size(t) == (size_t)count) &&
         (ht_longest_chain(t) == expected_longest);

    ht_destroy(t);
    report(name, ok);
}

static void test_null_arguments(void) {
    int ok = (ht_add(NULL, 1) == -1) &&
             (ht_count(NULL, 1) == 0) &&
             (ht_size(NULL) == 0) &&
             (ht_longest_chain(NULL) == 0);
    ht_destroy(NULL);
    report("NULL arguments handled safely", ok);
}

static void test_destroy_full_table(void) {
    ht_t *t = ht_create(16);
    int ok = (t != NULL);

    for (int k = 0; ok && k < 500; k++) {
        if (ht_add(t, k) != 0) {
            ok = 0;
        }
    }
    ok = ok && (ht_size(t) == 500);
    ht_destroy(t);
    report("destroy full table", ok);
}

int main(void) {
    test_zero_buckets();
    test_empty_table();
    test_single_key_repeated();
    test_same_bucket_collisions();
    test_one_to_thousand();

    /* Table 2 rows */
    test_table2_row("Table 2 row 1: 1..1000, 10 buckets -> longest 100",
                    1, 1, 1000, 10, 100);
    test_table2_row("Table 2 row 2: 1..1000, 1000 buckets -> longest 1",
                    1, 1, 1000, 1000, 1);
    test_table2_row("Table 2 row 3: 10..10000 step 10, 1000 buckets -> longest 10",
                    10, 10, 1000, 1000, 10);
    test_table2_row("Table 2 row 4: 10..10000 step 10, 1009 buckets -> longest 1",
                    10, 10, 1000, 1009, 1);

    test_null_arguments();
    test_destroy_full_table();

    if (failures > 0) {
        fprintf(stderr, "%d test(s) failed.\n", failures);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

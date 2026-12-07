#include "aux.h"
#include <stdlib.h>

struct aux {
    float *data;
    size_t count;
    size_t capacity;
};

aux_t *aux_create(void) {
    aux_t *a = malloc(sizeof(aux_t));
    if (a == NULL) {
        return NULL;
    }

    a->data = malloc(AUX_START * sizeof(float));
    if (a->data == NULL) {
        free(a);
        return NULL;
    }

    a->count = 0;
    a->capacity = AUX_START;
    return a;
}

void aux_destroy(aux_t *a) {
    if (a == NULL) {
        return;
    }
    free(a->data);
    free(a);
}

int aux_insert(aux_t *a, float rh_pct) {
    if (a == NULL) {
        return -1;
    }

    if (a->count == a->capacity) {
        size_t new_cap = a->capacity * 2;
        float *tmp = realloc(a->data, new_cap * sizeof(float));
        if (tmp == NULL) {
            return -1; // Original array and data remain intact
        }
        a->data = tmp;
        a->capacity = new_cap;
    }

    // Shift elements larger than rh_pct up by one to keep the array sorted
    size_t i = a->count;
    while (i > 0 && a->data[i - 1] > rh_pct) {
        a->data[i] = a->data[i - 1];
        i--;
    }

    a->data[i] = rh_pct;
    a->count++;
    return 0;
}

size_t aux_count(const aux_t *a) {
    if (a == NULL) {
        return 0;
    }
    return a->count;
}

size_t aux_capacity(const aux_t *a) {
    if (a == NULL) {
        return 0;
    }
    return a->capacity;
}

size_t aux_count_above(const aux_t *a, float threshold) {
    if (a == NULL || a->count == 0) {
        return 0;
    }

    // Binary search for the first index where data[idx] > threshold
    size_t lo = 0;
    size_t hi = a->count;

    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (a->data[mid] <= threshold) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }

    return a->count - lo;
}
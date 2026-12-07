#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include <time.h>
#include "store.h"

// Takes: pointer to store_t, scenario start_time, and output stream `out`.
// Returns: nothing. Walks the store to report Q6 (first/last tick and total
//          count of readings with temp_c < 24.0 C).
void report_print_q6(const store_t *s, time_t start_time, FILE *out);

#endif
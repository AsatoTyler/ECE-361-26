#ifndef SENSOR_H
#define SENSOR_H

#include <stdint.h>
#include <time.h>

// Represents a single sensor reading
typedef struct {
    time_t t;       // Seconds since Unix epoch
    float temp_c;   // Temperature in Celsius
    float rh_pct;   // Relative humidity
} reading_t;

// Takes: iom361 base address, current UTC timestamp `now`, and output pointer `r`.
// Returns: 0 on success, -1 if `r` is NULL, or the iom361 error code on a failed read.
// Assumes: `base` was initialized via iom361_initialize. On failure, *r is left unchanged.
int sensor_read(uint32_t *base, time_t now, reading_t *r);

#endif
#ifndef SCENARIO_H
#define SCENARIO_H
#include <stdint.h>
#include <time.h>

#define SCENARIO_MAX_LINES 1000

// Represents one event line in a scenario file
typedef struct {
    int tick;
    float temp_c;
    float rh_pct;
    uint32_t switches;
} scenario_line_t;

// Holds a parsed scenario file without dynamic allocation
typedef struct {
    time_t start_time;
    scenario_line_t lines[SCENARIO_MAX_LINES];
    int count;
} scenario_t;

// Takes: path to a scenario file and output pointer `sc`.
// Returns: 0 on success, -1 if pointers are NULL or file cannot be opened,
//          or the 1-based line number of the first invalid line.
// Assumes: `sc` points to a valid scenario_t.
int scenario_load(const char *filename, scenario_t *sc);

// Takes: pointer to a loaded scenario `sc` and the current `tick`.
// Returns: pointer to the scenario_line_t in force at `tick`, or NULL if none.
// Assumes: `sc` was loaded with scenario_load.
const scenario_line_t *scenario_at(const scenario_t *sc, int tick);

#endif
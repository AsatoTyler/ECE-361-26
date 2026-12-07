#include "scenario.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int is_blank_or_comment(const char *s) {
    while (*s != '\0' && isspace((unsigned char)*s)) {
        s++;
    }
    return (*s == '\0' || *s == '#');
}

int scenario_load(const char *filename, scenario_t *sc) {
    if (filename == NULL || sc == NULL) {
        return -1;
    }

    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        return -1;
    }

    sc->start_time = 0;
    sc->count = 0;

    char buf[256];
    int line_num = 0;
    int got_start = 0;

    while (fgets(buf, sizeof(buf), fp) != NULL) {
        line_num++;
        if (is_blank_or_comment(buf)) {
            continue;
        }

        if (!got_start) {
            long long ts = 0;
            if (sscanf(buf, "start %lld", &ts) != 1) {
                fclose(fp);
                return line_num;
            }
            sc->start_time = (time_t)ts;
            got_start = 1;
            continue;
        }

        if (sc->count >= SCENARIO_MAX_LINES) {
            fclose(fp);
            return line_num;
        }

        int tick = 0;
        float temp = 0.0f;
        float rh = 0.0f;
        unsigned int sw = 0;

        if (sscanf(buf, "%d %f %f %x", &tick, &temp, &rh, &sw) != 4) {
            fclose(fp);
            return line_num;
        }

        if (tick < 0 || (sc->count > 0 && tick <= sc->lines[sc->count - 1].tick)) {
            fclose(fp);
            return line_num;
        }

        sc->lines[sc->count].tick = tick;
        sc->lines[sc->count].temp_c = temp;
        sc->lines[sc->count].rh_pct = rh;
        sc->lines[sc->count].switches = (uint32_t)sw;
        sc->count++;
    }

    fclose(fp);

    if (!got_start || sc->count == 0) {
        return (line_num > 0) ? line_num : 1;
    }

    return 0;
}

const scenario_line_t *scenario_at(const scenario_t *sc, int tick) {
    if (sc == NULL || sc->count == 0) {
        return NULL;
    }

    const scenario_line_t *active = NULL;
    for (int i = 0; i < sc->count; i++) {
        if (sc->lines[i].tick <= tick) {
            active = &sc->lines[i];
        } else {
            break;
        }
    }
    return active;
}
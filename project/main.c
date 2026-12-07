#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "aux.h"
#include "fsm.h"
#include "iom361_r4.h"
#include "report.h"
#include "scenario.h"
#include "sensor.h"
#include "store.h"

// LED bit positions in LEDS_REG
#define LED_HEATER     (1u << 0)
#define LED_LIGHT      (1u << 1)
#define LED_PUMP       (1u << 2)
#define LED_ALARM_LAMP (1u << 3)

// Formats a UTC timestamp as YYYY-MM-DD HH:MM:SS
static void format_utc(time_t t, char *out, size_t n) {
    struct tm *utc = gmtime(&t);
    if (utc != NULL) {
        strftime(out, n, "%Y-%m-%d %H:%M:%S", utc);
    } else if (n > 0) {
        out[0] = '\0';
    }
}

// Applies an FSM action to the LED bitmask and alarm_unack flag
static void apply_action(action_t act, uint32_t *leds, int *alarm_unack) {
    switch (act) {
        case A_ENTER_DAY:
            *leds |= (LED_LIGHT | LED_PUMP);
            break;
        case A_ENTER_NIGHT:
            *leds &= ~LED_LIGHT;
            *leds |= LED_PUMP;
            break;
        case A_ENTER_FEED:
            *leds &= ~LED_PUMP;
            break;
        case A_ENTER_WC:
            *leds &= ~(LED_HEATER | LED_PUMP);
            break;
        case A_ENTER_ALARM:
            *leds |= LED_ALARM_LAMP;
            *alarm_unack = 1;
            break;
        case A_EXIT_ALARM:
            *leds &= ~LED_ALARM_LAMP;
            *alarm_unack = 0;
            break;
        case A_HEAT_ON:
            *leds |= LED_HEATER;
            break;
        case A_HEAT_OFF:
            *leds &= ~LED_HEATER;
            break;
        case A_NONE:
        default:
            break;
    }
}

// Picks an RGB LED color for the current state
static uint32_t state_rgb(state_t s) {
    switch (s) {
        case ALARM:        return build_rgb_reg(1, 255, 0, 0);   // Red
        case WATER_CHANGE: return build_rgb_reg(1, 0, 0, 255);   // Blue
        case FEED_PAUSE:   return build_rgb_reg(1, 255, 165, 0); // Amber
        case NIGHT:        return build_rgb_reg(1, 0, 64, 64);   // Dim cyan
        case DAY:
        default:           return build_rgb_reg(1, 0, 255, 0);   // Green
    }
}

// Packs the 32-bit status word:
//   bits 2..0: state (3 bits)
//   bit 3:     HEATER (1 bit)
//   bit 4:     LIGHT (1 bit)
//   bit 5:     PUMP (1 bit)
//   bit 6:     ALARM_LAMP (1 bit)
//   bit 7:     alarm unacknowledged (1 bit)
static uint32_t pack_status(state_t state, uint32_t leds, int alarm_unack) {
    uint32_t status = 0;
    status |= ((uint32_t)state & 0x7u);
    status |= ((leds & 0xFu) << 3);
    status |= (((uint32_t)(alarm_unack ? 1u : 0u)) << 7);
    return status;
}

int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: %s <scenario.txt> [--report]\n", argv[0]);
        return 1;
    }

    bool report_mode = (argc == 3 && strcmp(argv[2], "--report") == 0);

    scenario_t sc;
    int err = scenario_load(argv[1], &sc);
    if (err != 0) {
        fprintf(stderr, "Failed to load scenario '%s' (error/line: %d)\n", argv[1], err);
        return 1;
    }

    int rc = 0;
    uint32_t *base = iom361_initialize(4, 4, &rc);
    if (base == NULL) {
        fprintf(stderr, "iom361_initialize failed: %d\n", rc);
        return 1;
    }
    iom361_set_display(false);

    aux_t *aux = aux_create();
    store_t *store = store_create();
    if (aux == NULL || store == NULL) {
        fprintf(stderr, "Failed to allocate aux or store\n");
        aux_destroy(aux);
        store_destroy(store);
        return 1;
    }

    int last_tick = sc.lines[sc.count - 1].tick;
    uint32_t prev_sw = 0;
    uint32_t ticks_in_state = 0;

    state_t state = DAY;
    uint32_t leds = LED_LIGHT | LED_PUMP;
    int alarm_unack = 0;

    for (int tick = 0; tick <= last_tick; tick++) {
        const scenario_line_t *line = scenario_at(&sc, tick);
        if (line != NULL) {
            _iom361_set_sensor1(line->temp_c, line->rh_pct);
            _iom361_set_switches(line->switches);
        }

        time_t now = sc.start_time + tick;
        reading_t r;
        if (sensor_read(base, now, &r) != 0) {
            fprintf(stderr, "sensor_read failed at tick %d\n", tick);
            aux_destroy(aux);
            store_destroy(store);
            return 1;
        }

        uint32_t sw = iom361_readReg(base, SWITCHES_REG, &rc);
        uint32_t pressed = sw & ~prev_sw;
        prev_sw = sw;

        event_t ev = fsm_get_event(state, &r, sw, pressed, ticks_in_state);
        action_t act = A_NONE;
        state_t next = fsm_step(state, ev, &act);

        if (next != ST_UNDEF && next != state) {
            state = next;
            ticks_in_state = 0;
        } else {
            ticks_in_state++;
        }

        apply_action(act, &leds, &alarm_unack);

        iom361_writeReg(base, LEDS_REG, leds, &rc);
        iom361_writeReg(base, RGB_LED_REG, state_rgb(state), &rc);

        uint32_t status = pack_status(state, leds, alarm_unack);

        record_t rec = {
            .reading = r,
            .state = state,
            .status_word = status
        };

        if (aux_insert(aux, r.rh_pct) != 0 || store_insert(store, &rec) != 0) {
            fprintf(stderr, "Failed to insert reading at tick %d\n", tick);
            aux_destroy(aux);
            store_destroy(store);
            return 1;
        }

        if (!report_mode) {
            char ts_buf[32];
            format_utc(r.t, ts_buf, sizeof(ts_buf));
            printf("%s state=%s temp=%.1f rh=%.1f leds=0x%X status=0x%08X\n",
                   ts_buf, state_name(state), r.temp_c, r.rh_pct,
                   (unsigned)leds, (unsigned)status);
        }
    }

    if (report_mode) {
        report_print_q6(store, sc.start_time, stdout);
        printf("Store records: %zu (BST height: %zu)\n",
               store_count(store), store_height(store));
        printf("Humidity readings > 95.0%%RH: %zu (of %zu total)\n",
               aux_count_above(aux, 95.0f), aux_count(aux));
    }

    aux_destroy(aux);
    store_destroy(store);
    return 0;
}
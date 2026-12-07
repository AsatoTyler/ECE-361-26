#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../aux.h"
#include "../fsm.h"
#include "../iom361_r4.h"
#include "../report.h"
#include "../sensor.h"
#include "../store.h"

static int tests_passed = 0;
static int tests_failed = 0;

static void check(const char *name, bool cond) {
    if (cond) {
        printf("PASS: %s\n", name);
        tests_passed++;
    } else {
        printf("FAIL: %s\n", name);
        tests_failed++;
    }
}

static void format_utc_test(time_t t, char *out, size_t n) {
    struct tm *utc = gmtime(&t);
    if (utc != NULL) {
        strftime(out, n, "%Y-%m-%d %H:%M:%S", utc);
    } else if (n > 0) {
        out[0] = '\0';
    }
}

static void test_record_compare(void) {
    record_t a = {{0, 25.0f, 45.2f}, DAY, 0};
    record_t b = {{0, 25.0f, 45.7f}, DAY, 0};
    record_t c = {{0, 25.0f, 46.0f}, DAY, 0};
    record_t d = {{0, 25.0f, 45.0f}, DAY, 0};

    check("record_compare: same 1% step (45.2 vs 45.7)", record_compare(&a, &b) == 0);
    check("record_compare: neighboring steps (45.7 < 46.0)", record_compare(&b, &c) < 0);
    check("record_compare: neighboring steps (46.0 > 45.7)", record_compare(&c, &b) > 0);
    check("record_compare: exact step boundary (45.0 vs 45.2)", record_compare(&d, &a) == 0);
    check("record_compare: exact step boundary (45.0 < 46.0)", record_compare(&d, &c) < 0);
}

static void test_clock(void) {
    char buf[32];

    // 2026-10-06 08:00:00 UTC = 1791273600
    time_t start = (time_t)1791273600;
    format_utc_test(start, buf, sizeof(buf));
    check("clock: start time prints as given", strcmp(buf, "2026-10-06 08:00:00") == 0);

    format_utc_test(start + 59, buf, sizeof(buf));
    check("clock: 59 seconds later", strcmp(buf, "2026-10-06 08:00:59") == 0);

    // 2026-10-06 23:59:59 UTC = 1791331199
    time_t before_mid = (time_t)1791331199;
    format_utc_test(before_mid + 1, buf, sizeof(buf));
    check("clock: 1s after 23:59:59 is 00:00:00 next day",
          strcmp(buf, "2026-10-07 00:00:00") == 0);

    // 2027-02-28 23:59:59 UTC = 1803859199 (2027 is not a leap year)
    time_t feb28 = (time_t)1803859199;
    format_utc_test(feb28 + 1, buf, sizeof(buf));
    check("clock: 28 Feb 2027 + 1s is 1 Mar 2027",
          strcmp(buf, "2027-03-01 00:00:00") == 0);
}

static void test_sensor(void) {
    int rc = 0;
    uint32_t *base = iom361_initialize(4, 4, &rc);
    check("sensor: iom361_initialize", base != NULL && rc == 0);
    if (base == NULL) return;
    iom361_set_display(false);

    reading_t r = {0, 0.0f, 0.0f};

    _iom361_set_sensor1(0.0f, 0.0f);
    check("sensor: 0.0 C", sensor_read(base, 100, &r) == 0 && fabsf(r.temp_c - 0.0f) < 0.05f);

    _iom361_set_sensor1(100.0f, 100.0f);
    check("sensor: 100.0 C", sensor_read(base, 101, &r) == 0 && fabsf(r.temp_c - 100.0f) < 0.05f);

    _iom361_set_sensor1(24.5f, 95.0f);
    check("sensor: rule threshold 24.5 C / 95.0 %RH",
          sensor_read(base, 102, &r) == 0 &&
          fabsf(r.temp_c - 24.5f) < 0.05f &&
          fabsf(r.rh_pct - 95.0f) < 0.05f);

    check("sensor: NULL reading rejected", sensor_read(base, 103, NULL) == -1);
}

typedef struct {
    int prev_rh;
    int sorted;
    size_t seen;
    size_t dup_60_count;
} walk_check_t;

static void verify_walk(const record_t *rec, void *ctx) {
    walk_check_t *wc = (walk_check_t *)ctx;
    int cur_rh = (int)rec->reading.rh_pct;
    if (wc->seen > 0 && cur_rh < wc->prev_rh) {
        wc->sorted = 0;
    }
    if (cur_rh == 60) {
        wc->dup_60_count++;
    }
    wc->prev_rh = cur_rh;
    wc->seen++;
}

static void test_store(void) {
    // Destroy empty tree
    store_t *empty = store_create();
    check("store: empty count=0, height=0", store_count(empty) == 0 && store_height(empty) == 0);
    store_destroy(empty);
    store_destroy(NULL);

    store_t *s = store_create();
    record_t r1 = {{100, 25.0f, 60.2f}, DAY, 0};
    record_t r2 = {{101, 25.0f, 40.8f}, DAY, 0};
    record_t r3 = {{102, 25.0f, 60.9f}, DAY, 0}; // duplicate key 60

    check("store: insert into empty tree (count=1, height=1)",
          store_insert(s, &r1) == 0 && store_count(s) == 1 && store_height(s) == 1);
    check("store: 2nd insert (count=2, height=2)",
          store_insert(s, &r2) == 0 && store_count(s) == 2 && store_height(s) == 2);
    check("store: insert duplicate key 60", store_insert(s, &r3) == 0);

    check("store: find key 60", store_find_by_key(s, 60.0f) != NULL);
    check("store: find missing key returns NULL", store_find_by_key(s, 99.0f) == NULL);

    walk_check_t wc = {0, 1, 0, 0};
    store_walk(s, verify_walk, &wc);
    check("store: in-order walk sorted & visits both duplicates",
          wc.seen == 3 && wc.sorted == 1 && wc.dup_60_count == 2);
    store_destroy(s);

    // 100 inserts
    store_t *big = store_create();
    for (int i = 0; i < 100; i++) {
        record_t rec = {{1000 + i, 25.0f, (float)((i * 37) % 100)}, DAY, 0};
        store_insert(big, &rec);
    }
    check("store: 100 inserts count=100, height > 0",
          store_count(big) == 100 && store_height(big) > 0 && store_height(big) <= 100);
    store_destroy(big);
}

static void test_aux(void) {
    aux_t *a = aux_create();
    check("aux: search empty array returns 0", aux_count_above(a, 50.0f) == 0);

    // Grow past 4 (insert 5 values out of order)
    float vals[] = {96.0f, 80.0f, 95.0f, 99.5f, 95.1f};
    for (size_t i = 0; i < 5; i++) {
        aux_insert(a, vals[i]);
    }
    check("aux: grew past 4 (count=5, cap=8)", aux_count(a) == 5 && aux_capacity(a) == 8);
    check("aux: search first value (80.0 -> 4 above)", aux_count_above(a, 80.0f) == 4);
    check("aux: search last value (99.5 -> 0 above)", aux_count_above(a, 99.5f) == 0);
    check("aux: search absent value (90.0 -> 4 above)", aux_count_above(a, 90.0f) == 4);
    check("aux: search below all (10.0 -> 5 above)", aux_count_above(a, 10.0f) == 5);
    check("aux: search above all (100.0 -> 0 above)", aux_count_above(a, 100.0f) == 0);

    aux_destroy(a);
}

static void run_q6_to_buf(const store_t *s, time_t start, char *buf, size_t n) {
    FILE *tmp = tmpfile();
    if (tmp == NULL) {
        buf[0] = '\0';
        return;
    }
    report_print_q6(s, start, tmp);
    rewind(tmp);
    size_t got = fread(buf, 1, n - 1, tmp);
    buf[got] = '\0';
    fclose(tmp);
}

static void test_report_q6(void) {
    time_t start = (time_t)1791273600;
    char buf[256];

    // 1. Condition never holds
    store_t *s1 = store_create();
    record_t warm = {{start, 25.0f, 60.0f}, DAY, 0};
    store_insert(s1, &warm);
    run_q6_to_buf(s1, start, buf, sizeof(buf));
    check("report: never holds", strstr(buf, "count=0 (none)") != NULL);
    store_destroy(s1);

    // 2. Condition holds once
    store_t *s2 = store_create();
    record_t once = {{start + 7, 23.5f, 65.0f}, DAY, 0};
    store_insert(s2, &once);
    run_q6_to_buf(s2, start, buf, sizeof(buf));
    check("report: holds once (count=1, first=7, last=7)",
          strstr(buf, "count=1") != NULL &&
          strstr(buf, "first_tick=7") != NULL &&
          strstr(buf, "last_tick=7") != NULL);
    store_destroy(s2);

    // 3. Condition holds at first and last reading
    store_t *s3 = store_create();
    record_t r_first = {{start + 0, 22.0f, 70.0f}, DAY, 0};
    record_t r_mid   = {{start + 5, 25.0f, 60.0f}, DAY, 0};
    record_t r_last  = {{start + 10, 23.9f, 50.0f}, DAY, 0};
    store_insert(s3, &r_last);
    store_insert(s3, &r_mid);
    store_insert(s3, &r_first);
    run_q6_to_buf(s3, start, buf, sizeof(buf));
    check("report: holds at first and last (count=2, first=0, last=10)",
          strstr(buf, "count=2") != NULL &&
          strstr(buf, "first_tick=0") != NULL &&
          strstr(buf, "last_tick=10") != NULL);
    store_destroy(s3);
}

static void test_status_word(void) {
    state_t st = ALARM;
    uint32_t leds = 0xAu; // LIGHT (bit 1) + ALARM_LAMP (bit 3)
    int unack = 1;

    uint32_t status = ((uint32_t)st & 0x7u) | ((leds & 0xFu) << 3) | ((uint32_t)unack << 7);

    check("status: unpack state", (status & 0x7u) == (uint32_t)ALARM);
    check("status: unpack HEATER (0)", ((status >> 3) & 1u) == 0u);
    check("status: unpack LIGHT (1)", ((status >> 4) & 1u) == 1u);
    check("status: unpack PUMP (0)", ((status >> 5) & 1u) == 0u);
    check("status: unpack ALARM_LAMP (1)", ((status >> 6) & 1u) == 1u);
    check("status: unpack alarm_unack (1)", ((status >> 7) & 1u) == 1u);
    check("status: unused bits 31..8 are 0", (status & 0xFFFFFF00u) == 0u);
}

int main(void) {
    test_record_compare();
    test_clock();
    test_sensor();
    test_store();
    test_aux();
    test_report_q6();
    test_status_word();

    printf("\nSummary: %d passed, %d failed\n", tests_passed, tests_failed);
    return (tests_failed == 0) ? 0 : 1;
}

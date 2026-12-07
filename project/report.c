#include "report.h"
#include <stddef.h>

#define COLD_THRESHOLD_C 24.0f

typedef struct {
    size_t count;
    time_t first_t;
    time_t last_t;
} q6_ctx_t;

static void q6_visitor(const record_t *rec, void *arg) {
    q6_ctx_t *ctx = (q6_ctx_t *)arg;
    if (rec->reading.temp_c < COLD_THRESHOLD_C) {
        if (ctx->count == 0 || rec->reading.t < ctx->first_t) {
            ctx->first_t = rec->reading.t;
        }
        if (ctx->count == 0 || rec->reading.t > ctx->last_t) {
            ctx->last_t = rec->reading.t;
        }
        ctx->count++;
    }
}

static void format_utc(time_t t, char *out, size_t n) {
    struct tm *utc = gmtime(&t);
    if (utc != NULL) {
        strftime(out, n, "%Y-%m-%d %H:%M:%S", utc);
    } else if (n > 0) {
        out[0] = '\0';
    }
}

void report_print_q6(const store_t *s, time_t start_time, FILE *out) {
    if (out == NULL) {
        return;
    }

    q6_ctx_t ctx = {0, 0, 0};
    store_walk(s, q6_visitor, &ctx);

    fprintf(out, "Q6 (Water temp < %.1f C): count=%zu", COLD_THRESHOLD_C, ctx.count);
    if (ctx.count > 0) {
        char first_buf[32];
        char last_buf[32];
        format_utc(ctx.first_t, first_buf, sizeof(first_buf));
        format_utc(ctx.last_t, last_buf, sizeof(last_buf));

        long first_tick = (long)(ctx.first_t - start_time);
        long last_tick = (long)(ctx.last_t - start_time);

        fprintf(out, ", first_tick=%ld (%s), last_tick=%ld (%s)\n",
                first_tick, first_buf, last_tick, last_buf);
    } else {
        fprintf(out, " (none)\n");
    }
}
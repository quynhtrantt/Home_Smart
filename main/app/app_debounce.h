#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool raw;
    bool stable;
    int64_t changed_us;
} app_debounce_t;

static inline bool app_debounce_update(app_debounce_t *input, bool raw,
                                       int64_t now_us, int delay_ms)
{
    if (raw != input->raw) {
        input->raw = raw;
        input->changed_us = now_us;
    }
    if (raw != input->stable &&
        now_us - input->changed_us >= (int64_t)delay_ms * 1000) {
        input->stable = raw;
        return true;
    }
    return false;
}

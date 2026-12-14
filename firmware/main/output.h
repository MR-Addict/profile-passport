#pragma once
#include <stdbool.h>
#include <stdint.h>

// The main task owns this state. sleep_ms is per health interval, while the
// last sample and actual output settings survive the interval boundary.
typedef struct {
    uint32_t sampled, sleep_ms;
    bool sleeping;
    int brightness, phase;
} OutputState;

typedef struct {
    bool transfer, full, light_changed, phase_changed, mute;
} OutputPlan;

static inline OutputPlan output_step(OutputState *s, uint32_t now, bool sleeping,
                                    int phase, int brightness, bool draw) {
    if (s->sleeping) s->sleep_ms += now - s->sampled;
    bool wake = s->sleeping && !sleeping;
    if (sleeping) brightness = 0;
    OutputPlan plan = {
        .transfer = !sleeping && (draw || wake),
        .full = wake,
        .light_changed = brightness != s->brightness,
        .phase_changed = phase != s->phase,
        .mute = sleeping || phase == 1, // Stop sound at the start of the fade.
    };
    s->sampled = now;
    s->sleeping = sleeping;
    s->phase = phase;
    s->brightness = brightness;
    return plan;
}

#pragma once
#include <stdbool.h>
#include <stdatomic.h>

typedef struct {
    atomic_uint generation;
    // Only the main task reads/writes these three fields.
    bool muted, prior_mic, capturing;
} AudioGate;

// A local gesture must start while awake. A mic gesture held across standby
// cannot restart on wake. Invalidate in-flight work even on rapid sleep/wake.
static inline bool audio_gate_update(AudioGate *gate, bool mute, bool mic) {
    bool capture = !mute && mic && (gate->capturing || !gate->prior_mic);
    bool cancel = (mute && !gate->muted) || capture != gate->capturing;
    gate->prior_mic = mic;
    gate->muted = mute;
    gate->capturing = capture;
    if (cancel) atomic_fetch_add(&gate->generation, 1u);
    return cancel;
}

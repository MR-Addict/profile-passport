#include "audio_gate.h"
#include "effects.h"
#include "output.h"
#include <assert.h>
#include <stdio.h>

static void display(void) {
    OutputState s = { .brightness = -1, .phase = -1 };
    OutputPlan step = output_step(&s, 0, false, 0, 42, true);
    assert(step.transfer && step.light_changed && !step.mute);
    step = output_step(&s, 90, false, 1, 25, true);
    assert(step.mute && step.transfer && step.phase_changed);
    step = output_step(&s, 100, true, 2, 42, true);
    assert(!step.transfer && step.mute && step.light_changed && !s.brightness);
    // Incoming snapshots, events and sensors may keep requesting a redraw.
    for (int i = 1; i <= 100; i++) {
        step = output_step(&s, 100 + 100 * i, true, 2, 68, i % 2);
        assert(!step.transfer && !step.light_changed && !step.phase_changed && step.mute);
    }
    assert(s.sleep_ms == 10000 && s.brightness == 0);
    s.sleep_ms = 0;
    step = output_step(&s, 10200, false, 3, 0, false);
    assert(step.transfer && step.full && !step.light_changed && !step.mute);
    assert(s.sleep_ms == 100);
    step = output_step(&s, 10215, false, 3, 7, false);
    assert(!step.transfer && !step.full && step.light_changed);
    step = output_step(&s, 10400, false, 4, 12, true);
    assert(!step.mute && !step.full && step.transfer && step.light_changed);
    // Immediate wake (animations disabled), including a millisecond wrap.
    s.sleep_ms = 0;
    step = output_step(&s, UINT32_MAX - 9, true, 2, 0, false);
    assert(!step.transfer && step.light_changed);
    step = output_step(&s, 20, false, 0, 100, false);
    assert(step.transfer && step.full && step.light_changed && s.sleep_ms == 30);
}

static void audio(void) {
    AudioGate gate = {0};
    unsigned playing = gate.generation;
    assert(audio_gate_update(&gate, true, false));
    assert(gate.generation != playing);
    unsigned silent = gate.generation;
    assert(!audio_gate_update(&gate, true, false));
    assert(!audio_gate_update(&gate, false, false));
    // A burst taken immediately before a short standby remains cancelled.
    assert(gate.generation == silent && gate.generation != playing);
    assert(audio_gate_update(&gate, false, true) && gate.capturing);
    unsigned mic = gate.generation;
    assert(!audio_gate_update(&gate, false, true) && gate.capturing);
    assert(audio_gate_update(&gate, true, true) && !gate.capturing);
    assert(gate.generation != mic);
    assert(!audio_gate_update(&gate, false, true) && !gate.capturing);
    assert(!audio_gate_update(&gate, false, false));
    assert(audio_gate_update(&gate, false, true) && gate.capturing);
    assert(audio_gate_update(&gate, false, false) && !gate.capturing);
}

static void scores(void) {
    assert(!effect_allowed(0, false) && !effect_allowed(-1, false) && !effect_allowed(10, false));
    for (int id = 1; id <= 9; ++id) {
        assert(effect_allowed(id, false) && !effect_allowed(id, true));
        int ms = 0, peak = 0;
        for (int i = 0; i < 5; ++i) {
            Note note = effects[id][i];
            if (!note.ms) break;
            assert(i < 4 && note.from_hz < EFFECT_RATE/2 && note.to_hz < EFFECT_RATE/2);
            Tone tone = begin_tone(note);
            if (id == 4) assert(tone.slide > 0);
            if (id == 1 && note.from_hz) assert(tone.slide < 0);
            ms += note.ms;
            for (int j = 0; j < tone.length; ++j) {
                int x = next_sample(&tone);
                assert(x >= -13500 && x <= 13500);
                if (!j || !note.from_hz) assert(!x);
                if (x > peak) peak = x;
            }
        }
        assert(peak > 4000 && ms > 0);
        if (id == 1) assert(ms < 40);
        // Leave room for the 100 ms DMA drain and codec suspend between cues.
        if (id >= 4) assert(ms <= 200);
    }
}

int main(void) {
    display();
    audio();
    scores();
    puts("Standby, wake, wrap, nine scores and audio cancellation: PASS");
}

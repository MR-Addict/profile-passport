#pragma once
#include <stdbool.h>
#include <stdint.h>

#define EFFECT_RATE 16000

// One row per badge_sound() effect. Pitch slides linearly between the two
// frequencies. A zero-duration note ends the row. 0 is reserved for the mic.
typedef struct { uint16_t from_hz, to_hz; uint8_t ms; } Note;
static const Note effects[][5] = {
    [1] = {{2310,1200,9}, {0,0,4}, {960,490,19}},  // spring and latch
    [2] = {{659,659,80}, {988,988,105}},
    [3] = {{554,554,55}, {740,740,60}, {988,988,65}, {1319,1319,165}},
    [4] = {{440,554,58}, {554,659,51}, {659,880,46}, {880,1109,43}}, // winding up
    [5] = {{1450,560,15}, {810,2489,88}},         // release, upward whistle
    [6] = {{690,1210,35}, {0,0,10}, {1479,1976,99}}, // two water drops
    [7] = {{392,587,52}, {0,0,12}, {784,988,89}},   // reef bubbles
    [8] = {{587,880,55}, {1175,1319,88}},           // airship whistle
    [9] = {{1568,1568,29}, {0,0,24}, {1175,1175,87}}, // orbital beacon
};

static inline bool effect_allowed(int effect, bool mic) {
    return !mic && effect > 0 && (unsigned)effect < sizeof effects / sizeof effects[0];
}

// round(13500 * sin(2*pi*i/256)). A 32-bit phase accumulator avoids
// per-sample software floating point on the single-core ESP32-C3.
static const int16_t wave[256] = {
    0, 331, 662, 993, 1323, 1653, 1981, 2308, 2634, 2958, 3280, 3601,
    3919, 4235, 4548, 4859, 5166, 5471, 5772, 6070, 6364, 6654, 6940, 7222,
    7500, 7773, 8042, 8306, 8564, 8818, 9066, 9309, 9546, 9777, 10003, 10222,
    10436, 10643, 10843, 11037, 11225, 11406, 11579, 11746, 11906, 12059, 12204, 12342,
    12472, 12595, 12711, 12819, 12919, 13011, 13095, 13172, 13241, 13301, 13354, 13398,
    13435, 13463, 13484, 13496, 13500, 13496, 13484, 13463, 13435, 13398, 13354, 13301,
    13241, 13172, 13095, 13011, 12919, 12819, 12711, 12595, 12472, 12342, 12204, 12059,
    11906, 11746, 11579, 11406, 11225, 11037, 10843, 10643, 10436, 10222, 10003, 9777,
    9546, 9309, 9066, 8818, 8564, 8306, 8042, 7773, 7500, 7222, 6940, 6654,
    6364, 6070, 5772, 5471, 5166, 4859, 4548, 4235, 3919, 3601, 3280, 2958,
    2634, 2308, 1981, 1653, 1323, 993, 662, 331, 0, -331, -662, -993,
    -1323, -1653, -1981, -2308, -2634, -2958, -3280, -3601, -3919, -4235, -4548, -4859,
    -5166, -5471, -5772, -6070, -6364, -6654, -6940, -7222, -7500, -7773, -8042, -8306,
    -8564, -8818, -9066, -9309, -9546, -9777, -10003, -10222, -10436, -10643, -10843, -11037,
    -11225, -11406, -11579, -11746, -11906, -12059, -12204, -12342, -12472, -12595, -12711, -12819,
    -12919, -13011, -13095, -13172, -13241, -13301, -13354, -13398, -13435, -13463, -13484, -13496,
    -13500, -13496, -13484, -13463, -13435, -13398, -13354, -13301, -13241, -13172, -13095, -13011,
    -12919, -12819, -12711, -12595, -12472, -12342, -12204, -12059, -11906, -11746, -11579, -11406,
    -11225, -11037, -10843, -10643, -10436, -10222, -10003, -9777, -9546, -9309, -9066, -8818,
    -8564, -8306, -8042, -7773, -7500, -7222, -6940, -6654, -6364, -6070, -5772, -5471,
    -5166, -4859, -4548, -4235, -3919, -3601, -3280, -2958, -2634, -2308, -1981, -1653,
    -1323, -993, -662, -331,
};

// At 16 kHz all pitches are below Nyquist. Both steps fit in int32_t.
// Use the same phase across DMA chunks, with one division per pitch ramp.
typedef struct {
    uint32_t phase, step;
    int32_t slide;
    int length, position;
} Tone;

static inline uint32_t phase_step(uint16_t hz) {
    return (uint32_t)(((uint64_t)hz << 32) / EFFECT_RATE);
}

static inline Tone begin_tone(Note note) {
    int length = note.ms * (EFFECT_RATE / 1000);
    int32_t step = phase_step(note.from_hz), end = phase_step(note.to_hz);
    return (Tone){ .step = (uint32_t)step, .length = length,
                   .slide = length ? (end - step) / length : 0 };
}

static inline int16_t next_sample(Tone *tone) {
    int t = tone->position++;
    int gain = 32768 * (tone->length - t) / tone->length;
    if (t < 64) gain = gain * t / 64;
    int16_t value = (int16_t)(wave[tone->phase >> 24] * gain / 32768);
    tone->phase += tone->step;
    tone->step += tone->slide;
    return value;
}

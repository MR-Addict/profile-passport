// A ten-bar miniature in E. The accompaniment uses the same oscillator,
// envelope and glides as the actual sound cues from the firmware.
#include "../../firmware/main/effects.h"
#include <stdio.h>
#include <stdlib.h>

enum { samples_per_ms = EFFECT_RATE / 1000, duration = 20 * EFFECT_RATE };
static int mix[duration][2];

static void play(int start, Note note, int level, int pan) {
    Tone tone = begin_tone(note);
    for (int i = 0; i < tone.length && i + start < duration; ++i) {
        int value = next_sample(&tone) * level / 100;
        mix[i + start][0] += value * (100 - pan) / 100;
        mix[i + start][1] += value * (100 + pan) / 100;
    }
}

static void score(void) {
    // Each bar has a bass note, its fifth, and a four-note voicing.
    static const uint16_t changes[10][6] = {
        {82, 123, 330, 415, 494, 740}, {110, 165, 330, 440, 554, 659},
        {139, 208, 330, 415, 494, 659}, {123, 185, 370, 440, 494, 622},
        {110, 165, 330, 415, 554, 659}, {82, 123, 330, 415, 494, 740},
        {93, 139, 277, 370, 440, 554}, {110, 165, 330, 440, 494, 659},
        {123, 185, 370, 494, 622, 740}, {82, 123, 330, 415, 494, 659}
    };
    static const int arp[] = {2, 4, 3, 5, 4, 3, 2, 4};
    for (int bar = 0; bar < 10; ++bar) {
        const uint16_t *chord = changes[bar];
        for (int i = 0; i < 8; ++i) {
            int t = (2000 * bar + i * 250) * samples_per_ms;
            if (bar == 9 && i > 4) break;
            if (i == 0 || i == 4 || (i == 3 && bar > 0 && bar < 5)) {
                uint16_t hz = chord[i == 3];
                play(t, (Note){hz, hz, 245}, 39, 0);
                play(t, (Note){2 * hz, 2 * hz, 180}, 13, 0);
            }
            // The pulse thins out while the workshop folds into a boat.
            if (bar >= 5 && bar <= 6 && (i & 1)) continue;
            uint16_t hz = chord[arp[i]];
            int pan = (i & 1) ? 22 : -22;
            play(t, (Note){hz, hz, 204}, i & 1 ? 13 : 19, pan);
            play(t + 375 * samples_per_ms, (Note){hz, hz, 165}, 6, -pan);
            if (i == 2 || i == 6)
                play(t, effects[1][0], 11, -pan);
            if (bar > 0 && bar < 9 && i % 2 == 0)
                play(t, (Note){168, 52, 97}, 21, 0);
        }
    }
}

int mechanics_score(const char *path, const uint8_t *cues, int frames) {
    if (frames * (EFFECT_RATE / 20) != duration) return 1;
    score();
    for (int i = 0; i < frames; ++i) {
        int id = cues[i];
        if (!id) continue;
        if (!effect_allowed(id, false)) return 1;
        int pos = i * (EFFECT_RATE / 20);
        for (const Note *n = effects[id]; n->ms; ++n) {
            play(pos, *n, 89, id == 6 ? 12 : 0);
            pos += n->ms * samples_per_ms;
        }
    }
    int peak = 1;
    for (int i = 0; i < duration; ++i)
        for (int ch = 0; ch < 2; ++ch)
            if (abs(mix[i][ch]) > peak) peak = abs(mix[i][ch]);
    FILE *out = fopen(path, "wb");
    if (!out || peak == 1) return 1;
    for (int i = 0; i < duration; ++i) {
        int16_t frame[2];
        for (int ch = 0; ch < 2; ++ch)
            frame[ch] = (int16_t)((int64_t)mix[i][ch] * 25000 / peak);
        if (!fwrite(frame, sizeof frame, 1, out)) return 1;
    }
    return fclose(out) != 0;
}

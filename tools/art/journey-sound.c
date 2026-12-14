// Play only the badge's own sound cues, at their original presentation times.
#include "../../firmware/main/effects.h"
#include <stdio.h>

int journey_sound(const char *path, const uint8_t *cues, int frames) {
    FILE *audio = fopen(path, "wb");
    if (!audio) return 1;
    const int samples = EFFECT_RATE / 20;
    const int16_t silence = 0;
    int cursor = 0;
    for (int i = 0; i <= frames; ++i) {
        if (i < frames && !cues[i]) continue;
        if (cursor > i * samples) return 1;
        for (; cursor < i * samples; ++cursor)
            if (!fwrite(&silence, sizeof silence, 1, audio)) return 1;
        if (i == frames) break;
        if (!effect_allowed(cues[i], false)) return 1;
        for (const Note *n = effects[cues[i]]; n->ms; ++n) {
            Tone tone = begin_tone(*n);
            while (tone.position < tone.length) {
                int16_t value = next_sample(&tone);
                if (!fwrite(&value, sizeof value, 1, audio)) return 1;
                ++cursor;
            }
        }
    }
    return fclose(audio) != 0;
}

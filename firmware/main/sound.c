#include "sound.h"
#include "audio_gate.h"
#include "effects.h"
#include "bsp_audio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>

#define TAG "cael.audio"
#define CHUNK 160
typedef struct {
    int effect;
    int64_t deadline;
    unsigned generation;
} Burst;

static QueueHandle_t requests;
static AudioGate gate;
static atomic_int intensity;

static bool cancelled(const Burst *burst) {
    return burst->generation != gate.generation;
}

static void meter(const Burst *burst) {
    int16_t scratch[CHUNK];
    int floor_level = 0;
    int frames = 0;
    // Reserve the driver's timeout and shutdown time before the cutoff.
    while (!cancelled(burst) && esp_timer_get_time() + 50000 < burst->deadline) {
        if (bsp_audio_read(scratch, sizeof scratch) != ESP_OK) break;
        if (cancelled(burst)) break;
        int sum = 0, deviation = 0;
        for (int i = 0; i < CHUNK; i++) sum += scratch[i];
        int dc = sum / CHUNK;
        for (int i = 0; i < CHUNK; i++) deviation += abs(scratch[i] - dc);
        deviation /= CHUNK;
        if (++frames <= 8) continue; // discard startup transients
        if (frames <= 18) floor_level += deviation / 10;
        else {
            int level = (deviation - floor_level) * 100 / (550 + floor_level);
            int decay = intensity - 4;
            if (level < decay) level = decay;
            intensity = level < 0 ? 0 : (level > 100 ? 100 : level);
        }
    }
    // The only shared output is a 0..100 scalar. Never replay or send audio.
    for (int i = 0; i < CHUNK; i++) ((volatile int16_t *)scratch)[i] = 0;
    intensity = 0;
}

static void play(const Burst *burst) {
    int16_t block[CHUNK];
    for (const Note *note = effects[burst->effect]; note->ms; ++note) {
        Tone tone = begin_tone(*note);
        while (tone.position < tone.length) {
            if (cancelled(burst)) return;
            int n = tone.length - tone.position;
            if (n > CHUNK) n = CHUNK;
            for (int i = 0; i < n; ++i) block[i] = next_sample(&tone);
            if (cancelled(burst) || bsp_audio_write(block, 2*n) != ESP_OK) return;
        }
    }
    // Push the audible tail through the six DMA buffers before suspending.
    for (int i = 0; i < CHUNK; ++i) block[i] = 0;
    for (int i = 0; i < 10 && !cancelled(burst); ++i)
        if (bsp_audio_write(block, sizeof block) != ESP_OK) break;
}

static void audio_task(void *unused) {
    Burst burst;
    while (xQueueReceive(requests, &burst, portMAX_DELAY) == pdTRUE) {
        bool mic = burst.effect == 0;
        if (cancelled(&burst) || (mic && esp_timer_get_time() + 50000 >= burst.deadline))
            continue;
        if (bsp_audio_begin(mic) == ESP_OK) {
            if (mic) meter(&burst);
            else play(&burst);
            if (!mic && cancelled(&burst)) bsp_audio_set_volume(0);
        } else ESP_LOGW(TAG, "Audio unavailable");
        if (bsp_audio_sleep() != ESP_OK) ESP_LOGW(TAG, "Codec suspend failed");
    }
    vTaskDelete(NULL);
}

void sound_start(void) {
    requests = xQueueCreate(1, sizeof(Burst));
    if (requests && xTaskCreate(audio_task, "chime", 5120, NULL, 4, NULL) != pdPASS) {
        vQueueDelete(requests);
        requests = NULL;
    }
    if (!requests) ESP_LOGW(TAG, "Audio worker unavailable");
}

int sound_service(int effect, bool mic, bool mute) {
    if (!requests) return 0;
    bool was_capturing = gate.capturing;
    if (audio_gate_update(&gate, mute, mic)) {
        // Reset discards queued work. The generation invalidates requests that
        // the worker already took, without touching its codec from this task.
        xQueueReset(requests);
        intensity = 0;
    }
    if (mute) return 0;
    bool start = gate.capturing && !was_capturing;
    if (start || effect_allowed(effect, mic)) {
        Burst request = { start ? 0 : effect, esp_timer_get_time() + 3000000, gate.generation };
        xQueueOverwrite(requests, &request);
    }
    return gate.capturing ? intensity : 0;
}

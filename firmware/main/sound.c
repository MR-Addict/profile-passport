#include "sound.h"
#include "audio_gate.h"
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
#define RATE 16000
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

typedef struct { uint16_t hz; uint8_t duration; } Note;
static const Note tap[] = {{1109,34}, {0,0}};
static const Note chime[] = {{659,80}, {988,105}, {0,0}};
static const Note flight[] = {{554,55},{740,60},{988,65},{1319,165},{0,0}};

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

static void play(const Burst *burst) {
    int16_t block[CHUNK];
    const Note *score = burst->effect == 1 ? tap : burst->effect == 2 ? chime : flight;
    for (; score->duration; ++score) {
        int length = score->duration * (RATE / 1000);
        uint32_t phase = 0;
        uint32_t step = ((uint64_t)score->hz << 32) / RATE;
        for (int start = 0; start < length; start += CHUNK) {
            if (cancelled(burst)) return;
            int n = length - start > CHUNK ? CHUNK : length - start;
            for (int i = 0; i < n; ++i) {
                int t = start + i;
                int gain = 32768 * (length - t) / length;
                if (t < 64) gain = gain * t / 64;
                block[i] = (int16_t)(wave[phase >> 24] * gain / 32768);
                phase += step;
            }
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
    if (start || (effect && !mic)) {
        Burst request = { start ? 0 : effect, esp_timer_get_time() + 3000000, gate.generation };
        xQueueOverwrite(requests, &request);
    }
    return gate.capturing ? intensity : 0;
}

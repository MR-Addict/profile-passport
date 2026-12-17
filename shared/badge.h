#pragma once
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
// One owner, one badge. All calls serialized on the same thread. Time is monotonic milliseconds.
// Key order = 0 up, 1 down, 2 OK. Call both press (1) and release (0), no synthetic clicks.
// Packed prefs (0 defaults) is the only value to persist to NVS.
void badge_init(uint32_t now, uint32_t prefs);
void badge_key(uint32_t now, int key, int pressed);
void badge_sensors(int battery_pc, int tilt_x, int tilt_y,
                   int mic_level);                // -1 unknown battery; tilt -100..100, mic 0..100
void badge_passkey(int code);                     // 0..999999 show pairing, -1 hide
void badge_link(uint32_t now, int authenticated); // 1 encrypted ready; 0 disconnected
// Authenticated ASCII line without newline. S2 snapshot, P2 power, E2 event or C2 settings.
// Returns 1 on success. Rejected C2 commands with a valid ID are acknowledged in the next report.
int badge_receive(uint32_t now, const char *line);
// Write exactly 16 bytes of public status, including the last C2 acknowledgement. Read after tick,
// including ticks where there was no frame. Does not consume the acknowledgement.
void badge_report(uint8_t *out);
// Returns 1 if changed. Then render rows from y0 inclusive to y1 exclusive in <=20 row strips via
// badge_render.
int badge_tick(uint32_t now, int *y0, int *y1);
// 240px-wide RGB565 with R30 mask. Native byte order unless built with
// CAEL_LCD_WIRE_ORDER, which writes MSB-first bytes for direct panel DMA.
void badge_render(uint16_t *dst, int y, int rows);
uint32_t badge_prefs(void);
int badge_brightness(void); // 0..100, 0 while off
int badge_sleeping(void);
int badge_power_phase(void); // 0 lit, 1 fading, 2 asleep, 3 waking, 4 dim
int badge_bluetooth(void);   // 0 off, 1 on
int badge_mic(void);         // 0 off, 1 capture
int badge_sound(void);       // consume once. 0 none, 1 click, 2 chirp, 3 plane, 4 pin, 5 throw, 6 chime, 7..9 journey
int badge_unpair(void);      // consume once. 1 delete bonds
int badge_ota(void);         // consume once. 1 start Wi-Fi OTA mode
#ifdef __cplusplus
}
#endif

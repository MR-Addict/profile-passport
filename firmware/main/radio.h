#pragma once
#include <stdbool.h>
#include <stdint.h>
bool radio_start(bool enabled);
bool radio_poll(uint32_t now, bool enabled);
void radio_publish(uint32_t now);
int radio_state(void); // -1 unavailable, 0 disabled, 1 advertising/pairing, 2 authenticated
uint32_t radio_packets(void);

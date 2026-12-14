#pragma once
#include <stdbool.h>
#include <stdint.h>

// A powered-up CW2017 may still report zero while calculating its first SOC.
// Never invent a charge estimate. Pass through a low-voltage zero immediately
// and bound the startup grace period even if the zero persists on USB power.
static inline int gauge_percent(bool *settled, uint32_t elapsed, int mv, int percent) {
    if (elapsed >= 30000) *settled = true;
    if (mv <= 0 || percent < 0 || percent > 100) return -1;
    if (!*settled && percent == 0 && mv >= 3600) return -1;
    *settled = true;
    return percent;
}

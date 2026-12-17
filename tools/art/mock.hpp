#pragma once
#include "../../shared/badge.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <cstring>
struct Demo {
    int hour = 17, pc = 73, jobs = 1, completed = 5, idle = 0, battery = 81;
    bool online = true, dual = false;
    uint32_t prev = 0;
    uint16_t frame[240 * 320] = {};
    void update(uint32_t now) {
        prev = now;
        badge_link(now, online);
        if (!online) return;
        char line[180];
        const unsigned stamp = 1797206400U + hour * 3600 + 32 * 60 + now / 1000;
        snprintf(line, sizeof line, "S2,%u,0,%d,%d,%d,%u,10080,%d,%u,%d,%d,%u,0", stamp, idle, jobs, completed,
                 stamp, pc, stamp + 93798, dual ? 300 : 0, dual ? 32 : -1, dual ? stamp + 7324 : 0);
        if (!badge_receive(now, line)) std::abort();
    }
    void init() {
        badge_init(0, 0);
        badge_sensors(battery, 0, 0, 0);
        update(0);
    }
    void key(uint32_t now, int k) {
        badge_key(now, k, 1);
        badge_key(now, k, 0);
    }
    bool run(uint32_t now, int force = 0) {
        if (now - prev > 9500) update(now);
        int y = 0, end = 320;
        if (!badge_tick(now, &y, &end) && !force) return false;
        if (force) {
            y = 0;
            end = 320;
        }
        while (y < end) {
            int n = std::min(20, end - y);
            badge_render(frame + 240 * y, y, n);
            y += n;
        }
        return true;
    }
    void write() const { fwrite(frame, sizeof frame, 1, stdout); }
};

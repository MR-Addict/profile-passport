// Cross 180 BLE link transitions and an hour of simulated monotonic time.
// Boundary cases include UTC day changes, concurrent work, action preemption,
// private-panel release and moveable strip boundaries in RGB565.
#include "../shared/badge.cpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
int main() {
    static std::array<uint16_t, 76800> device, reference;
    uint32_t now = UINT32_MAX - 1800000;
    badge_init(now, 0);
    uint32_t frames = 0, comparisons = 0, drops = 0, starts = 0;
    uint32_t last = 0;
    for (uint32_t i = 0; i <= 72000; i++, now += 50) {
        uint32_t cycle = i % 800;
        if (i % 20 == 0) {
            if (cycle < 60) {
                if (s.online) ++drops;
                badge_link(now, 0);
            } else {
                uint32_t t = 1800057030 + i / 20;
                char wire[192];
                snprintf(wire, sizeof wire, "S2,%u,0,%u,%u,%u,%u,10080,%u,%u,%s", t, (i / 400) % 3,
                         (i / 100) % 4, (i / 200) % 20, t, i / 20 % 101, t + 39000,
                         cycle > 400 ? "300,6,1800070000" : "0,-1,0");
                if (!s.online) starts++;
                badge_link(now, 1);
                assert(badge_receive(now, wire) == 1);
            }
        }
        if (cycle == 120) assert(badge_receive(now, "E2,1"));
        if (cycle == 220) assert(badge_receive(now, "E2,2"));
        if (cycle == 301) badge_key(now, 1, 1);
        if (cycle == 303) badge_key(now, 1, 0);
        if (cycle == 440) badge_key(now, 0, 1);
        if (cycle == 455) badge_key(now, 0, 0);
        if (cycle == 462) assert(badge_mic() == 1);
        if (cycle == 530) assert(badge_mic() == 0);
        if (cycle == 555) badge_key(now, 2, 1);
        if (cycle == 575) assert(s.reveal);
        if (cycle == 610) {
            badge_key(now, 2, 0);
            assert(!s.reveal);
        }
        if (cycle == 640) badge_key(now, 2, 1);
        if (cycle == 643) badge_key(now, 2, 0);
        if (cycle == 704) badge_key(now, 0, 1);
        if (cycle == 707) badge_key(now, 0, 0);
        badge_sensors(90 - int(i / 1200), int(i % 200) - 100, int(i % 150) - 75, i % 100);
        int a, b;
        if (!badge_tick(now, &a, &b)) continue;
        frames++;
        assert(a >= 0 && b <= 320 && b > a && (!last || i - last <= 6));
        last = i;
        for (int y = a; y < b; y += 20)
            badge_render(device.data() + 240 * y, y, std::min(20, b - y));
        if (i % 41 == 0 || i < 800) {
            reference.fill(0xabcd);
            for (int y = 0; y < 320;) {
                int h = std::min(320 - y, 1 + int(hash32(y + i) % 20));
                badge_render(reference.data() + y * 240, y, h);
                y += h;
            }
            if (device != reference) {
                auto pos =
                    std::mismatch(device.begin(), device.end(), reference.begin()).first - device.begin();
                fprintf(stderr, "Different cache at step %u (%d,%d) in dirty range [%d,%d)\n", i,
                        (int)pos % 240, (int)pos / 240, a, b);
                return 1;
            }
            ++comparisons;
        }
    }
    assert(starts == 90 && drops == 90);
    printf("PASS 3600 simulated seconds: %u RGB565 frames, %u exact comparisons, %u connects and %u losses, "
           "one timer rollover\n",
           frames, comparisons, starts, drops);
}

#include "../shared/badge.cpp"
#include <array>
#include <cassert>
#include <cstdio>
namespace {
constexpr const char *snapshot = "S2,1800000000,0,0,2,7,1800000000,10080,77,1800001000,0,-1,0";
constexpr const char *lit = "P2,0,0,0";
constexpr const char *dark = "P2,2,2,0";
void receive(uint32_t ms, const char *line) {
    assert(badge_receive(ms, line));
}
bool tick(uint32_t ms, bool full = false) {
    int a = -1, b = -1;
    bool draw = badge_tick(ms, &a, &b);
    if (full && (!draw || a != 0 || b != 320)) {
        fprintf(stderr, "bad tick ms=%u stage=%d progress=%d y0=%d end=%d\n", ms, screen.phase,
                screen.progress(), a, b);
        abort();
    }
    return draw;
}
void init(uint32_t ms = 0, uint32_t prefs = 0) {
    badge_init(ms, prefs);
    badge_link(ms, 1);
    receive(ms, lit);
    receive(ms, snapshot);
    tick(ms, true);
}
void compare() {
    static std::array<uint16_t, 76800> fast, check;
    fast.fill(0x11);
    check.fill(0x22);
    for (int y = 0; y < 320; y += 20)
        badge_render(fast.data() + 240 * y, y, 20);
    for (int y = 0; y < 320;) {
        int n = std::min(320 - y, 1 + (y * 29 + int(s.now % 53)) % 20);
        badge_render(check.data() + 240 * y, y, n);
        y += n;
    }
    if (fast != check) {
        int pos = int(std::mismatch(fast.begin(), fast.end(), check.begin()).first - fast.begin());
        fprintf(stderr, "split differs at %d,%d, phase %d, t=%u, progress=%d\n", pos % 240, pos / 240,
                badge_power_phase(), s.now, screen.progress());
        std::abort();
    }
}
void cycle() {
    uint32_t t = UINT32_MAX - 77000;
    init(t, 0xcae100a0);
    badge_sound();
    for (int i = 0; i < 120; i++) {
        t += 5000;
        receive(t, dark);
        receive(t, snapshot);
        for (int k = 0; k < 3000; k += 50) {
            tick(t + k, true);
            assert(badge_power_phase() == 1 && !badge_mic() && !badge_sound());
            if (i < 3 || k == 1100) compare();
        }
        assert(!tick(t + 3000) && badge_sleeping() && !badge_brightness());
        for (auto event : {"E2,1", "E2,2", "E2,3", "E2,4"})
            receive(t + 3250, event);
        badge_sensors(30 + i % 70, 0, 0, 100);
        receive(t + 3300, dark);
        receive(t + 3300, snapshot);
        assert(!tick(t + 3300) && !badge_sound() && !badge_mic() && s.count == 7 && s.active == 2);
        receive(t + 3450, lit);
        receive(t + 3450, snapshot);
        for (int k = 0; k < 1500; k += 50) {
            tick(t + 3450 + k, true);
            assert(badge_power_phase() == 3 && !badge_sleeping());
            if (i < 3) compare();
        }
        tick(t + 4950, true);
        assert(!badge_sleeping() && badge_brightness() > 0 && s.act == Act::none);
    }
}
void disconnect() {
    init();
    badge_link(1500, 0);
    tick(601499);
    assert(badge_power_phase() == 0);
    tick(601500, true);
    assert(badge_power_phase() == 1);
    compare();
    tick(603510, true);
    compare();
    assert(!tick(604500) && badge_sleeping());
    badge_key(605000, 0, 1);
    tick(605000, true);
    tick(606000);
    badge_key(606100, 0, 0);
    tick(606501);
    assert(!badge_mic() && s.mood == 0 && !badge_sleeping());
    tick(1205000);
    assert(!badge_sleeping());
    init();
    receive(1600, dark);
    tick(1600);
    tick(4600);
    badge_link(4700, 0);
    assert(!tick(4800) && !tick(2000000) && badge_sleeping());
    badge_link(2001000, 1);
    receive(2001000, dark);
    receive(2001000, snapshot);
    assert(!tick(2001000) && !badge_sound());
    badge_key(2001200, 2, 1);
    tick(2001200, true);
    tick(2001800);
    badge_key(2001890, 2, 0);
    tick(2002800);
    assert(!s.reveal && s.act == Act::none && badge_power_phase() == 0);
    uint8_t status[16] = {};
    badge_report(status);
    assert(status[11] == 5 && status[12] == Lit && status[14] == 60 && status[15] == 2);
    for (int i = 1; i <= 5; i++) {
        uint32_t ms = 2001890 + 10000 * i;
        receive(ms, dark);
        receive(ms, snapshot);
        tick(ms);
        assert(badge_power_phase() == 0);
        badge_report(status);
        assert(status[14] == 60 - 10 * i && (status[11] & 4));
    }
    badge_key(2053900, 0, 1);
    badge_key(2053960, 0, 0);
    assert(s.mood == 1);
    for (int i = 1; i <= 6; i++) {
        uint32_t ms = 2053960 + 10000 * i;
        receive(ms, dark);
        receive(ms, snapshot);
        tick(ms);
        assert(badge_power_phase() == (i < 6 ? 0 : 1));
        badge_report(status);
        assert(status[14] == 60 - 10 * i && bool(status[11] & 4) == (i < 6));
    }
    tick(2116960);
    assert(badge_sleeping());
    badge_report(status);
    assert(status[9] == 0 && status[12] == Sleeping);
    badge_passkey(123456);
    tick(2117000, true);
    assert(!badge_sleeping() && badge_brightness() > 0);
    badge_passkey(-1);
    tick(2117020);
    init();
    receive(20, "P2,0,6,3600");
    badge_link(21, 0);
    tick(3599900);
    assert(badge_power_phase() == 0);
    badge_report(status);
    assert(status[15] == 6);
    tick(3600020);
    assert(badge_power_phase() == 1);
    badge_report(status);
    assert(status[15] == 0);
    init();
    receive(0, "C2,100,0,5,0");
    tick(35001);
    tick(2500000);
    assert(!s.online && badge_power_phase() == 0);
    // P2 alone never proves online presence or carries a stale power request
    // into an unrelated authenticated session.
    badge_init(0, 0);
    badge_link(10, 1);
    receive(11, dark);
    assert(!s.online);
    badge_link(12, 0);
    badge_link(13, 1);
    receive(14, snapshot);
    tick(15);
    assert(badge_power_phase() == Lit && screen.reason == 0);
}
void configuration() {
    // Config writes and acknowledgements continue while the panel is dark.
    init();
    receive(1400, dark);
    tick(1400);
    assert(!tick(4400) && badge_sleeping());
    receive(4401, "C2,9,0,2,3");
    receive(4402, "C2,10,1,3,1");
    assert(!tick(4402) && badge_sleeping() && !badge_sound());
    uint8_t status[16] = {};
    badge_report(status);
    assert(status[2] == 2 && status[4] == 10 && status[6] == 1 && status[8] == 3 && !status[9]);
    assert(status[11] == 3 && status[12] == Sleeping && status[15] == 2);
    receive(4403, "C2,11,2,4,0");
    tick(4403, true);
    assert(badge_power_phase() == Rising && !screen.automatic);
    tick(5903, true);
    assert(badge_brightness() == 68 && !badge_sound());
    receive(5910, dark);
    receive(5910, snapshot);
    tick(5910);
    assert(badge_power_phase() == Lit && !screen.automatic);
    receive(5920, "P2,2,5,0");
    tick(5920);
    assert(badge_power_phase() == Fading); // explicit standby still works
    assert(!tick(8920));
    receive(8930, "P2,0,6,1");
    tick(8930);
    assert(badge_power_phase() == Rising && screen.holdMs == 1000);
    tick(10430);
    badge_report(status);
    assert(!status[15] && !screen.holdMs && status[13] == 10);
    for (int minutes : {0, 1, 5, 10, 30}) {
        init();
        char text[24];
        snprintf(text, sizeof text, "C2,1,0,5,%d", minutes);
        receive(20, text);
        uint32_t prefs = badge_prefs();
        init(30, prefs);
        badge_report(status);
        assert(status[13] == minutes && !status[2]);
        badge_link(100, 0);
        uint32_t deadline = 100 + 60000u * (minutes ? minutes : 60);
        tick(deadline - 1);
        assert(badge_power_phase() == Lit);
        tick(deadline);
        assert(badge_power_phase() == (minutes ? Fading : Lit));
    }
}
void inputs() {
    init();
    for (auto bad : {"P1,0,0,600,0,3", "P2,1", "P2,2,7,0", "P2,2,1,4000", "P2,1,1,0,", "P2,3,0,0", "P2,0,1,0",
                     "P2,2,1,1", "P2,2,2,-1", "P2,0,6,0", "P2,0,6,3601", "P2,2,2,9999999999999",
                     "P2,0,0,600,0,3", "P2,+1,1,0", "P2,2,2,0x00"})
        assert(!badge_receive(1, bad));
    assert(screen.request == 0 && screen.offlineIndex == 0 && !screen.holdMs);
    receive(1500, "P2,1,1,0");
    tick(1500);
    assert(badge_brightness() == 15 && badge_power_phase() == 4);
    assert(!tick(1700));
    receive(1850, dark);
    tick(1850);
    tick(3150);
    badge_key(3200, 1, 1);
    tick(3200, true);
    badge_key(3250, 1, 0);
    assert(s.act == Act::none && s.page < 0);
    init();
    badge_key(1500, 2, 1);
    tick(2200);
    assert(s.reveal);
    receive(2300, dark);
    assert(!tick(2300) && !s.reveal && badge_sleeping());
    badge_key(2400, 2, 0);
    receive(2500, lit);
    tick(2500, true);
    assert(badge_power_phase() == Rising && s.act == Act::none);
    tick(4000, true);
    assert(badge_power_phase() == Lit && !s.reveal);
    badge_key(4100, 0, 1);
    tick(4650);
    assert(badge_mic());
    receive(4651, "P2,2,3,0");
    tick(4651, true);
    assert(badge_power_phase() == Fading && !badge_mic() && !badge_sound());
    init();
    badge_key(2000, 1, 1);
    tick(2600);
    badge_key(2600, 1, 0);
    int ms = 2600;
    auto key = [&](int k) {
        badge_key(ms += 55, k, 1);
        badge_key(ms += 55, k, 0);
        tick(ms);
    };
    key(1);
    assert(s.page == 1);
    key(2);
    assert(!screen.automatic && !badge_unpair());
    badge_key(ms + 10, 1, 1);
    badge_key(ms + 620, 1, 0);
    assert(s.page == -1);
    auto prefs = badge_prefs();
    assert((prefs & 512) && !(prefs & 0x600c));
    init(0, prefs | 0x600c);
    assert(badge_prefs() == prefs);
    receive(1000, dark);
    tick(1000);
    assert(badge_power_phase() == Lit && !screen.automatic);
    receive(1010, "P2,2,5,0");
    tick(1010, true);
    assert(badge_power_phase() == Fading);
    assert(!tick(4010) && badge_sleeping());
    for (int idx = 0; idx < 5; idx++) {
        screen.offlineIndex = idx;
        uint32_t saved = badge_prefs();
        badge_init(10, saved | 0x600c);
        assert(!screen.automatic && screen.offlineIndex == idx && saved == badge_prefs());
    }
    badge_link(11, 0);
    assert(!badge_receive(12, lit));
}
} // namespace
int main() {
    cycle();
    disconnect();
    inputs();
    configuration();
    puts("PASS 120 sleep/wake cycles, P2 parser, dark events, strip rendering, timers, privacy, offline and "
         "NVS");
}

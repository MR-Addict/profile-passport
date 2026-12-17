// White-box contract checks against the same compiled state machine as the badge.
#include "../shared/badge.cpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <limits>
static void tick(uint32_t t) {
    int a, b;
    badge_tick(t, &a, &b);
}
static void connect(uint32_t t = 0) {
    badge_link(t, 1);
    assert(badge_receive(t, "S2,1800000000,480,0,2,7,1800000000,10080,77,1800001000,0,-1,0"));
}
static void timeline() {
    badge_init(0, 0);
    assert(epoch() == 0 && fuel() == -1 && !badge_mic() && !badge_sound() && badge_bluetooth());
    assert(!badge_receive(0, "E2,1"));
    connect();
    assert(s.active == 2 && s.count == 7 && fuel() == 77 && !fresh(s.quota[1]));
    tick(1200);
    assert(s.act == Act::none);
    assert(badge_receive(1200, "E2,1") && s.act == Act::award);
    tick(4600);
    assert(s.act == Act::none);
    assert(badge_receive(4600, "E2,2") && s.act == Act::stretch);
    tick(6700);
    assert(badge_receive(6700, "E2,3") && s.count == 7);
    assert(badge_receive(6750, "S2,1800000007,-240,1,0,7,1800000007,10080,76,1800001000,300,0,1800000017"));
    assert(s.zone == -240 && fuel() == 0);
    tick(17000);
    assert(!fresh(s.quota[1]) && fuel() == 76);
    assert(badge_receive(18000, "S2,1800000018,0,0,0,7,1800000018,10080,70,1800001000,300,100,1800010800"));
    assert(s.act == Act::restore);
    tick(53001);
    assert(!s.online && fuel() == -1 && s.active == 0 && epoch() == 1800000053);
    assert(!badge_receive(54000, "E2,1"));
    assert(badge_receive(54000, "S2,1800000054,0,0,1,7,1799999850,10080,40,1800001000,0,-1,0"));
    assert(fuel() == -1);
    assert(badge_receive(54000, "S2,1800000054,0,0,1,7,0,0,-1,0,0,-1,0"));
    assert(fuel() == -1);
    assert(badge_receive(54000, "S2,1800057599,0,0,1,7,0,0,-1,0,0,-1,0"));
    tick(55000);
    assert(s.count == 0 && secondsToday() == 0);
}
static void inputs() {
    badge_init(0, 0);
    connect();
    for (auto text : {"", "E2,9", "E2,12", "X1", "S2,12,", "S2,1800000000,0,0,1,1,0,0,101,0,0,-1,0",
                      "S2,1800000000,0,0,0,0,0,0,-1,0,0,-1,0;", "S2,29999999999,0,0,0,0,0,0,-1,0,0,-1,0",
                      "S2,1800000000,0,0,-1,0,0,0,-1,0,0,-1,0"}) {
        assert(!badge_receive(1, text));
        assert(s.active == 2 && s.count == 7);
    }
    badge_key(5, 0, 1);
    badge_key(84, 0, 0);
    assert(s.mood == 1);
    badge_key(110, 2, 1);
    tick(629);
    assert(!s.reveal);
    tick(630);
    assert(s.reveal);
    badge_key(636, 2, 0);
    assert(!s.reveal);
    badge_key(700, 2, 1);
    tick(800);
    badge_key(880, 2, 0);
    assert(s.act == Act::wave);
    badge_key(900, 0, 1);
    tick(1450);
    badge_key(1510, 0, 0);
    assert(badge_mic());
    badge_sensors(4, 100, 100, 54);
    tick(1700);
    assert(s.wind == 54 && badge_brightness() <= 15);
    badge_key(1700, 2, 1);
    badge_key(1750, 2, 0);
    assert(s.wind == 100 && !s.reveal);
    tick(4450);
    assert(!badge_mic());
    badge_sensors(-1, 0, 0, 0);
    badge_key(4460, 1, 1);
    tick(5000);
    badge_key(5010, 1, 0);
    assert(s.page == 0);
    auto press = [](int k) {
        uint32_t t = s.now + 150;
        badge_key(t, k, 1);
        badge_key(t + 35, k, 0);
    };
    press(2);
    assert(s.light == 3);
    press(1);
    press(2);
    assert(!screen.automatic);
    press(1);
    press(2);
    assert(s.audio && badge_sound());
    assert(!badge_sound());
    press(1);
    press(2);
    assert(s.menu == Menu::Bluetooth && s.page == 0 && s.revision == 4);
    press(2);
    assert(!s.radio && !s.online && s.revision == 5);
    press(1);
    press(2);
    assert(s.menu == Menu::Unpair && s.page == 0 && !badge_unpair());
    press(2);
    assert(s.menu == Menu::Bluetooth && s.page == 1 && !badge_unpair());
    press(2);
    press(1);
    press(2);
    assert(badge_unpair() && !badge_unpair() && s.radio && s.revision == 6 && s.page == -1);
    assert(!s.receivedEpoch && s.quota[0].left == -1);
    auto p = badge_prefs();
    badge_init(0, p);
    assert(s.mood == 1 && s.audio && !screen.automatic && s.light == 3 && !s.revision);
    badge_passkey(0);
    press(0);
    assert(s.mood == 1);
    badge_passkey(-1);
    uint32_t nearWrap = UINT32_MAX - 220;
    badge_init(nearWrap, 0);
    connect(nearWrap);
    tick(1800);
    assert(epoch() == 1800000002 && s.online);
}
using Report = std::array<uint8_t, 16>;
static Report report() {
    Report a{}, b{};
    badge_report(a.data());
    badge_report(b.data());
    assert(a == b); // Sending a report must not consume an acknowledgement.
    return a;
}
static void commands() {
    badge_init(0, 0);
    const Report initial = {0x52, 2, 0, 0, 0, 0, 0, 255, 2, 42, 0, 1, Lit, 10, 0, 0};
    assert(report() == initial);
    for (auto line : {"S2,1800000000,480,0,2,7,0,0,-1,0,0,-1,0", "E2,1", "P2,2,5,0", "C2,77,0,2,3"})
        assert(!badge_receive(2, line) && report() == initial);
    connect(10);
    for (auto old : {"S1,1800000000,0,0,0,0,0,0,-1,0,0,-1,0", "E1,1", "P1,2,1,600,0,3", "C1,1,0,2,0"})
        assert(!badge_receive(11, old) && report() == initial);
    assert(badge_receive(20, "C2,513,0,2,4"));
    badge_sensors(11, 0, 0, 0);
    tick(20);
    const Report capped = {0x52, 2, 1, 0, 1, 2, 1, 11, 4, 15, 0, 1, Lit, 10, 0, 0};
    assert(report() == capped); // configured 100%, actual 15% on low battery
    assert(badge_receive(21, "C2,514,1,2,4"));
    assert(s.revision == 1 && report()[4] == 2 && report()[6] == 1);
    assert(!badge_receive(22, "C2,515,0,2,0"));
    assert(s.light == 4 && s.revision == 1 && report()[4] == 3 && report()[6] == 2);
    assert(badge_receive(23, "P2,1,1,0"));
    assert(badge_receive(24, "E2,1"));
    connect(25);
    assert(report()[6] == 2 && report()[4] == 3);
    const uint32_t stable = badge_prefs();
    auto previous = report();
    for (auto bad : {"C2,", "C2,,1,1,2", "C2,0,1,1,2", "C2,-7,1,1,2", "C2,65536,1,1,3", "C2,89x,1,1,2",
                     "C2,999999999999,1,1,2"}) {
        assert(!badge_receive(26, bad) && report() == previous && badge_prefs() == stable);
    }
    for (auto bad :
         {"C2,89,65536,2,2", "C2,89,1,0,1", "C2,89,1,1,4", "C2,89,1,2,5", "C2,89,1,3,2", "C2,89,1,4,2",
          "C2,89,1,5,2", "C2,89,1,5,60", "C2,89,1,6,0", "C2,89,1,7,1", "C2,89,1,1,-1", "C2,89,1,,0",
          "C2,89,1,1,2,", "C2,89,1,1,", "C2,89,1,1,0xa", "C2,89,1,1,9999999999999"}) {
        assert(!badge_receive(26, bad));
        assert(s.revision == 1 && report()[6] == 3 && badge_prefs() == stable);
        assert(badge_bluetooth() && !badge_unpair());
    }
    assert(report()[4] == 89);
    // A key can preempt the central both before and after the release.
    badge_key(50, 0, 1);
    assert(!badge_receive(55, "C2,399,1,1,3") && report()[6] == 2);
    badge_key(95, 0, 0);
    assert(s.mood == 1 && s.revision == 2);
    assert(!badge_receive(96, "C2,400,1,1,3") && s.mood == 1 && report()[6] == 2);
    assert(badge_receive(97, "C2,401,2,1,3") && s.mood == 3);
    assert(badge_receive(98, "C2,402,3,3,1") && s.audio);
    assert(badge_receive(99, "C2,403,4,4,0") && !screen.automatic);
    assert(badge_receive(100, "C2,65535,5,5,30"));
    badge_sensors(99, 0, 0, 0);
    tick(101);
    const Report updated = {0x52, 2, 6, 0, 255, 255, 1, 99, 4, 100, 3, 2, Lit, 30, 0, 1};
    assert(report() == updated);
    badge_link(102, 0);
    assert(!report()[4] && !report()[5] && !report()[6] && report()[2] == 6);
    assert(!badge_receive(103, "C2,15,6,1,1") && !report()[6]);
    connect(104);
    assert(!report()[6] && s.revision == 6);
    uint32_t prefs = badge_prefs();
    badge_init(105, prefs);
    assert(badge_prefs() == prefs && s.light == 4 && s.audio && s.mood == 3 && !screen.automatic);
    assert(report()[13] == 30 && !s.revision && !report()[6]);
    connect(106);
    s.revision = UINT16_MAX;
    assert(badge_receive(107, "C2,1,65535,5,1"));
    assert(!report()[2] && !report()[3] && report()[13] == 1);
    assert(!badge_receive(108, "C2,2,65535,5,0") && report()[6] == 2 && report()[13] == 1);
}

static void preferences() {
    constexpr uint32_t tag = 0xcae10000U, defaults = tag | 0x20;
    // Exhaust every payload. Invalid records must never restore even one field.
    for (uint32_t word = 0; word <= UINT16_MAX; ++word) {
        const bool reserved = (word & 12) || (word >> 13);
        const bool valid = !reserved && ((word >> 4) & 7) < 5 && (word >> 10) < 5;
        badge_init(42, tag | word);
        assert(badge_prefs() == (valid ? (tag | word) : defaults));
    }
    for (int bit = 16; bit < 32; ++bit) {
        badge_init(42, (tag ^ (1u << bit)) | 0x13c3);
        assert(badge_prefs() == defaults);
    }
}

static void otaMenu() {
    badge_init(0, 0);
    connect();
    uint32_t ms = 100;
    auto key = [&](int k, int hold = 95) {
        badge_key(ms += 30, k, 1);
        tick(ms += hold);
        badge_key(ms, k, 0);
    };
    key(1, 600);
    assert(s.menu == Menu::Settings && s.page == 0);
    // Long-press ▲ inside Settings opens the OTA confirmation at Cancel.
    key(0, 520);
    assert(s.menu == Menu::Ota && s.page == 0 && !badge_ota());
    // Confirming Cancel returns to Settings without requesting OTA.
    key(2);
    assert(s.menu == Menu::Settings && s.page == 0 && !s.otaRequested && !badge_ota());
    // Long-press ▼ also returns to Settings from the OTA menu.
    key(0, 520);
    assert(s.menu == Menu::Ota && s.page == 0);
    key(1, 600);
    assert(s.menu == Menu::Settings && s.page == 0 && !badge_ota());
    // Selecting Start and confirming closes the menu and requests OTA once.
    key(0, 520);
    assert(s.menu == Menu::Ota && s.page == 0);
    key(1);
    assert(s.menu == Menu::Ota && s.page == 1);
    key(2);
    assert(s.menu == Menu::Settings && s.page == -1 && s.otaRequested);
    assert(badge_ota() == 1 && badge_ota() == 0 && !s.otaRequested);
}

static void menus() {
    for (int event = 0; event < 4; ++event) {
        badge_init(0, 0);
        connect();
        uint32_t ms = 100;
        auto key = [&](int k, int hold = 95) {
            badge_key(ms += 30, k, 1);
            tick(ms += hold);
            badge_key(ms, k, 0);
        };
        key(1, 600);
        key(0);
        assert(s.menu == Menu::Settings && s.page == 3);
        key(2);
        key(1);
        key(2);
        assert(s.menu == Menu::Unpair && s.page == 0);
        key(1);
        assert(s.page == 1 && !s.revision);
        if (event == 0) {
            key(1, 600);
            assert(s.menu == Menu::Bluetooth && s.page == 1);
            key(1, 600);
            assert(s.menu == Menu::Settings && s.page == 3);
            key(1, 600);
        } else if (event == 1) {
            tick(ms + 30001);
        } else if (event == 2) {
            badge_passkey(123456);
            tick(ms + 10);
            badge_passkey(-1);
        } else {
            assert(badge_receive(ms, "P2,2,5,0"));
            tick(ms + 1);
            assert(badge_sleeping());
        }
        assert(s.menu == Menu::Settings && s.page == -1 && !s.reveal && !badge_unpair() && !s.revision);
    }
}
// Emulate a 1 ms kernel tick and the display task's fast / slow polls.
static void cadence() {
    badge_init(0, 0);
    connect();
    int frames = 0;
    uint32_t previous = 0;
    for (uint32_t ms = 0; ms < 9000;) {
        int a, b;
        if (badge_tick(ms, &a, &b)) {
            if (ms > 2000 && ms < 8000) {
                frames++;
                if (previous) assert(ms - previous >= 41 && ms - previous <= 59);
                previous = ms;
            }
            ms += (a ? 29 : 41) + 2;
        } else
            ms += 9;
    }
    assert(frames >= 119 && frames <= 121);
    int a, b;
    assert(badge_tick(12000, &a, &b));
    assert(!badge_tick(12001, &a, &b));
}
int main() {
    cadence();
    timeline();
    inputs();
    commands();
    preferences();
    menus();
    otaMenu();
    std::puts("PASS v2 reports, conflict handling, revisions, menu safety, OTA trigger, auth, quota windows and rollover");
}

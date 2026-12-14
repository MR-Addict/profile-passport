// Replay the same serialized input as firmware. Compare the retained LCD image
// with a freshly painted full frame, including every animated night sky strip.
#include "../shared/badge.cpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>

static void snapshot(uint32_t now, int hour, int tasks, int count) {
    char wire[100];
    snprintf(wire, sizeof wire, "S2,%u,0,0,%d,%d,0,0,-1,0,0,-1,0", 1797206400u + hour * 3600, tasks, count);
    assert(badge_receive(now, wire));
}

static void frame(uint32_t now, int expect = 0) {
    static std::array<uint16_t, 240 * 320> cached, reference;
    int y, end;
    if (!badge_tick(now, &y, &end)) {
        if (expect) fprintf(stderr, "Missing frame t=%u, prev=%u act=%d\n", now, s.frame, int(s.act));
        assert(!expect);
        return;
    }
    assert(y == 0 && (expect == 0 || end == expect));
    for (; y < end; y += 20)
        badge_render(cached.data() + y * 240, y, std::min(20, end - y));
    reference.fill(0xbada);
    for (int r = 0; r < 320;) {
        int n = std::min(320 - r, 1 + int(hash32(now + r) % 20));
        badge_render(reference.data() + r * 240, r, n);
        r += n;
    }
    if (reference != cached) {
        auto p = std::mismatch(reference.begin(), reference.end(), cached.begin()).first - reference.begin();
        fprintf(stderr, "Raster mismatch at %u ms, (%d,%d), act=%d end=%d\n", now, int(p % 240), int(p / 240),
                int(s.act), end);
        std::abort();
    }
}

static void tap(uint32_t end, int key) {
    badge_key(end - 45, key, 1);
    badge_key(end, key, 0);
    frame(end, 320);
}

static void checkProfile() {
    static uint16_t card[240 * 320];
    badge_render(card, 0, 320);
    // A stale Unifont subset would silently leave an empty 16px cell.
    auto text = [](int x, int y, int count, int step, Color inkColor) {
        for (int i = 0; i < count; ++i, x += step) {
            int strokes = 0;
            for (int j = 0; j < 16; ++j) {
                auto *row = card + 240 * (y + j) + x;
                strokes += std::count(row, row + 16, rgb(inkColor));
            }
            assert(strokes > 0);
        }
    };
    text(100, 62, 5, 17, moodInk[s.mood]);
    text(21, 118, 8, 18, 0x11293a);
    text(21, 159, 8, 18, 0x11293a);
    text(130, 282, 5, 17, 0x11293a);
    // Check every QR module and its four-module quiet zone, except rounded corners.
    for (int y = 0; y < 111; ++y)
        for (int x = 0; x < 111; ++x) {
            int i = x / 3 - 4, j = y / 3 - 4;
            bool row = j >= 0 && j < 29, col = i >= 0 && i < 29;
            if (!row && !col) continue;
            bool dark = row && col && (identity::profileQR[j] & (1u << i));
            assert(card[(193 + y) * 240 + 14 + x] == rgb(dark ? ink : 0xffffff));
        }
}

static void journey(uint32_t start) {
    tap(start - 1100, 1);
    const uint32_t stride = s.power >= 0 && s.power <= 12 ? 100 : 50;
    for (uint32_t i = stride; i <= 400; i += stride)
        frame(start - 1100 + i, 320);
    assert(s.card && !s.flipping);
    checkProfile();
    for (int j = 0; j < 3; ++j) {
        tap(start - 500 + j * 250, 2);
        assert(s.card == (j < 2));
    }
    assert(s.act == Act::portal && !s.card);
}

static void sequence(int hour) {
    badge_init(0, 0xcae100a0);
    badge_link(0, 1);
    snapshot(0, hour, 0, 4);
    for (unsigned t = 0; t < 1300; t += 50)
        frame(t);
    snapshot(1300, hour, 1, 4);
    assert(badge_receive(1300, "E2,4"));
    for (unsigned t = 1300; t < 1950; t += 50)
        frame(t);
    assert(s.table.position(1900) == 100);
    snapshot(1950, hour, 2, 4);
    for (unsigned t = 1950; t < 2600; t += 50)
        frame(t);
    assert(s.auxiliary.position(2550) == 100);
    assert(badge_receive(2600, "E2,3"));
    for (unsigned t = 2600; t < 5800; t += 50) {
        frame(t, t == 2600 ? 320 : 220);
        assert(s.act == Act::letter && s.count == 4);
        int sound = badge_sound();
        assert(sound == (t == 2600 ? 3 : t == 3700 ? 5 : t == 4850 ? 6 : 0));
    }
    frame(5800);
    snapshot(5900, hour, 1, 5);
    frame(5900);
    assert(s.count == 5);
    assert(badge_receive(5950, "E2,1"));
    for (unsigned t = 5950; t < 9150; t += 50) {
        if (t == 6300) {
            snapshot(t, hour, 0, 6);
            assert(badge_receive(t, "E2,1"));
            assert(badge_receive(t, "E2,3"));
        }
        if (t == 8450) {
            snapshot(t, hour, 0, 7);
            assert(badge_receive(t, "E2,1"));
            assert(badge_receive(t, "E2,2"));
        }
        frame(t, t >= 5950 + kPinMs ? 320 : 0);
        int sound = badge_sound();
        assert(sound == (t == 5950 ? 2 : t == 7750 ? 4 : t == 8250 ? 6 : 0));
        assert(s.start == 5950 && s.act == Act::award);
        assert(s.count == (t < 6300 ? 5 : t < 8450 ? 6 : 7));
    }
    frame(9150);
    assert(s.act == Act::letter && s.count == 7);
    frame(12350);
    assert(s.act == Act::none);
    assert(badge_receive(12400, "E2,2"));
    for (unsigned t = 12400; t <= 14400; t += 50)
        frame(t);
    journey(15800);
    for (unsigned t = 15800; t <= 24400; t += 50) {
        frame(t);
        assert((s.act == Act::portal) == (t < 24400));
        if (t == 15800 || t == 17750 || t == 19650 || t == 21550 || t == 23450) {
            int stage = portalStage(t - 15800);
            assert(badge_sound() == (stage == 0 ? 2 : stage == 4 ? 1 : stage + 6));
        }
    }
    for (int i = 0; i < 3; ++i) {
        unsigned start = 24500 + i * 2000;
        badge_key(start, 2, 1);
        frame(start, 320);
        badge_key(start + 50, 2, 0);
        s.greeting = i;
        for (unsigned t = start + 50; t <= start + 1850; t += 50)
            frame(t);
    }
    snapshot(30500, hour, 0, 7);
    for (int i = 1; i <= 4; ++i) {
        unsigned start = 30500 + 4000 * (i - 1);
        tap(start + 60, 0);
        for (unsigned t = start + 110; t < start + 4000; t += 50)
            frame(t);
        assert(!s.switching && s.mood == i % 4);
    }
}

static void navigation() {
    badge_init(0, 0);
    badge_link(0, 1);
    snapshot(0, 17, 1, 4);
    frame(1200);
    const auto prefs = badge_prefs();
    badge_key(1300, 1, 1);
    frame(1300);
    frame(1819);
    assert(s.act == Act::none && !s.card && !s.flipping && s.page < 0);
    frame(1820, 320);
    assert(!s.card && !s.flipping && s.act == Act::none && s.page == 0);
    badge_key(1900, 1, 0);
    badge_key(2000, 1, 1);
    badge_key(2520, 1, 0);
    frame(2520, 320);
    assert(s.page < 0 && s.act == Act::none);
    badge_key(2600, 1, 1);
    badge_key(3119, 1, 0);
    frame(3119, 320);
    assert(s.flipping && s.card && s.act == Act::none && !badge_sound());
    frame(3570, 320);
    tap(3700, 2);
    tap(4501, 2);
    assert(s.card && s.taps == 1);
    tap(5100, 2);
    assert(s.card && s.taps == 2);
    badge_key(5200, 2, 1);
    frame(5720, 320);
    assert(!s.taps && s.reveal && !s.card);
    badge_key(5800, 2, 0);
    frame(5800, 320);
    assert(!s.reveal && s.act == Act::none);
    journey(7350);
    frame(7850, 220);
    frame(9350, 320); // A skipped zoom must invalidate the title.
    frame(9450, 220);
    static uint16_t before[240 * 320], after[240 * 320];
    badge_render(before, 0, 320);
    badge_key(9450, 1, 1);
    frame(9450, 320);
    badge_render(after, 0, 320);
    assert(!std::memcmp(before, after, sizeof before));
    frame(9970, 320);
    badge_key(10000, 1, 0);
    assert(s.page == 0 && s.act == Act::none);
    badge_key(10100, 1, 1);
    badge_key(10700, 1, 0);
    assert(s.page < 0 && badge_prefs() == prefs);
    journey(12000);
    badge_key(20550, 1, 1);
    frame(20600, 320);
    badge_key(20700, 1, 0);
    assert(!s.card && s.act == Act::none && s.page < 0);
    journey(22000);
    badge_key(22100, 1, 1);
    snapshot(22150, 17, 0, 5);
    assert(badge_receive(22150, "E2,1"));
    badge_key(22200, 1, 0);
    frame(22200, 320);
    assert(s.act == Act::award && !s.card && s.count == 5);
    frame(25400);
    journey(26700);
    assert(badge_receive(26800, "E2,3") && s.act == Act::letter);
    tap(27000, 1);
    badge_link(27100, 0);
    badge_sensors(10, 0, 0, 0);
    for (unsigned t = 27100; t <= 28000; t += 100)
        frame(t);
    assert(s.card && !s.online && !s.reveal && !badge_mic() && badge_prefs() == prefs);
    tap(28100, 0);
    assert(!s.card && s.mood == 1);
    frame(28600);
    journey(30000);
    tap(30200, 1);
    assert(!s.card && s.act == Act::none);
}

static void trial(bool boost, bool low, int level) {
    badge_init(0, 0xcae100a0);
    badge_sensors(low ? 10 : 85, 0, 0, 0);
    badge_key(500, 0, 1);
    frame(500);
    frame(1019);
    assert(!badge_mic());
    frame(1020);
    assert(badge_mic());
    badge_key(1100, 0, 0);
    for (unsigned t = 1120; t < 4020; t += 50) {
        if (boost && t == 1220) {
            badge_key(t - 10, 2, 1);
            badge_key(t, 2, 0);
        }
        badge_sensors(low ? 10 : 85, 0, 0, level);
        frame(t);
        assert(badge_mic() && !badge_sound());
    }
    frame(4020);
    assert(!badge_mic() && s.act == Act::letter && !s.reveal);
    assert(s.energy == (boost || level ? 100 : 0));
    for (unsigned t = 4070; t <= 7220; t += 50)
        frame(t);
    assert(!s.online && s.count == 0 && s.act == Act::none && s.mood == 0);
}

static void lateCompletionAndPrivacy() {
    badge_init(0, 0);
    badge_link(0, 1);
    snapshot(0, 22, 1, 5);
    frame(0, 320);
    frame(1200, 320);
    assert(badge_receive(1300, "E2,3"));
    for (unsigned t = 1300; t <= 4500; t += 50) {
        if (t == 3800) {
            assert(s.act == Act::letter && s.count == 5);
            snapshot(t, 22, 0, 6);
            assert(badge_receive(t, "E2,1"));
        }
        frame(t);
        if (t >= 3800 && t < 4500) assert(s.act == Act::award && s.start == 3800);
        assert(s.count == (t < 3800 ? 5 : 6));
    }
    badge_key(4600, 2, 1);
    frame(4600, 320);
    frame(5120, 320);
    assert(s.reveal);
    assert(badge_receive(5300, "P2,2,5,0"));
    frame(5300);
    assert(badge_sleeping() && !s.reveal);
    badge_key(5400, 2, 0);
    assert(badge_receive(5500, "P2,0,0,0"));
    for (unsigned t = 5500; t <= 7000; t += 50)
        frame(t, 320);
    assert(!badge_sleeping() && !s.reveal && s.count == 6);
    frame(7150, 220);
}

int main() {
    for (int hour : {6, 14, 17, 22})
        sequence(hour);
    trial(false, false, 0);
    trial(false, true, 80);
    trial(true, true, 0);
    lateCompletionAndPrivacy();
    navigation();
    puts("PASS four moods, card, hidden trip, separate greetings and awards, four skies, 20-row vs full "
         "scene");
}

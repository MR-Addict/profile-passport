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
        fprintf(stderr, "Raster mismatch at %u ms, (%d,%d), act=%d end=%d\n",
                now, int(p % 240), int(p / 240), int(s.act), end);
        std::abort();
    }
}

static void sequence(int hour) {
    badge_init(0, 0xcae100a0);
    badge_link(0, 1);
    snapshot(0, hour, 0, 4);
    for (unsigned t = 0; t < 1300; t += 50) frame(t);
    snapshot(1300, hour, 1, 4);
    assert(badge_receive(1300, "E2,4"));
    for (unsigned t = 1300; t < 1950; t += 50) frame(t);
    assert(s.table.position(1900) == 100);
    snapshot(1950, hour, 2, 4);
    for (unsigned t = 1950; t < 2600; t += 50) frame(t);
    assert(s.auxiliary.position(2550) == 100);
    assert(badge_receive(2600, "E2,3"));
    for (unsigned t = 2600; t < 5800; t += 50) {
        frame(t, t == 2600 ? 320 : 220);
        assert(s.demo && s.count == 4 && s.fleet == 4);
        int sound = badge_sound();
        assert(sound == (t == 2600 ? 3 : t == 4400 ? 4 : t == 4900 ? 5 : t == 5500 ? 6 : 0));
    }
    frame(5800);
    snapshot(5900, hour, 1, 5);
    frame(5900);
    assert(s.count == 5 && s.fleet == 4);
    assert(badge_receive(5950, "E2,1"));
    for (unsigned t = 5950; t < 9150; t += 50) {
        if (t == 6300) {
            snapshot(t, hour, 0, 6);
            assert(badge_receive(t, "E2,1"));
            assert(badge_receive(t, "E2,3"));
        }
        if (t == 8450) {
            assert(s.destination == 6);
            snapshot(t, hour, 0, 7);
            assert(badge_receive(t, "E2,1"));
            assert(badge_receive(t, "E2,2"));
        }
        frame(t);
        if (t >= 8450) assert(s.destination == 6);
        assert(s.start == 5950 && !s.demo);
        assert(s.fleet == (t < 8850 ? 4 : 7));
    }
    frame(9150);
    assert(s.act == Act::none);
    assert(badge_receive(9200, "E2,2"));
    for (unsigned t = 9200; t <= 11200; t += 50) frame(t);
    badge_key(11300, 1, 1);
    frame(11300);
    badge_key(11400, 1, 0);
    for (unsigned t = 11400; t <= 20000; t += 50) {
        frame(t);
        assert((s.act == Act::portal) == (t < 20000));
        if (t == 11400 || t == 13350 || t == 15250 || t == 17150 || t == 19050) {
            int stage = portalStage(t - 11400);
            assert(badge_sound() == (stage == 0 ? 2 : stage == 4 ? 1 : stage + 6));
        }
    }
    for (int i = 0; i < 3; ++i) {
        unsigned start = 20100 + i * 2000;
        badge_key(start, 2, 1);
        frame(start, 320);
        badge_key(start + 50, 2, 0);
        s.greeting = i;
        for (unsigned t = start + 50; t <= start + 1850; t += 50) frame(t);
    }
    badge_key(26200, 0, 1);
    frame(26200);
    badge_key(26300, 0, 0);
    for (unsigned t = 26300; t <= 26900; t += 50) frame(t);
    assert(!s.switching && s.mood == 1);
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
    assert(s.act == Act::none && s.page < 0);
    frame(1820, 320);
    assert(s.act == Act::none && s.page == 0);
    badge_key(1900, 1, 0);
    badge_key(2000, 1, 1);
    badge_key(2520, 1, 0); // Threshold reached entirely between two ticks.
    frame(2520, 320);
    assert(s.page < 0 && s.act == Act::none);
    badge_key(2600, 1, 1);
    badge_key(3119, 1, 0);
    frame(3119, 320);
    assert(s.act == Act::portal && !badge_sound());
    frame(3619, 220);
    frame(5119, 320); // A skipped zoom still has to invalidate the title.
    frame(5219, 220);
    static uint16_t before[240*320], after[240*320];
    badge_render(before, 0, 320);
    badge_key(5219, 1, 1);
    frame(5219, 320);
    badge_render(after, 0, 320);
    assert(!std::memcmp(before, after, sizeof before)); // no hold overlay inside a trip
    frame(5739, 320);
    badge_key(5800, 1, 0);
    assert(s.page == 0 && s.act == Act::none);
    badge_key(5900, 1, 1);
    badge_key(6500, 1, 0);
    assert(s.page < 0 && badge_prefs() == prefs);
    badge_key(6610, 1, 1);
    badge_key(6710, 1, 0);
    frame(6710, 320);
    badge_key(15260, 1, 1);
    frame(15310, 320);
    badge_key(15400, 1, 0);
    assert(s.act == Act::none && s.page < 0); // release after automatic return
    badge_key(15500, 1, 1);
    badge_key(15600, 1, 0);
    badge_key(15700, 1, 1);
    snapshot(15750, 17, 0, 5);
    assert(badge_receive(15750, "E2,1"));
    badge_key(15800, 1, 0);
    frame(15800, 320);
    assert(s.act == Act::letter && !s.demo && s.fleet == 4);
    frame(18700);
    assert(s.fleet == 5);
    badge_key(19000, 1, 1);
    badge_key(19100, 1, 0);
    assert(badge_receive(19200, "E2,3") && s.act == Act::letter && s.demo);
    badge_key(19300, 1, 1);
    badge_key(19400, 1, 0);
    badge_link(19500, 0);
    badge_sensors(10, 0, 0, 0);
    for (unsigned t = 19500; t <= 28000; t += 100) frame(t);
    assert(!s.online && s.act == Act::none && !s.reveal && !badge_mic() && badge_prefs() == prefs);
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
    assert(!badge_mic() && s.act == Act::letter && s.demo && !s.reveal);
    assert(s.energy == (boost || level ? 100 : 0));
    for (unsigned t = 4070; t <= 7220; t += 50) frame(t);
    assert(!s.online && s.fleet == 0 && s.act == Act::none && s.mood == 0);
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
            assert(s.demo && s.destination == -1);
            snapshot(t, 22, 0, 6);
            assert(badge_receive(t, "E2,1"));
        }
        frame(t);
        if (t >= 3800 && t < 4500)
            assert(!s.demo && s.start == 1300 && s.destination == -1);
        assert(s.fleet == (t < 4200 ? 5 : 6));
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
    for (unsigned t = 5500; t <= 7000; t += 50) frame(t, 320);
    assert(!badge_sleeping() && !s.reveal && s.fleet == 6);
    frame(7150, 220);
}

int main() {
    for (int hour : {6, 14, 17, 22}) sequence(hour);
    trial(false, false, 0);
    trial(false, true, 80);
    trial(true, true, 0);
    lateCompletionAndPrivacy();
    navigation();
    puts("PASS mechanical cues, merged launches, anonymous trials, four skies, 20-row vs full scene");
}

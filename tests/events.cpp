// Stage 3 generic dev event bus: E2 5/6/7 acceptance, rejection and strip parity.
#include "../shared/badge.cpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
using Frame = std::array<uint16_t, 240 * 320>;

static constexpr const char *kSnapshot =
    "S2,1800000000,480,0,2,7,1800000000,10080,77,1800001000,0,-1,0";

static void tick(uint32_t now) {
    int y0 = 0, y1 = 0;
    badge_tick(now, &y0, &y1);
}

static void lifecycle(const char *line, Act expected, uint32_t duration) {
    badge_init(0, 0);
    badge_link(0, 1);
    assert(badge_receive(0, kSnapshot));
    tick(1200);
    assert(badge_receive(2000, line));
    assert(s.act == expected && s.start == 2000);
    tick(2000 + duration - 1);
    assert(s.act == expected);
    tick(2000 + duration);
    assert(s.act == Act::none);
}

static void acceptance() {
    lifecycle("E2,5", Act::alert, 2800);
    lifecycle("E2,6", Act::celebrate, 3200);
    lifecycle("E2,7", Act::stretch, 2000);

    // Offline events remain rejected and do not start an animation.
    badge_init(0, 0);
    badge_link(0, 1);
    assert(!badge_receive(10, "E2,5"));
    assert(!badge_receive(10, "E2,6"));
    assert(!badge_receive(10, "E2,7"));
    assert(s.act == Act::none);
}

static void rejection() {
    badge_init(0, 0);
    badge_link(0, 1);
    assert(badge_receive(0, kSnapshot));
    tick(1200);
    assert(s.act == Act::none);
    const char *bad[] = {
        "E2,0", "E2,8", "E2,9", "E2,12", "E2,00", "E2,10", "E2,5x",
        "E2,5,", "E2,", "E2, 5", "E2,7 ", "E2,77",
    };
    for (const char *line : bad) {
        assert(!badge_receive(1300, line));
        assert(s.act == Act::none);
    }
}

static void renderFull(Frame &f) {
    f.fill(0);
    badge_render(f.data(), 0, 320);
}

static void renderStrips(Frame &f) {
    f.fill(0);
    for (int y = 0; y < 320; y += 20) {
        std::array<uint16_t, 20 * 240> strip;
        strip.fill(0xfeed);
        badge_render(strip.data(), y, 20);
        std::copy(strip.begin(), strip.end(), f.begin() + y * 240);
    }
}

static size_t differentAbove(const Frame &a, const Frame &b) {
    size_t n = 0;
    for (size_t i = 0; i < 220 * 240; ++i)
        if (a[i] != b[i]) ++n;
    return n;
}

static bool sameBelow220(const Frame &a, const Frame &b) {
    return std::equal(a.begin() + 220 * 240, a.end(), b.begin() + 220 * 240);
}

static void scene(const char *event, uint32_t elapsed) {
    badge_init(0, 0);
    badge_link(0, 1);
    assert(badge_receive(0, kSnapshot));
    tick(1200);
    assert(s.act == Act::none);
    if (event) assert(badge_receive(2000, event));
    tick(2000 + elapsed);
}

static void rendering() {
    for (uint32_t elapsed : {400u, 1200u, 1900u}) {
        scene(nullptr, elapsed);
        assert(s.act == Act::none);
        Frame base;
        renderFull(base);
        struct Case {
            const char *line;
            Act act;
        };
        static constexpr Case cases[] = {
            {"E2,5", Act::alert},
            {"E2,6", Act::celebrate},
            {"E2,7", Act::stretch},
        };
        for (const Case &item : cases) {
            scene(item.line, elapsed);
            assert(s.act == item.act);
            Frame full, strips;
            renderFull(full);
            renderStrips(strips);
            assert(full == strips);
            assert(sameBelow220(full, base));
            assert(differentAbove(full, base) >= 40);
        }
    }
}

int main() {
    acceptance();
    rejection();
    rendering();
    std::puts("PASS E2 5/6/7 dev events, invalid E2 rejection and clipped 20-row strip parity");
    return 0;
}

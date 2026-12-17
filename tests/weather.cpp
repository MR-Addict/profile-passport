// Weather and special-date effects, S2 weather parsing and strip parity.
#include "../shared/badge.cpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
using Frame = std::array<uint16_t, 240 * 320>;

static constexpr uint32_t kNormalDay = 1797249600u; // 2026-12-14 12:00 UTC
static constexpr uint32_t kNow = 1500;

static bool sendSnapshot(uint32_t now, uint32_t epoch, int zone, int weather) {
    char line[160];
    if (weather < 0)
        std::snprintf(line, sizeof line, "S2,%u,%d,0,0,0,0,0,-1,0,0,-1,0", epoch, zone);
    else
        std::snprintf(line, sizeof line, "S2,%u,%d,0,0,0,0,0,-1,0,0,-1,0,%d", epoch, zone, weather);
    return badge_receive(now, line);
}
static void connect(uint32_t epoch, int zone = 0, int weather = -1) {
    badge_init(0, 0);
    badge_link(0, 1);
    assert(sendSnapshot(0, epoch, zone, weather));
    assert(s.weather == (weather < 0 ? 0 : weather));
}
static void scene(uint32_t epoch, int zone, int weather) {
    connect(epoch, zone, weather);
    int y0 = 0, y1 = 0;
    badge_tick(kNow, &y0, &y1);
    assert(s.act == Act::none);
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
static size_t different(const Frame &a, const Frame &b) {
    size_t n = 0;
    for (size_t i = 0; i < a.size(); ++i)
        if (a[i] != b[i]) ++n;
    return n;
}
static bool sameBelow220(const Frame &a, const Frame &b) {
    return std::equal(a.begin() + 220 * 240, a.end(), b.begin() + 220 * 240);
}

static void protocol() {
    badge_init(0, 0);
    badge_link(0, 1);
    assert(sendSnapshot(0, kNormalDay, 0, -1) && s.weather == 0);
    assert(sendSnapshot(1, kNormalDay, 0, 0) && s.weather == 0);
    for (int w = 1; w <= 5; ++w) {
        assert(sendSnapshot(2, kNormalDay, 0, w));
        assert(s.weather == w && s.online);
    }
    // An omitted field is clear, even after a previous rainy snapshot.
    assert(sendSnapshot(3, kNormalDay, 0, 4) && s.weather == 4);
    assert(sendSnapshot(4, kNormalDay, 0, -1) && s.weather == 0);
    assert(sendSnapshot(5, kNormalDay, 0, 5));
    const char *bad[] = {
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0;",
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0,6",
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0,-1",
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0,",
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0,;",
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0,0;",
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0,0,0",
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0,0,",
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0,00x",
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0,4294967297",
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0,99999999999",
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0,+1",
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0, 1",
        "S2,1797249600,0,0,0,0,0,0,-1,0,0,-1,0,1 ",
    };
    for (const char *line : bad) {
        assert(!badge_receive(6, line));
        assert(s.weather == 5 && s.online);
    }
    // Going offline clears weather until the next S2 snapshot.
    int y0 = 0, y1 = 0;
    badge_tick(36000, &y0, &y1);
    assert(!s.online && s.weather == 0);
    badge_link(36001, 1);
    assert(sendSnapshot(36002, kNormalDay, 0, -1) && s.weather == 0);
    assert(sendSnapshot(36003, kNormalDay, 0, 3) && s.weather == 3);
}

static void dates() {
    CivilDate d = civilFromDays(0);
    assert(d.year == 1970 && d.month == 1 && d.day == 1);
    d = civilFromDays(19782);
    assert(d.year == 2024 && d.month == 2 && d.day == 29);
    d = civilFromDays(20801);
    assert(d.year == 2026 && d.month == 12 && d.day == 14);
    d = civilFromDays(20808);
    assert(d.year == 2026 && d.month == 12 && d.day == 21);
    d = civilFromDays(20819);
    assert(d.year == 2027 && d.month == 1 && d.day == 1);
    d = civilFromDays(21042);
    assert(d.year == 2027 && d.month == 8 && d.day == 12);
    // 2026-12-30 20:00 UTC is already New Year's Eve in UTC+8, not in UTC.
    connect(1798660800u, 480, 0);
    assert(localCivilDate().month == 12 && localCivilDate().day == 31 && specialDay() == 1);
    connect(1798660800u, 0, 0);
    assert(localCivilDate().month == 12 && localCivilDate().day == 30 && specialDay() == 0);
    badge_init(0, 0);
    assert(specialDay() == 0);
}

static void rendering() {
    scene(kNormalDay, 0, -1);
    Frame base, strips;
    renderFull(base);
    renderStrips(strips);
    assert(base == strips);
    for (int weather = 1; weather <= 5; ++weather) {
        scene(kNormalDay, 0, weather);
        Frame full, strip;
        renderFull(full);
        renderStrips(strip);
        assert(full == strip);
        assert(different(full, base) >= 40);
        assert(sameBelow220(full, base));
    }
    struct Special {
        uint32_t epoch;
        int kind;
    };
    static constexpr Special days[] = {
        {1798718400u, 1}, // Dec 31
        {1798804800u, 1}, // Jan 1
        {1797854400u, 2}, // Dec 21
        {1797940800u, 2}, // Dec 22
        {1818072000u, 3}, // Aug 12
        {1818158400u, 3}, // Aug 13
    };
    for (const Special &day : days) {
        scene(day.epoch, 0, -1);
        assert(specialDay() == day.kind);
        Frame full, strip;
        renderFull(full);
        renderStrips(strip);
        assert(full == strip);
        assert(different(full, base) >= 40);
        assert(sameBelow220(full, base));
    }
    // Weather and special dates combine without leaking below the strip boundary.
    scene(1798718400u, 0, 2);
    Frame combined, combinedStrips;
    renderFull(combined);
    renderStrips(combinedStrips);
    assert(combined == combinedStrips && different(combined, base) >= 40);
    assert(sameBelow220(combined, base));
}

int main() {
    protocol();
    dates();
    rendering();
    std::puts("PASS weather parsing, civil dates, five weather modes, three special dates and 20-row strip parity");
}

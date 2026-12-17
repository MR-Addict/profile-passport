// Like the short film, use the badge renderer and its scenery in one translation unit.
#include "../shared/badge.cpp"

namespace {
constexpr int width = 240, height = 320, coastHeight = 220;
uint16_t scratch[width * coastHeight];
uint8_t frame[width * height * 4], backdrop[width * coastHeight * 4];

void unpack(uint8_t *dst, int rows) {
    for (int i = 0; i < width * rows; ++i) {
        unsigned v = scratch[i];
        unsigned r = v >> 11, g = (v >> 5) & 63, b = v & 31;
        *dst++ = (r << 3) | (r >> 2);
        *dst++ = (g << 2) | (g >> 4);
        *dst++ = (b << 3) | (b >> 2);
        *dst++ = 255;
    }
}
} // namespace

extern "C" {
void studio_init() {
    badge_init(0, 0);
    badge_sensors(81, 0, 0, 0);
    badge_link(0, 1);
}

void studio_sync(uint32_t nowMs, uint32_t epochSeconds, int offsetMinutes) {
    // The local clock is the only variable input. No work, account or quota data.
    char snapshot[96];
    snprintf(snapshot, sizeof snapshot, "S2,%u,%d,0,0,0,0,0,-1,0,0,-1,0,0", epochSeconds, offsetMinutes);
    badge_receive(nowMs, snapshot);
}

void studio_action(uint32_t nowMs, int action) {
    if (action == 3) {
        // A greeting uses the same animation as a manual delivery on the badge.
        badge_receive(nowMs, "E2,3");
    } else if (action >= 0 && action <= 2) {
        // Clicks are short presses. Let the badge own flips, tap timing and secrets.
        badge_key(nowMs, action, 1);
        badge_key(nowMs, action, 0);
    }
}

int studio_card() {
    return s.card;
}
int studio_mood() {
    return s.mood;
}
int studio_completed() {
    return s.count;
}
int studio_throw_age() {
    if (s.act != Act::letter || s.now - s.start < kThrowMs) return -1;
    return int(s.now - s.start - kThrowMs);
}

int studio_portal_stage() {
    return s.act == Act::portal ? portalStage(s.now - s.start) : -1;
}

int studio_active() {
    if (s.flipping) return 1;
    switch (s.act) {
    case Act::wave:
        return 2;
    case Act::letter:
        return 3;
    case Act::portal:
        return 4;
    case Act::open:
        return 5;
    default:
        return s.switching ? 0 : -1;
    }
}

int studio_tick(uint32_t nowMs) {
    int y, end;
    if (!badge_tick(nowMs, &y, &end)) return 0;
    // Two unsigned 16-bit bounds, [first row, end), or zero for no change.
    const int dirty = (y << 16) | end;
    while (y < end) {
        int rows = std::min(20, end - y);
        badge_render(scratch, y, rows);
        unpack(frame + y * width * 4, rows);
        y += rows;
    }
    return dirty;
}

uint8_t *studio_frame() {
    return frame;
}

uint8_t *studio_coast(uint32_t nowMs) {
    top = 0;
    bottom = coastHeight;
    pixels = scratch;
    sea(season(), nowMs % 86400000, 0);
    unpack(backdrop, coastHeight);
    return backdrop;
}
}

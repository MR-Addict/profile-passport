// Like the short film, use the badge renderer and its scenery in one translation unit.
#include "../shared/badge.cpp"

namespace {
constexpr int width = 240, height = 320, coastHeight = 220;
uint16_t scratch[width * coastHeight];
uint8_t frame[width * height * 4], backdrop[width * coastHeight * 4];

// Commit a visitor's simulated boat only once it reaches the water. Check
// before input as well as rendering (the browser may skip the landing frame).
void land(uint32_t nowMs) {
    if (s.act == Act::letter && s.destination > s.count && nowMs - s.start >= kSplashMs) {
        s.count = s.destination;
        s.redraw = true;
    }
}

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
    s.count = 5;
}

void studio_sync(uint32_t nowMs, uint32_t epochSeconds, int offsetMinutes) {
    // Synthetic work and quota data. Only the clock comes from the browser.
    char snapshot[128];
    snprintf(snapshot, sizeof snapshot, "S2,%u,%d,0,1,%d,%u,10080,73,0,0,-1,0", epochSeconds,
             offsetMinutes, s.count, epochSeconds);
    badge_receive(nowMs, snapshot);
}

void studio_action(uint32_t nowMs, int action) {
    // The web controls can interrupt the portal, including with a new letter.
    land(nowMs);
    s.now = nowMs;
    switch (action) {
    case 0:
        perform(Act::wave);
        break;
    case 1:
        if (s.act == Act::letter && nowMs - s.start < uint32_t(dur(Act::letter))) return;
        perform(Act::letter);
        s.destination = std::min(s.count + 1, 99999);
        break;
    case 2:
        perform(s.act == Act::portal ? Act::none : Act::portal);
        break;
    }
}

int studio_boats() {
    return s.count;
}

int studio_ejection() {
    if (s.act != Act::letter || s.now - s.start < kLaunchMs) return -1;
    return int(s.now - s.start - kLaunchMs);
}

int studio_portal_stage() {
    return s.act == Act::portal ? portalStage(s.now - s.start) : -1;
}

int studio_active() {
    switch (s.act) {
    case Act::wave:
        return 0;
    case Act::letter:
        return 1;
    case Act::portal:
        return 2;
    case Act::open:
        return 3;
    default:
        return -1;
    }
}

int studio_tick(uint32_t nowMs) {
    int y, end;
    land(nowMs);
    // Keep boats for the page session even if the visitor crosses midnight.
    int boats = s.count;
    int changed = badge_tick(nowMs, &y, &end);
    s.count = s.fleet = boats;
    if (!changed) return 0;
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

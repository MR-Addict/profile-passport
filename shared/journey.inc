// Infinite passport. The shot in Cael's hand and the next full-size room
// share the same camera and palette. Only the compiled plates live in flash.
#include "skyport.inc"

#ifdef CAEL_BAKE
// The planet's curved bands and ring shadows are evaluated only on the host.
static void planet() {
    for (int y = 0; y < 220; ++y)
        box(0, y, 240, 1, mix(0x080f22, 0x29345c, 220 - mag(110 - y) * 2));
    for (int i = 0; i < 136; ++i)
        sparkle(hash32(i + 142) % 240, hash32(i + 821) % 195, i % 15 == 0, 0x839bc2);
    constexpr Color bands[] = {0x46adb2, 0x56b7bd, 0x6fd3c6, 0xffd594, 0xde8467, 0x995573,
                               0x5b698f, 0x396a89, 0x368ba0, 0x317896, 0x32537b, 0x26345b};
    for (int pass : {0, 1}) {
        // The far semicircle passes behind the planet.
        for (int x = -105; x <= 105; ++x) {
            for (int y = 0; y <= 27; ++y) {
                int d = x * x + y * y * 15;
                if (d < 7700 || d > 11025 || (d > 9000 && d < 9650)) continue;
                px(133 + x, 85 - x / 3 + (pass ? y : -y),
                   d > 10300  ? 0xffdd91
                   : d > 9600 ? 0xd58269
                   : d > 8700 ? 0xffb35e
                              : 0xb95b69);
            }
        }
        if (pass) break;
        for (int v = -66; v <= 66; ++v) {
            for (int u = -66; u <= 66; ++u) {
                int d = u * u + v * v;
                if (d > 4356) continue;
                int j = v + u / 3 + (4356 - d) / 358 + wave(u + 65, 46, 2);
                Color c = bands[cap((j + 60) / 11, 0, 11)];
                if (j > -8 && j < -3) c = cream;
                if (j >= 11 && j < 18) c = mix(c, ink, 95);
                int shade = cap((u + v + 15) * 3, 0, 223);
                c = mix(c, 0x101730, shade);
                if (d > 4100) c = mix(0xbeffea, 0x3c6093, shade);
                px(133 + u, 85 + v, c);
            }
        }
    }
}
#else
#include "portal.inc"
static void planet() {
    for (int y = top; y < std::min(bottom, 220); ++y) {
        int r = 7 * 320 + y;
        uint16_t *row = pixels + (y - top) * 240;
        for (auto j = portIndex[r]; j < portIndex[r + 1]; ++j) {
            unsigned run = portRuns[j];
            fillCoast(row, run >> 16, renderOrder(uint16_t(run)));
            row += run >> 16;
        }
    }
}
#endif

static void orbit(int ms) {
    planet();
    if (top < 94 && !rig::economy()) {
        for (int i = 0; i < 12; ++i) {
            int x = 10 + hash32(i + 278) % 220, y = 5 + hash32(i + 729) % 80;
            if (x < 72 || y < 17 || x > 195) sparkle(x, y, cap(wave(i * 277 + ms, 1060, 2), 0, 2), cream);
        }
        for (int i = 0; i < 3; i++) {
            int t = ms - i * 400, x = 247 - t / 4, y = i * 12 + t / 9;
            if (t >= 0 && t < 600) {
                line(x, y, x + 17, y - 8, 0x6ebdce);
                line(x, y, x + 6, y - 3, cream);
                sparkle(x, y, 2, cream);
            }
        }
    }
    // Relay satellite on the near arc and a pair of tracking antennas.
    int x = 45 + ms / 12, y = 35 + wave(ms, 1900, 6);
    cut(x - 5, y - 6, 11, 13, 2, ink);
    box(x - 4, y - 5, 9, 11, cream);
    box(x - 3, y + 2, 7, 3, rig::amber);
    for (int d : {-1, 1}) {
        line(x + d * 4, y, x + d * 21, y, rig::alloy);
        for (int i = 0; i < 3; ++i) {
            int a = x + d * (10 + i * 5);
            box(a - 2, y - 4, 5, 10, 0x7ea1cc);
            box(a - 2, y - 3, 4, 8, 0x254779);
            box(a - 2, y, 4, 1, 0x5b8ea9);
        }
    }
    line(x, y - 5, x, y - 10, cream);
    sparkle(x, y - 10, 2, ms / 160 % 2 ? coral : cream);
    box(0, 156, 240, 64, 0x18213a);
    for (int i = 0; i < 3; ++i) {
        int height = 151 + 12 * i;
        line(0, height, 239, height, 0x4c5c78);
        for (int j = 0; j < 22; ++j)
            box(j * 11, height + 2, 7, 2, (j + ms / 80) % 11 ? 0x295979 : mint);
    }
    for (int a : {21, 215}) {
        line(a, 153, a, 112, rig::alloy);
        for (int j = -13; j <= 13; ++j) {
            int h = 128 - j * j / 19 - j / 2;
            box(a + j, h, 1, 3, cream);
            px(a + j, h + 3, 0xc97657);
        }
        line(a, 128, a - 8, 111, rig::alloy);
        sparkle(a - 8, 111, 2, rig::amber);
    }
    for (int j = 0; j < 39; ++j) {
        int bar = 2 + (wave(ms + 75 * j, 410 + j % 5 * 50, 6) + 6) * (18 - mag(19 - j) / 2) / 12;
        box(24 + 5 * j, 205 - bar, 3, bar, j % 5 ? 0x327290 : 0x6786a2);
        box(24 + 5 * j, 205 - bar, 3, 2, j % 5 ? mint : rig::amber);
    }
}

static void postcard(int id, int ms) {
    if (top < 220) {
        if (id == 1) {
            for (int i = top; i < std::min(bottom, 220); i++)
                box(0, i, 240, 1,
                    i < 160 ? mix(0x249b9f, 0x124258, i * 256 / 160)
                            : mix(0x886644, ink, (i - 160) * 256 / 62));
            for (int i = 0; i < 11; i++) {
                int x = i * 31 - 52;
                for (int j = top; j < std::min(bottom, 90); j++)
                    if (i % 3 == 1) box(x - j / 2, j, 12 + j / 9, 1, mix(0x47c3bc, 0x1a707e, j * 2));
            }
            for (int i = 0; i < (rig::economy() ? 13 : 32); i++) {
                int x = hash32(412 + i) % 237, y = (hash32(731 + i) % 192 + 191 - ms / 75 % 191) % 192;
                if (y + 3 < top || y - 3 >= bottom) continue;
                int r = 1 + i % 3;
                oval(x, y, r, r, 0x84e9df);
                oval(x, y, r - 1, r - 1, 0x347785);
                px(x, y - r, cream);
            }
            for (int i = 0; i < 27; i++) {
                int x = i % 2 ? i * 2 : 240 - i * 2, h = 32 + hash32(i) % 93;
                Color c = i % 3 == 0 ? 0x327773 : i % 3 == 1 ? 0xea6d50 : 0xffc372;
                for (int j = std::max(0, 162 - bottom); j < std::min(h, 172 - top); j++) {
                    int a = x + wave(j + ms / 210, 66, 7);
                    box(a, 166 - j, 3, 1, c);
                    if (j % 13 == 0) oval(a + (j % 2 ? 4 : -4), 165 - j, 4, 2, c);
                }
            }
            // A shell-house with a circular brass hatch.
            oval(166, 114, 45, 42, 0x723644);
            oval(166, 111, 43, 41, 0xd87651);
            for (int j = 0; j < 7; j++)
                oval(134 + j * 10, 93 + mag(3 - j) * 4, 9, 19, j % 2 ? 0xff9760 : 0xffb877);
            oval(162, 130, 22, 26, 0x6d313a);
            oval(162, 129, 18, 22, 0xffdb8d);
            oval(162, 129, 15, 19, 0x245265);
            box(173, 113, 3, 21, 0xff9260);
            for (int j = 0; j < 4; j++)
                box(130 - j * 3, 151 + j * 4, 66 + j * 6, 4, j % 2 ? 0xe5a45a : 0xaa6446);
            mechanic(1450);
            // A school scatters when the porthole powers up.
            for (int i = 0; i < (rig::economy() ? 2 : 5); ++i) {
                int x = 220 - ms / 13 + (i % 3) * 18 + (i / 3) * 12;
                int y = 23 + i * 8 + wave(ms + i * 68, 870, 3);
                Color c = i % 3 == 0 ? 0xff9464 : 0xffd579;
                oval(x, y, 6, 3, 0x226075);
                oval(x, y - 1, 5, 2, c);
                line(x - 2, y - 3, x + 2, y - 3, cream);
                box(x - 3, y - 1, 2, 2, ink);
                for (int j = 0; j < 4; ++j)
                    box(x + 5 + j, y - j + wave(ms, 260, 1), 1, j * 2 + 1, c);
            }
        } else if (id == 2)
            skyport(ms);
        else
            orbit(ms);
        yaya(183, id == 1 ? 168 : id == 2 ? 173 : 164, ms, id == 2 ? 7 : 5, ms, id == 2 ? 36 : 0);
        cael(94, 159, ms, 5, 1300, id == 1 ? 1 : id == 2 ? 2 : 3);
    }
    if (bottom <= 220) return;
    constexpr Color lights[] = {mint, 0xffae65, 0x8cc9ff};
    const Color accent = lights[id - 1];
    const char *titles[] = {"珊瑚浅湾", "云顶空港", "星环电台"};
    const char *signs[] = {"REEF", "SKYPORT", "ORBIT"};
    box(0, 220, 240, 100, ink);
    box(22, 226, 196, 1, 0x354757);
    for (int i = 1; i <= 3; ++i) {
        box(90 + i * 14, 225, 9, 3, i <= id ? accent : 0x374960);
        if (i == id) box(90 + i * 14, 224, 9, 1, cream);
    }
    center(239, signs[id - 1], 0x9d422f, 4);
    center(236, signs[id - 1], cream, 4);
    han(79, 278, titles[id - 1], accent, 22);
    for (int d : {-1, 1}) {
        int a = d < 0 ? 37 : 170;
        for (int j = 0; j < 3; ++j)
            box(a + (d < 0 ? 5 * j : 0), 281 + 4 * j, 32 - 5 * j, 1, 0x385362);
    }
}

// Two opposing lobes with a narrow waist. This is also the return seal.
static void infinityMark(int cx, int cy, Color c) {
    for (int d : {-1, 1}) {
        for (int i = 0; i < 2; ++i) {
            line(cx, cy + i, cx + d * 6, cy - 5 + i, c);
            line(cx + d * 6, cy - 5 + i, cx + d * 10, cy - 5 + i, c);
            line(cx + d * 10, cy - 5 + i, cx + d * 13, cy - 2 + i, c);
            line(cx + d * 13, cy - 2 + i, cx + d * 13, cy + 2 + i, c);
            line(cx + d * 13, cy + 2 + i, cx + d * 10, cy + 5 + i, c);
            line(cx + d * 10, cy + 5 + i, cx + d * 6, cy + 5 + i, c);
            line(cx + d * 6, cy + 5 + i, cx, cy + i, c);
        }
    }
}

#ifndef CAEL_BAKE
static void throughBadge(int stage, int phase, int cx, int cy, int until, int age) {
    // The first part of a stop is a live scene. Pull the actual 18x24 LCD
    // out of its frame, decelerating into the exact next scene at full scale.
    int z = actor::tween(1000, 0, until, 0, 1000);
    int w = 18 + (222 * z + 500) / 1000, h = (w * 4 + 1) / 3;
    cx += (120 - cx) * z / 1000;
    cy += (160 - cy) * z / 1000;
    int left = cap(cx - w / 2, 0, 240 - w), up = cap(cy - h / 2, 0, 320 - h);
    if (top >= up + h + 13 || bottom <= up - 13) return;
    constexpr Color lights[] = {mint, 0xffac63, 0x8ad8ff, 0xffe195};
    Color accent = lights[stage];
    if (z > 0 && w < 240) {
        // Casing, mirrored rail clips and travelling pin lights.
        int b = 2 + z / 130;
        cut(left - b - 2, up - b - 2, w + 2 * b + 4, h + 2 * b + 4, b + 1, ink);
        cut(left - b, up - b, w + 2 * b, h + 2 * b, b, rig::alloy);
        cut(left - b + 1, up - b + 1, w + 2 * b - 2, h + 2 * b - 2, b - 1, rig::gun);
        for (int d : {-1, 1}) {
            int edge = d < 0 ? left - 2 : left + w;
            box(edge, up, 2, h, accent);
            int y = up + (d < 0 ? z : 1000 - z) * (h - 9) / 1000;
            box(edge, y, 2, 9, cream);
            if (b >= 4) {
                int x = edge + d * (b - 2) / 2;
                for (int v : {up + 10, up + h - 11}) {
                    box(x - 1, v - 4, 3, 9, ink);
                    box(x, v - 2, 1, 5, rig::amber);
                }
            }
        }
        box(left, up - 1, w, 1, cream);
        box(left, up + h, w, 1, accent);
    } else if (w == 18 && age > 350 && !rig::economy()) {
        int radius = 1 + cap(wave(age, 550, 2), 0, 2);
        sparkle(left - 2, up - 2, radius, cream);
        sparkle(left + w + 2, up + h + 2, radius, accent);
    }
    int frame = stage == 3 ? 3 + phase : stage;
    for (int y = std::max(top, up); y < std::min(bottom, up + h); ++y) {
        int r = frame * 320 + (y - up) * 320 / h;
        uint16_t *dst = pixels + (y - top) * 240 + left;
        int acc = 0, x = 0;
        for (auto j = portIndex[r]; j < portIndex[r + 1]; ++j) {
            unsigned run = portRuns[j];
            acc += (run >> 16) * w;
            int end = (acc + 239) / 240;
            if (end > x) {
                fillCoast(dst + x, end - x, renderOrder(uint16_t(run)));
                x = end;
            }
        }
    }
}
#endif

static void latch(int t) {
    // Close on the last frame of the return plate, then open onto live data.
    int w = actor::tween(0, 120, t, -300, -55) - actor::tween(0, 120, t, 60, 340);
    if (!w) return;
    for (int d : {-1, 1}) {
        int x = d < 0 ? w : 240 - w;
        int start = d < 0 ? 0 : x;
        box(start, 0, w, 320, rig::gun);
        for (int y = 0; y < 320; y += 40) {
            box(start, y, w, 2, ink);
            box(start, y + 2, w, 1, rig::alloy);
            box(x + d * 7, y + 4, 2, 32, ink);
            rig::hinge(x + d * 19, y + 21, y % 80 ? rig::amber : mint);
            if (w > 42) {
                for (int j = 0; j < 4; j++)
                    line(x + d * (32 + 8 * j), y + 24, x + d * (37 + 8 * j), y + 16, 0x527085);
            }
        }
        box(x - 1, 0, 2, 320, mint);
        cut(x + (d < 0 ? -25 : 0), 143, 25, 35, 4, ink);
        cut(x + (d < 0 ? -23 : 0), 145, 23, 31, 3, rig::alloy);
        cut(x + (d < 0 ? -21 : 0), 147, 21, 27, 2, rig::edge);
    }
    if (w == 120) infinityMark(120, 159, t < 0 ? rig::amber : mint);
}

// A contact lights the bezel. Only a sustained press gets a destination
// symbol. No text banner crosses the actor, the sky or a nested screen.
static void keyLight() {
    int y = 86 + 42 * s.key;
    if (top > y + 14 || bottom <= y - 14) return;
    int t = int(s.now - s.held);
    int filled = cap(t * 24 / int(kHoldMs), 1, 24);
    box(236, y - 13, 4, 26, ink);
    box(237, y - 12, 3, 24, rig::gun);
    box(237, y + 12 - filled, 3, filled, mint);
    box(237, y + 11 - filled, 3, 1, cream);
    if (t < 240) return;
    int x = 224;
    cut(x - 10, y - 10, 21, 21, 5, ink);
    if (s.key == 1) {
        // Gear for Settings. A short tap does not preview the portal.
        for (int d : {-1, 1}) {
            box(x - 1, y + d * 6 - 1, 3, 3, rig::amber);
            box(x + d * 6 - 1, y - 1, 3, 3, rig::amber);
            for (int e : {-1, 1})
                box(x + d * 4 - 1, y + e * 4 - 1, 3, 3, rig::amber);
        }
        oval(x, y, 5, 5, rig::amber);
        oval(x, y, 2, 2, ink);
    } else if (s.key == 0) {
        for (int j = 0; j < 12; ++j)
            box(x - 5 + j, y - 3 + j / 4, 1, 1 + (11 - j) * 2 / 3, cream);
        line(x - 5, y + 1, x + 5, y, mint);
    } else {
        cut(x - 7, y - 4, 15, 10, 2, rig::alloy);
        box(x - 6, y - 3, 13, 8, ink);
        for (int j = 0; j < 3; j++)
            box(x - 4 + 3 * j, y + 1 - j, 2, 2 + j, mint);
    }
}

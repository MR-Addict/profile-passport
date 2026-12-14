#include "coast.inc"
// Glass lanterns made of little paper boats. The light is caught again below the hull.
static void boat(int x, int y, int scale, bool dark) {
    if (bottom <= y - 11 || top > y + 4) return;
    for (int r = 0; r < 5; r++) {
        int w = scale - r * scale / 10;
        box(x - w, y - 4 + r, 2 * w + 1, 1, r < 1 ? cream : r == 4 ? 0x403046 : 0x8db4c8);
        line(x - w, y - 4 + r, x - w + r * 2, y - 4 + r, r == 4 ? 0x543040 : 0xffe2a4);
    }
    for (int j = 0; j < scale * 3 / 5; j++) {
        box(x - 1 - j, y - 4 - j, 1 + j, 1, 0xffe3a4);
        box(x, y - 4 - j, scale * 3 / 5 - j, 1, 0xf1a167);
    }
    if (dark) {
        sparkle(x, y - 6, 2, 0xffef9f);
        box(x - 3, y + 2, 7, 1, 0xffaa55);
        box(x - 2, y + 4, 3, 1, 0xdd6248);
    } else
        box(x - 4, y + 2, 9, 1, pale);
}
struct Berth { int x, y; };
static Berth berth(int index, int ms) {
    static constexpr int pos[] = {113, 42, 191, 77, 160, 19, 219, 135, 56, 97, 176, 12};
    int i = cap(index, 0, 11);
    return {pos[i] + wave(ms + 300 * i, 6800 + i * 200, 5),
            (i % 2 ? 197 : 209) + wave(ms + 1141 * i, 1900 + i * 37, 2)};
}
// Runs start on arbitrary halfword boundaries. Pair stores only after the
// first aligned address, without uint16_t/uint32_t aliasing.
static inline void fillCoast(uint16_t *row, unsigned size, uint16_t value) {
    if (size >= 8) {
        if (reinterpret_cast<uintptr_t>(row) & 2u) {
            *row++ = value;
            --size;
        }
        uint32_t pair = value | (uint32_t(value) << 16);
        auto dst = static_cast<uint16_t *>(__builtin_assume_aligned(row, 4));
        while (size >= 8) {
            for (int i = 0; i < 8; i += 2)
                std::memcpy(dst + i, &pair, sizeof(pair));
            dst += 8;
            size -= 8;
        }
        row = dst;
    }
    std::fill_n(row, size, value);
}
static void sea(int phase, int ms, int n) {
    box(0, 220, 240, 100, ink);
    for (int y = top; y < bottom && y < 220; y++) {
        int i = phase * 220 + y;
        uint16_t *row = pixels + (y - top) * 240;
        for (auto j = rowsAt[i]; j < rowsAt[i + 1]; j++) {
            unsigned r = coast[j];
            fillCoast(row, r >> 16, renderOrder(uint16_t(r)));
            row += r >> 16;
        }
    }
    if (top < 92) {
        // Floating contrails and two white gulls.
        Color c = phase == 3 ? 0x6c9bb5 : phase == 2 ? 0xffb071 : cream;
        for (int i = 0; i < 7; i++) {
            int x = (i * 53 + ms / (132 + i * 13)) % 290 - 34;
            int y = 37 + (i * 371) % 48;
            box(x, y, 14 + i, 1, c);
            box(x + 8, y - 1, 4 + i, 1, c);
        }
        for (int i = 0; i < 3; i++) {
            int x = 102 + wave(ms + i * 1500, 22000, 38) + i * 15,
                y = 41 + i * 5 + wave(ms + i * 2900, 10100, 4);
            int wing = wave(ms + i * 120, 840, 2);
            line(x - 4, y - 1 - wing, x, y + 1, cream);
            line(x, y + 1, x + 4, y - 1 - wing, cream);
        }
        if (ms % 3200 < 1200) sparkle(211, 57, 1 + wave(ms, 1200, 2) + 2, cream);
        if (phase == 3)
            for (int i = 0; i < 8; i++)
                sparkle((23 + i * 91) % 228, 8 + (i * 313) % 53, 1 + wave(i * 741 + ms, 2720, 1), 0xffecb3);
    }
    if (bottom > 89 && top < 220) {
        for (int i = 0; i < (rig::economy() ? 32 : 85); i++) {
            unsigned a = hash32(i + 195);
            int x = (a % 240 + ms / 350) % 240, y = 96 + (a >> 8) % 112;
            if (y < top || y >= bottom) continue;
            int st = 1 + wave(ms + int(a % 3000), 2300, 3);
            if (st > 0)
                box(x, y, st * 2, 1, (a & 4) ? 0x819eac : (phase == 3 || phase == 2) ? 0xfcab6a : 0xabded3);
        }
        if (top <= 215 && bottom > 183)
            for (int i = 0; i < std::min(n, 12); i++) {
                auto at = berth(i, ms);
                boat(at.x, at.y, i % 2 ? 7 : 9, phase >= 2);
            }
        for (int i = 12; i < std::min(n, 62); i++)
            px((i * 61) % 240, 89 + i % 8, 0xffcf77);
    }
}
static void airplane(int x, int y, int dir) {
    for (int k = 0; k <= 24; k++) {
        int xx = x + (k - 12) * dir, h = (24 - k) * 7 / 24;
        box(xx, y - h, 1, h, 0xfff5d9);
        box(xx, y, 1, h + 1, 0x82b4c3);
        px(xx, y, 0xf9ae64);
        if (k > 4 && k < 12) box(xx, y + 1, 1, 10 - k / 2, 0xffdb9c);
    }
    for (int i = 0; i < 4; i++)
        box(x - dir * (16 + i * 6) - 2, y + i, 4 - i / 2, 1, 0xfff5d9);
}
static void flight(int t, int ms, int phase) {
    using actor::tween;
    if (t < 900) {
        int blend = std::min(900 - t, 200);
        int x = 254 - t * 131 / 900 + wave(t, 860, 12) * blend / 200,
            y = 12 + t * 113 / 900 + wave(t + 110, 540, 15) * blend / 200;
        if (!rig::economy()) {
            for (int i = 0; i < 6; ++i) {
                int a = x + 9 + 9 * i, b = y - i * 5;
                line(a, b, a + 8 - i, b - 4, i < 2 ? 0xffb444 : coral);
                px(a + 4, b + 3, cream);
            }
        }
        airplane(x, y, -1);
    } else if (t >= int(kLaunchMs)) {
        int slot = s.destination ? s.destination : s.count;
        const bool pass = s.demo || slot > 12 || slot <= 0;
        Berth at = pass ? Berth{195, 201} : berth(slot - 1, ms);
        int q = t - int(kLaunchMs);
        if (t < int(kSplashMs)) {
            // Quadratic arc, with exactly the same end point as the anchored boat.
            int x = 129 + (at.x - 129) * q / 600 + q * (600 - q) / 4200;
            int y = 153 + (at.y - 153) * q / 600 - q * (600 - q) / (4200 - 12 * s.energy);
            boat(x, y, tween(10, slot % 2 ? 9 : 7, q, 360, 600), phase >= 2);
        } else {
            int u = t - int(kSplashMs);
            if (pass) boat(at.x + u / 5, at.y - u / 90, 8, phase >= 2);
            for (int k = 0; k < 2; ++k) {
                int r = 3 + u / 10 - k * 8;
                if (r <= 0) continue;
                Color c = mix(cream, 0x365469, u * 4 / 5);
                for (int d : {-1, 1}) {
                    line(at.x + d * r, at.y, at.x + d * (r - 4), at.y + 2, c);
                    line(at.x + d * (r - 4), at.y + 2, at.x + d * r / 3, at.y + 3 + k * 2, c);
                    box(at.x + d * r / 2, at.y - 4 - u * (300 - u) / 2200, 2, 2, cream);
                }
            }
            sparkle(211, 57, 1 + (300 - u) / 40, 0xffec97);
        }
    }
}
static void mechanic(int t) {
    if (top >= 228 || bottom < 152) return;
    int h = cap(std::min(t, 3000 - t) / 13, 0, 28), x = 46, y = 218 - h;
    for (int sign : {-1, 1}) {
        line(x + 5 * sign, y, x + 12 * sign, y - 5, coral);
        oval(x + 12 * sign, y - 6, 4, 4, 0xe04336);
        box(x + 12 * sign - 1, y - 11, 2, 5, ink);
        for (int j = 0; j < 3; j++)
            line(x + 4 * sign, y - 1 + j * 2, x + 11 * sign, y + 4 + j * 2, coral);
    }
    oval(x, y, 8, 6, 0xfc7747);
    for (int j : {-4, 4}) {
        oval(x + j, y - 5, 2, 3, cream);
        px(x + j + 1, y - 6, ink);
    }
    line(x + 11, y - 6, x + 17, y - 18, cream);
    sparkle(x + 17, y - 18, 1 + t / 180 % 3, 0xffe679);
    if (t > 1000) sparkle(64, 175, 1 + (t % 800) / 200, 0xffeb83);
}

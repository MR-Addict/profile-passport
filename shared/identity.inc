// Digital Self. Keep the foreground at an integer scale so that Cael's eye,
// hair and jacket pixels line up on a 240px panel, in Station and in WASM.
namespace identity {
using actor::tween;
constexpr int originX = 8, originY = 11;
constexpr Color skyBlue = moodInk[2], honey = moodInk[3];

static void heart(int x, int y, int scale) {
    static constexpr int rows[] = {0x36, 0x7f, 0x7f, 0x3e, 0x1c, 8};
    for (int j = 0; j < 6; ++j)
        for (int i = 0; i < 7; ++i)
            if (rows[j] & (1 << i))
                box(x + (i - 3) * scale, y + (j - 3) * scale, scale, scale,
                    j == 1 && i == 1 ? cream
                    : j < 3          ? 0xff7359
                                     : 0xe74440);
}
static void tick(int x, int y, int scale, Color color) {
    for (int i = 0; i < 8; ++i)
        box(x + (i - 4) * scale, y + (i < 3 ? i : 6 - i) * scale, scale + 1, scale + 1, color);
}
static void bubble(int x, int y, bool love) {
    for (int i : {0, 3}) {
        Color c = i ? cream : ink;
        cut(x - 22 + i, y - 15 + i, 45 - 2 * i, 31 - 2 * i, 6 - i, c);
        for (int j = 0; j < 6; ++j)
            box(x - 11 + i, y + 14 + j - i, 9 - j, 1, c);
    }
    if (love)
        heart(x - 1, y + 1, 3);
    else
        label(x - 11, y - 7, "HI", ink, 2);
}
static void away(int ms, int phase) {
    // A folded jacket over the empty seat, with the visitor's tiny host
    // waiting beside the headphones.
    cut(16, 99, 95, 118, 15, ink);
    cut(19, 102, 89, 109, 13, 0x48516c);
    cut(25, 106, 77, 98, 9, 0x273249);
    for (int j = 0; j < 4; ++j) {
        box(35, 132 + j * 16, 56, 2, 0x3d4866);
        box(36, 134 + j * 16, 56, 2, ink);
    }
    cut(11, 170, 22, 47, 5, ink);
    cut(15, 172, 14, 10, 3, 0x635568);
    cut(13, 99, 54, 20, 5, 0x662637);
    cut(16, 99, 48, 17, 4, coral);
    cut(14, 103, 29, 61, 4, 0xbc4036);
    box(16, 104, 8, 49, 0xff7841);
    box(26, 109, 3, 50, 0xfa9766);
    actor::patch.put(22, 123, phase);
    actor::lapel(35, 148, false);
    cut(88, 85, 127, 83, 6, ink);
    cut(91, 88, 121, 74, 4, 0x4b667e);
    cut(94, 91, 115, 68, 3, 0x103047);
    box(145, 168, 12, 30, ink);
    box(147, 168, 6, 29, rig::alloy);
    cut(119, 193, 67, 9, 3, ink);
    for (int j = 0; j < 3; ++j) {
        int k = (ms / 320) % 4;
        cut(112 + 16 * j, 120 - (k == j ? 4 : 0), 8, 8, 2, k == j ? cream : skyBlue);
    }
    actor::headband(173, 99, 0);
    actor::liftedCup.put(173, 99, phase);
    yaya(80 + wave(ms, 4100, 4), 202, ms, 0, 0, 0);
    sparkle(117, 154, 2 + actor::wave(ms, 1600, 2), cream);
}
static void portrait(int ms, int phase, int pose, int t, int lift, int rest) {
    // Re-use ten half-resolution scanlines. No per-frame allocation and
    // no assumption that a caller supplies an even number of panel rows.
    static uint16_t scratch[240 * 10];
    auto *out = pixels;
    const int first = top, last = bottom;
    pixels = scratch;
    for (int row = first; row < last;) {
        top = row / 2;
        bottom = std::min((last + 1) / 2, top + 10);
        for (int i = 0; i < bottom - top; ++i)
            std::fill_n(scratch + 240 * i, 120, uint16_t(0));
        if (rest > 26)
            actor::restCael(originX, originY, ms, pose, phase, rest, screen.phase == Rising);
        else
            actor::drawCael(originX, originY + lift, ms, pose, t, phase, true);
        for (; row < std::min(last, 2 * bottom); ++row) {
            const auto *src = scratch + (row / 2 - top) * 240;
            auto *dst = out + (row - first) * 240;
            for (int i = 0; i < 120; ++i)
                if (src[i]) dst[2 * i] = dst[2 * i + 1] = src[i];
        }
    }
    pixels = out;
    top = first;
    bottom = last;
}
static void keyboard(int ms) {
    cut(71, 195, 125, 20, 4, ink);
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 12; ++i) {
            int x = 76 + 10 * i, y = 199 + j * 7;
            bool active = (ms / 120 + 5 * j) % 12 == i;
            box(x, y, 8, 5, active ? coral : 0x567188);
            box(x, y, 8, 3, active ? honey : 0xd8e2ea);
        }
}
static void sprout(int ms, int mood, int t, int pose) {
    int y = 204;
    if (pose == actor::toss) {
        pose = 4;
        t -= 1030;
    } else if (pose == actor::pin) {
        pose = 4;
        t -= 950;
    } else if (pose == actor::listen)
        pose = 0;
    else if (pose == 6) {
        pose = 9;
        t = 650;
        for (int j = 0; j < 2; ++j) {
            int u = (ms + j * 850) % 1700;
            label(192 + u / 110, 146 - u / 60, "Z", u > 1200 ? pale : cream, u < 500 ? 1 : 2);
        }
    } else if (pose == 1 || pose == 8)
        y += 8;
    if (s.act == Act::breeze) pose = 7;
    yaya(209, y, ms, pose, t, s.wind);
    if (mood == 0 && pose == 0 && ms % 5200 < 1540) {
        int up = actor::wave(ms % 5200, 385, 6);
        oval(224, 186 - up, 5, 4, ink);
        oval(224, 186 - up, 4, 3, cream);
        sparkle(231, 173 - up, 2, honey);
    }
    if (pose == 1 || pose == 8) {
        // Peeking over the edge of the keyboard.
        cut(185, 201, 51, 13, 3, ink);
        for (int i = 0; i < 6; ++i)
            box(190 + i * 7, 205, 5, 4, (ms / 180) % 6 == i ? honey : rig::gun);
    }
}
static void social(int t, int ms) {
    int x, y;
    if (t < int(kThrowMs)) {
        auto gesture = actor::direct(ms, actor::toss, t);
        x = (originX + gesture.rightX + 5) * 2;
        y = (originY + gesture.rightY - 4) * 2 + tween(36, 0, t, 0, 430) - tween(0, 32, t, 970, kThrowMs);
    } else if (t < 1500) {
        int q = t - int(kThrowMs);
        x = 204 + q / 4;
        y = 88 - q * (280 + s.energy) / 1800;
    } else if (t < 2230) {
        int q = t - 1500;
        x = -20 + q * 220 / 730;
        y = 32 + q * q / 5400 - s.energy * q * (730 - q) / 900000;
    } else {
        if (t < 3060) bubble(201, 119 + wave(ms, 680, 2), true);
        for (int i = 0; i < (rig::economy() ? 3 : 7); ++i) {
            int q = t - 2230 - i * 46;
            if (q >= 0 && q < 460)
                sparkle(201 + ((i & 1) ? 1 : -1) * (19 + q / 20), 132 - q / 12 - i * 5, 3 - q / 160,
                        i % 3 ? cream : honey);
        }
        return;
    }
    if (t < 1500) {
        // A broad folded wing above the throwing hand, then a small glider
        // crossing the bay. Its orange fold remains visible against clouds.
        for (int i = 0; i < 44; ++i) {
            int h = (44 - i) * 12 / 44;
            int u = x - 22 + i, v = y - i / 5;
            box(u, v - h - 2, 1, h * 2 + 5, ink);
            box(u, v - h, 1, h + 1, cream);
            box(u, v + 1, 1, h, 0x8cd5d7);
            box(u, v, 1, 2, 0xff905c);
            if (i >= 8 && i < 20) box(u, v + 2, 1, 13 - i / 2, 0xffcc7a);
        }
    } else
        airplane(x, y, 1);
}
static void award(int ms, int t) {
    const int pinX = 2 * (originX + 40), pinY = 2 * (originY + 77);
    if (t < 840) {
        int y = 112 - tween(0, 12, t, 0, 280) + tween(0, 9, t, 625, 840);
        cut(172, y - 24, 52, 45, 6, ink);
        cut(175, y - 21, 46, 39, 4, 0x145264);
        tick(200, y - 4, 4, mint);
        box(195, y + 21, 10, 12, rig::gun);
        box(182, y + 31, 36, 4, ink);
    }
    if (t > 250 && t < int(kPinMs)) {
        auto hand = actor::direct(ms, actor::pin, t);
        int x = t < 850 ? 160 : (originX + hand.leftX + 11) * 2;
        int y = t < 850 ? tween(219, 172, t, 280, 780)
                        : (originY + hand.leftY - 4) * 2 + tween(0, 8, t, 1520, kPinMs);
        int size = tween(12, 7, t, 1470, kPinMs);
        for (int i = -1; i <= 1; ++i) {
            box(x + i * 5 - 1, y - size - 3, 3, 2 * size + 6, honey);
            box(x - size - 3, y + i * 5 - 1, 2 * size + 6, 3, honey);
        }
        cut(x - size, y - size, size * 2 + 1, size * 2 + 1, 3, ink);
        cut(x - size + 2, y - size + 2, size * 2 - 3, size * 2 - 3, 2, mint);
        tick(x + 1, y - 3, size > 9 ? 2 : 1, ink);
        sparkle(x + size, y - size, 3, honey);
    }
    if (t >= int(kPinMs)) {
        int q = t - int(kPinMs);
        int radius = tween(12, 46, q, 0, 490);
        if (q < 600)
            for (int i : {-1, 1})
                for (int j : {-1, 1})
                    sparkle(pinX + radius * i, pinY + radius * j, 5 - q / 120, (i == j) ? mint : cream);
        int reach = tween(0, 240, q, 0, 475);
        int trail = tween(0, 240, q, 450, 1050);
        for (int d : {-1, 1}) {
            int start = d < 0 ? pinX - reach : pinX + trail;
            box(start, 214, reach - trail, 3, mint);
            int h = tween(0, 192, q, 305, 770) - tween(0, 192, q, 795, 1240);
            box(d < 0 ? 1 : 236, 217 - h, 3, h, mint);
        }
        if (q < 450) box(pinX - 1, pinY + 17, 3, 214 - pinY - 17, mint);
        if (q > 335 && q < 1160) {
            int y = 108 + wave(q, 590, 3);
            cut(178, y - 14, 45, 34, 6, ink);
            cut(181, y - 11, 39, 28, 4, mint);
            tick(201, y - 1, 3, ink);
            sparkle(226, y - 15, 4, cream);
        }
    }
}
static void spriteBits(const char *const *rows, int count, int x, int y, int scale, Color fill) {
    for (int j = 0; j < count; ++j)
        for (int i = 0; rows[j][i]; ++i)
            if (rows[j][i] == 'X')
                box(x + i * scale - 1, y + j * scale - 1, scale + 2, scale + 2, ink);
    for (int j = 0; j < count; ++j)
        for (int i = 0; rows[j][i]; ++i)
            if (rows[j][i] == 'X')
                box(x + i * scale, y + j * scale, scale, scale, fill);
}
static void alertEffect(int ms, int t) {
    // Sprout raises a tiny pixel wrench under an amber warning spark.
    static constexpr const char *const wrench[] = {
        ".XXX..XXX",
        ".XXX..XXX",
        ".XXXXXXXX",
        "..XXXXXX.",
        "...XXXX..",
        "....XX...",
        "....XX...",
        "....XX..."
    };
    const int bob = wave(ms, 720, 2);
    const int wobble = wave(t, 560, 1);
    spriteBits(wrench, 8, 219 + wobble, 180 + bob, 2, 0xd6e2ea);
    const int wy = 158 + wave(ms, 820, 2);
    const int pulse = int((ms / 170) % 2);
    sparkle(209, wy, 3 + pulse, 0xffb43c);
    sparkle(209, wy, 2, 0xffe59a);
    box(208, wy - 1, 3, 3, 0xfff6cf);
    if ((ms / 120) % 2) {
        px(194, wy + 2, 0xffcf6a);
        px(224, wy + 2, 0xffcf6a);
    }
}
static void celebrateEffect(int ms, int t) {
    // Colorful pixel confetti and two little bursts around Cael and Sprout.
    static constexpr Color bits[] = {coral, 0xffc857, mint, 0x8ed7ff, 0xff8fd2, cream};
    for (int i = 0; i < 32; ++i) {
        const unsigned a = hash32(unsigned(i) * 53u + 17u);
        const int speed = 28 + int(a % 52);
        const int sway = wave(ms + i * 260, 1200 + int(a % 700), 8);
        const int x = ((int(a % 240) + sway) % 240 + 240) % 240;
        const int y = 32 + (int((a >> 9) % 184) + (ms / 20) * speed / 50) % 184;
        if (y >= 216) continue;
        const Color c = bits[i % 6];
        if (i % 4 == 0)
            sparkle(x, y, 2 + int(a % 2), c);
        else if (i % 3 == 0)
            box(x, y, 2, 4 + int(a % 3), c);
        else
            box(x, y, 4, 2 + int(a & 1), c);
    }
    static constexpr int burst[2][2] = {{74, 92}, {198, 148}};
    static constexpr int dirs[12][2] = {{12, 0}, {10, 6}, {6, 10}, {0, 12}, {-6, 10}, {-10, 6},
                                        {-12, 0}, {-10, -6}, {-6, -10}, {0, -12}, {6, -10}, {10, -6}};
    for (int b = 0; b < 2; ++b) {
        const int q = (t + b * 210) % 900;
        if (q > 720) continue;
        const int r = 13 + q / 24;
        const Color c = bits[b * 2];
        const Color c2 = bits[(b * 2 + 3) % 6];
        for (int i = 0; i < 12; ++i) {
            if ((i + b) % 4 == 0) continue;
            const int rr = r - (i % 2) * 3;
            const int x = burst[b][0] + dirs[i][0] * rr / 12;
            const int y = burst[b][1] + dirs[i][1] * rr / 12;
            if (y < 214) {
                box(x, y, 2, 2, (i + b) % 2 ? c : c2);
                const int tx = burst[b][0] + dirs[i][0] * (rr + 5) / 12;
                const int ty = burst[b][1] + dirs[i][1] * (rr + 5) / 12;
                if (ty < 216) px(tx, ty, cream);
            }
        }
    }
}
static void stretchEffect(int ms) {
    // Gentle tea-steam cue with warm accent sparkles.
    const int mx = 160, my = 188;
    cut(mx, my, 20, 18, 3, ink);
    cut(mx + 2, my + 2, 16, 14, 2, cream);
    box(mx + 4, my + 7, 12, 3, coral);
    box(mx + 4, my + 7, 12, 1, 0xffa05e);
    cut(mx + 18, my + 4, 9, 11, 3, ink);
    cut(mx + 20, my + 6, 5, 7, 2, cream);
    for (int i = 0; i < 3; ++i) {
        const int rise = (int(ms / 20) + i * 140) % 520;
        const int sx = mx + 4 + i * 5 + wave(ms + i * 240, 950, 2);
        const int sy = my - 4 - rise / 28;
        if (sy > 150) {
            box(sx, sy, 2, 5, i == 1 ? 0xffedc8 : 0xd9edf1);
            px(sx + (i % 2 ? -1 : 2), sy + 2, 0xfff6df);
        }
    }
    static constexpr int spots[7][2] = {{40, 78}, {132, 62}, {186, 100}, {150, 130},
                                        {26, 148}, {112, 168}, {226, 126}};
    for (int i = 0; i < 7; ++i) {
        if ((ms / 240 + i * 3) % 5 == 0) continue;
        const int x = spots[i][0] + wave(ms + i * 170, 1500, 3);
        const int y = spots[i][1] + wave(ms + i * 110, 1250, 2);
        sparkle(x, y, 1 + ((ms / 300 + i) % 3), i % 2 ? honey : 0xffb370);
    }
}
static void cloudyLayer(int ms) {
    const Color body = 0xb9d0d8, light = 0xdce9eb, shade = 0x7f9cae;
    for (int i = 0; i < 5; ++i) {
        const int x = ((i * 79 + ms / (26 + i * 4)) % 320) - 40;
        const int y = 24 + (i * 53) % 112;
        const int w = 44 + (i * 17) % 34;
        cut(x, y + 3, w, 12, 5, shade);
        cut(x + 4, y - 4, w - 8, 16, 7, body);
        oval(x + w / 4, y - 7, w / 6, 8, body);
        oval(x + w * 2 / 3, y - 5, w / 5, 7, body);
        box(x + 8, y - 2, w / 2, 3, light);
        box(x + w / 3, y - 8, w / 4, 2, light);
    }
    for (int i = 0; i < 3; ++i) {
        const int x = ((ms / (70 + i * 20) + i * 97) % 300) - 30;
        box(x, 16 + i * 19, 96 + i * 24, 3, 0x8fa9b7);
    }
}
static void rainLayer(int ms) {
    const Color drop = 0x9fd7e8, bright = 0xd7f2f8, splash = 0xc7e6ee;
    for (int i = 0; i < 34; ++i) {
        const unsigned a = hash32(unsigned(i) * 97u + 11u);
        const int speed = 260 + int(a % 140);
        const int x = (int(a % 280) + ms / (18 + int(a % 5))) % 280 - 20;
        const int y = (int(a >> 9) % 220 + ms * speed / 1000) % 230 - 6;
        const int len = 4 + int(a % 4);
        if (y < 219) {
            line(x, y, x - 2, y + len, drop);
            px(x + 1, y, bright);
        }
    }
    // A gentle pixel umbrella clear of the header, with little rain splashes.
    const int ux = 214, uy = 44 + wave(ms, 1800, 2);
    for (int i = -12; i <= 12; ++i) {
        const int h = 9 - mag(i) * 5 / 12;
        box(ux + i, uy - h, 1, h, i % 4 == 0 ? cream : 0xff9a66);
    }
    box(ux - 12, uy - 1, 25, 2, coral);
    line(ux, uy + 1, ux, uy + 22, pale);
    line(ux, uy + 22, ux - 4, uy + 24, pale);
    line(ux - 4, uy + 24, ux - 6, uy + 21, pale);
    for (int i = 0; i < 6; ++i) {
        const int x = 18 + (i * 43 + ms / 90) % 204;
        const int y = 188 + (i * 17) % 26;
        if ((ms / 70 + i * 3) % 4 < 2) {
            box(x - 2, y, 5, 1, splash);
            box(x - 1, y - 1, 1, 1, bright);
            box(x + 1, y - 1, 1, 1, bright);
        }
    }
}
static void fogLayer(int ms) {
    static constexpr Color bands[] = {0x9eb8c4, 0xb5cbd2, 0x8aa6b5};
    for (int i = 0; i < 8; ++i) {
        const int y = 70 + i * 16 + wave(ms + i * 430, 3400, 2);
        const int w = 110 + (i * 37) % 100;
        const int x = ((i * 67 + ms / (34 + i * 3)) % 360) - 80;
        cut(x, y, w, 7, 3, bands[i % 3]);
        box(x + 12, y + 2, w - 24, 1, 0xc9dde1);
    }
    const int x = ((ms / 50) % 320) - 60;
    box(x, 112, 130, 3, 0xb8cfd5);
    box(x + 160, 118, 110, 2, 0xa9c2ca);
}
static void snowLayer(int ms) {
    const Color flake = 0xffffff, soft = 0xcfe7f2;
    for (int i = 0; i < 42; ++i) {
        const unsigned a = hash32(unsigned(i) * 131u + 7u);
        const int speed = 40 + int(a % 45);
        const int drift = wave(ms + int(a % 3000), 1600 + int(a % 900), 8);
        const int x = int(a % 240) + drift;
        const int y = (int((a >> 8) % 220) + ms * speed / 1000) % 220;
        const int size = 1 + int(a % 3) % 2;
        if (y < 218) {
            box(x, y, size, size, (a & 8) ? flake : soft);
            if ((a & 32) && y > 1) px(x, y, flake);
        }
    }
    for (int i = 0; i < 5; ++i) {
        const int x = (i * 53 + 17 + wave(ms + i * 700, 2600, 11)) % 240;
        const int y = (i * 41 + 13 + ms / (40 + i * 7)) % 214;
        sparkle(x, y, 1 + (i % 2), 0xf7fbff);
    }
}
static void windyLayer(int ms) {
    const Color ribbon = 0xe8f4f4, gust = 0xbfe4e8, waveHi = 0xfff3d6;
    for (int i = 0; i < 7; ++i) {
        const int y = 30 + i * 19 + wave(ms + i * 240, 1500, 7);
        const int x = ((i * 71 + ms / (14 + i)) % 300) - 50;
        const int len = 48 + (i * 13) % 42;
        for (int k = 0; k < len; k += 2) {
            const int yy = y + wave(k * 14 + i * 120, 130, 2);
            box(x + k, yy, 2, 1, i % 2 ? ribbon : gust);
        }
        box(x + len, y - 2, 2, 2, i % 2 ? ribbon : gust);
        box(x + len - 2, y - 3, 2, 1, i % 2 ? ribbon : gust);
    }
    for (int i = 0; i < 70; ++i) {
        const unsigned a = hash32(unsigned(i) + 900u);
        const int y = 94 + int(a % 108);
        const int x = (int(a >> 8) % 260 + ms / (10 + int(a % 12))) % 280 - 20;
        const int w = 3 + int(a % 5);
        box(x, y, w, 1, (a & 3) ? waveHi : 0xa9e6e0);
        if (a & 8) box(x + 2, y - 1, w, 1, ribbon);
    }
}
static void newYearLayer(int ms) {
    static constexpr int bursts[4][2] = {{42, 42}, {118, 28}, {190, 54}, {74, 88}};
    static constexpr int dirs[12][2] = {{12, 0}, {10, 6}, {6, 10}, {0, 12}, {-6, 10}, {-10, 6},
                                        {-12, 0}, {-10, -6}, {-6, -10}, {0, -12}, {6, -10}, {10, -6}};
    static constexpr Color colors[5] = {coral, honey, mint, 0x9cdbff, cream};
    for (int b = 0; b < 4; ++b) {
        const int cx = bursts[b][0], cy = bursts[b][1];
        const int r = 11 + wave(ms + b * 420, 1100, 5) + ((ms / 260 + b * 3) % 4) * 2;
        const Color c = colors[b % 5];
        const Color c2 = colors[(b + 2) % 5];
        sparkle(cx, cy, 2 + (b & 1), c);
        for (int i = 0; i < 12; ++i) {
            if ((ms / 130 + i * 5 + b * 7) % 4 == 0) continue;
            const int ix = cx + dirs[i][0] * (r - 4) / 12;
            const int iy = cy + dirs[i][1] * (r - 4) / 12;
            const int x = cx + dirs[i][0] * r / 12;
            const int y = cy + dirs[i][1] * r / 12;
            if (y > 140) continue;
            line(ix, iy, x, y, i % 2 ? c : c2);
            px(x, y, cream);
            const int tx = cx + dirs[i][0] * (r + 4) / 12;
            const int ty = cy + dirs[i][1] * (r + 4) / 12;
            if (ty < 140 && ((ms / 90 + i + b) % 3)) px(tx, ty, c);
        }
    }
    for (int i = 0; i < 24; ++i) {
        const int x = (i * 53 + 11) % 236;
        const int y = 6 + (i * 37) % 84;
        if ((ms / 200 + i * 7) % 5 < 3) sparkle(x, y, 1 + (i % 2), colors[i % 5]);
    }
}
static void solsticeLayer(int ms) {
    const Color glow = 0xffcf7a, ember = 0xffe6b0, dim = 0xd9774c;
    for (int i = 0; i < 7; ++i) {
        const int x = 18 + i * 33 + wave(ms + i * 430, 5200, 4);
        const int y = 138 + (i * 7) % 34 + wave(ms + i * 270, 2100, 3);
        cut(x - 5, y - 6, 11, 11, 3, 0x3c2833);
        cut(x - 4, y - 5, 9, 9, 2, glow);
        box(x - 2, y - 3, 5, 3, ember);
        box(x - 3, y - 4, 3, 1, cream);
        box(x - 4, y + 4, 9, 2, dim);
        sparkle(x, y - 9, 2 + (i & 1), ember);
        for (int j = 0; j < 7; ++j) {
            const int ry = y + 9 + j * 4;
            if (ry >= 219) break;
            int w = 7 - j % 3 + wave(ms + i * 300 + j * 170, 1400, 2);
            if (w < 1) w = 1;
            box(x - w / 2, ry, w, 1 + (j % 2), j < 3 ? ember : j < 5 ? glow : dim);
        }
        box(x - 7, y + 7 + wave(ms, 900, 1), 15, 1, 0xc88258);
    }
    for (int i = 0; i < 4; ++i) {
        const int x = ((ms / (80 + i * 30) + i * 73) % 300) - 20;
        box(x, 190 + i * 6, 54 + i * 8, 1, 0xf0a35e);
    }
}
static void meteorLayer(int ms) {
    static constexpr Color trails[3] = {cream, 0xbfe8ff, 0xffe0a8};
    for (int i = 0; i < 10; ++i) {
        const int period = 1100 + i * 260;
        const int t = (ms + i * 431) % period;
        if (t > 780) continue;
        const int x = 232 - (i % 3) * 88 - t * (150 + i * 16) / 780;
        const int y = 8 + (i * 17) % 66 + t * (34 + i * 2) / 780;
        const int len = 13 + i * 2;
        for (int k = 0; k < len; ++k) {
            const int u = x + k * 2, v = y - k;
            if (v < 0) break;
            box(u, v, 2, 2, trails[i % 3]);
            if (k > len - 4) sparkle(u, v, 1 + (i & 1), cream);
        }
    }
    for (int i = 0; i < 28; ++i) {
        const int x = (i * 67 + 13) % 238;
        const int y = 4 + (i * 29) % 92;
        if ((ms / 260 + i * 5) % 3) sparkle(x, y, 1 + (i % 2), i % 3 ? 0xdff2ff : cream);
    }
}
static void atmosphere(int ms) {
    if (s.weather == 1) cloudyLayer(ms);
    if (s.weather == 2) rainLayer(ms);
    if (s.weather == 3) fogLayer(ms);
    if (s.weather == 4) snowLayer(ms);
    if (s.weather == 5) windyLayer(ms);
    const int special = specialDay();
    if (special == 1) newYearLayer(ms);
    if (special == 2) solsticeLayer(ms);
    if (special == 3) meteorLayer(ms);
}
static void front(int phase, int ms, int rest = 0) {
    const int t = int(s.now - s.start);
    const int age = s.switching ? int(s.now - s.switched) : 360;
    bool visiting = s.act == Act::wave || s.act == Act::letter || s.act == Act::breeze;
    bool busy = s.act == Act::award || s.act == Act::stretch || s.act == Act::alert || s.act == Act::celebrate;
    int mood = visiting || busy ? 0 : age < 140 ? s.previousMood : s.mood;
    int lift = age < 140 ? tween(0, 6, age, 0, 140) : tween(6, 0, age, 140, 360);
    sea(phase, ms, 0);
    if (top < 220) {
        // Props may enter from below. An arbitrary strip crossing the name
        // must produce exactly the same pixels as the panel's 20-row strips.
        const int end = bottom;
        bottom = std::min(bottom, 220);
        if (rest) dusk::nightfall(rest);
        atmosphere(ms);
        // One quiet ledge, leaving the horizon open behind the portrait.
        box(0, 201, 240, 19, ink);
        box(0, 201, 240, 3, 0xffce88);
        box(0, 204, 240, 8, 0xb76646);
        box(0, 206, 240, 2, 0xd78c56);
        for (int x : {16, 63, 140, 217})
            box(x, 209, 18, 1, 0x884342);
        if (mood == 2)
            away(ms, phase);
        else {
            int pose = mood == 1 ? (s.active > 1 ? 8 : 1) : mood == 3 ? 6 : actor::listen;
            if (s.act == Act::wave) pose = 2;
            if (s.act == Act::stretch) pose = 3;
            if (s.act == Act::letter) pose = actor::toss;
            if (s.act == Act::award) pose = actor::pin;
            if (mood == 1) keyboard(ms);
            portrait(ms, phase, pose, t, lift, rest);
            if (rest > 105) {
                yaya(209, 204, ms, 9, rest, 0);
                dusk::dreams(212, 156, rest);
            } else
                sprout(ms, mood, t, pose);
            if (mood == 1) {
                box(67, 212, 128, 8, ink);
                for (int i = 0; i < 15; ++i)
                    box(70 + i * 8, 213, 6, 4, i == (ms / 95) % 15 ? honey : 0x829bb4);
            }
            if (s.act == Act::wave && t > 240 && t < 1490) bubble(195, 51 + wave(ms, 700, 2), false);
            if (s.act == Act::breeze) micGauge();
            if (s.act == Act::letter) social(t, ms);
            if (s.act == Act::award) award(ms, t);
            if (s.act == Act::alert) alertEffect(ms, t);
            if (s.act == Act::celebrate) celebrateEffect(ms, t);
            if (s.act == Act::stretch) stretchEffect(ms);
            if (s.act == Act::restore) mechanic(t);
        }
#ifndef CAEL_PORTRAIT_PREVIEW
        if (!rest && s.active && !s.idle && s.online) {
            for (int i = 0; i < 3; ++i) {
                int h = 2 + actor::wave(ms + i * 175, 820, 8);
                box(150 + i * 6, 23 - h, 4, h, moodInk[s.mood]);
            }
        }
        roomHeader();
#endif
        bottom = end;
    }
    wordmark();
}
#include "profile-qr.inc"
// The two stamps echo the 15-by-9 ping-pong ball display, one dot per LED.
static void stamp(int y, const uint16_t (&rows)[9], Color light) {
    if (y - 2 >= bottom || y + 28 <= top) return;
    cut(174, y - 2, 48, 30, 3, 0x16354b);
    for (int j = 0; j < 9; ++j) {
        int v = y + j * 3;
        if (v >= bottom || v + 2 <= top) continue;
        for (int i = 0; i < 15; ++i)
            box(176 + i * 3, v, 2, 2, rows[j] & (1 << (14 - i)) ? light : 0x305063);
    }
}
static void reverseSide(int phase, int ms) {
    constexpr Color paper = 0xffefd2, type = 0x11293a, muted = 0x34636a;
    box(0, 0, 240, 320, ink);
    cut(6, 6, 228, 308, 23, paper);
    cut(11, 11, 218, 84, 18, type);
    cut(19, 19, 68, 68, 12, 0x276071);
    actor::portrait.put(12, 19, phase);
    actor::features(12, 19, 0, 0, ms % 4500 < 125 ? 2 : 0, 2);
    actor::fringe.put(12, 19, phase);
    actor::phones.put(12, 19, phase);
    label(100, 26, "CAEL", paper, 4);
    han(100, 62, "软件工程师", moodInk[s.mood], 17);
    for (int i = 0; i < 3; ++i)
        cut(192 + 9 * i, 67, 6, 6, 2, i < s.taps ? mint : 0x527384);
    label(21, 106, "ABOUT ME", muted);
    han(21, 118, "写代码也画电路板", type);
    label(21, 147, "ASK ME", muted);
    han(21, 159, "乒乓球怎么当像素", type);
    static constexpr uint16_t code[] = {0, 0x40, 0x450, 0x848, 0x1084, 0x908, 0x510, 0x100, 0};
    static constexpr uint16_t love[] = {0, 0x630, 0xf78, 0xff8, 0x7f0, 0x3e0, 0x1c0, 0x80, 0};
    stamp(107, code, mint);
    stamp(148, love, 0xff805f);
    for (int i = 0; i < 26; ++i)
        box(18 + i * 8, 186, 4, 1, 0x9f9385);
    oval(6, 186, 6, 6, ink);
    oval(233, 186, 6, 6, ink);
    // Four clear modules surround the 29x29 matrix on every side.
    cut(14, 193, 111, 111, 5, 0xffffff);
    for (int j = 0; j < 29; ++j) {
        int y = 205 + 3 * j;
        if (y >= bottom || y + 3 <= top) continue;
        for (int i = 0; i < 29; ++i)
            if (profileQR[j] & (1u << i)) box(26 + 3 * i, y, 3, 3, ink);
    }
    label(130, 201, "PROJECTS", muted);
    label(130, 214, "CAEL", type, 2);
    label(130, 233, "PASSPORT", type, 2);
    label(130, 256, "GITHUB", muted);
    label(130, 268, "MR-ADDICT", type);
    han(130, 282, "扫码认识我", type, 17);
}
static void display(int phase, int ms) {
    int t = s.flipping ? int(s.now - s.flipped) : int(kFlipMs);
    if (s.card == (t >= 180))
        reverseSide(phase, ms);
    else
        front(phase, ms);
    if (!s.flipping) return;
    // Fold each scanline toward the vertical spine, in place. The two
    // halves are read from the inside out, before either can be overwritten.
    int width = tween(120, 2, t, 0, 180) + tween(0, 118, t, 180, kFlipMs);
    for (int y = top; y < bottom; ++y) {
        auto *row = pixels + (y - top) * 240;
        for (int d = 0; d < width; ++d) {
            int src = d * 120 / width;
            row[119 - d] = row[119 - src];
            row[120 + d] = row[120 + src];
        }
        std::fill_n(row, 120 - width, rgb(ink));
        std::fill_n(row + 120 + width, 120 - width, rgb(ink));
    }
    if (width < 112) box(120 + (s.card ? -width : width - 2), 9, 2, 302, mint);
}
} // namespace identity

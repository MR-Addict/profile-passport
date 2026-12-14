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
static void front(int phase, int ms, int rest = 0) {
    const int t = int(s.now - s.start);
    const int age = s.switching ? int(s.now - s.switched) : 360;
    bool visiting = s.act == Act::wave || s.act == Act::letter || s.act == Act::breeze;
    bool busy = s.act == Act::award || s.act == Act::stretch;
    int mood = visiting || busy ? 0 : age < 140 ? s.previousMood : s.mood;
    int lift = age < 140 ? tween(0, 6, age, 0, 140) : tween(6, 0, age, 140, 360);
    sea(phase, ms, 0);
    if (top < 220) {
        // Props may enter from below. An arbitrary strip crossing the name
        // must produce exactly the same pixels as the panel's 20-row strips.
        const int end = bottom;
        bottom = std::min(bottom, 220);
        if (rest) dusk::nightfall(rest);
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

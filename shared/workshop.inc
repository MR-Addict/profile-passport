#include "sea.inc"
#include "bench.inc"
#include "rest.inc"
static void micGauge() {
    cut(60, 32, 120, 24, 6, ink);
    cut(70, 35, 6, 10, 2, coral);
    box(68, 44, 10, 2, cream);
    box(72, 46, 2, 5, cream);
    box(67, 41, 1, 4, cream);
    box(78, 41, 1, 4, cream);
    for (int k = 0; k < 21; k++) {
        int h = 1 + (k * 7 + s.now / 100) % 7 * s.wind / 100;
        box(86 + k * 4, 44 - h, 2, h * 2, k * 100 < 21 * s.wind ? mint : 0x506276);
    }
}
static void tideClock(int ms) {
    int x = 170, y = 146;
    cut(x - 13, y - 16, 27, 18, 3, ink);
    cut(x - 11, y - 14, 23, 13, 2, 0x354658);
    oval(x - 3, y - 8, 5, 5, 0x10172e);
    oval(x - 3, y - 8, 4, 4, 0x21628a);
    box(x - 5, y - 10, 2, 3, mint);
    line(x - 3, y - 6, x + 1, y - 8, 0xffda79);
    for (int j = 0; j < 3; j++)
        box(x + 4, y - 10 + j * 3, 2 + (ms / 900 + j) % 4, 1, 0xfbc478);
}
// Two alternate dioramas use the exact same camera anchor as the small badge.
static void postcard(int id, int ms) {
    box(0, 0, 240, 320, ink);
    if (id == 1) {
        for (int i = 0; i < 222; i++)
            box(0, i, 240, 1,
                i < 160 ? mix(0x249b9f, 0x124258, i * 256 / 160) : mix(0x886644, ink, (i - 160) * 256 / 62));
        for (int i = 0; i < 11; i++) {
            int x = i * 31 - 52;
            for (int j = 0; j < 90; j++)
                if (i % 3 == 1) box(x - j / 2, j, 12 + j / 9, 1, mix(0x47c3bc, 0x1a707e, j * 2));
        }
        for (int i = 0; i < 42; i++) {
            int x = hash32(412 + i) % 237, y = (hash32(731 + i) % 192 + 191 - ms / 75 % 191) % 192;
            int r = 1 + i % 3;
            oval(x, y, r, r, 0x84e9df);
            oval(x, y, r - 1, r - 1, 0x347785);
            px(x, y - r, cream);
        }
        for (int i = 0; i < 27; i++) {
            int x = i % 2 ? i * 2 : 240 - i * 2, h = 32 + hash32(i) % 93;
            Color c = i % 3 == 0 ? 0x327773 : i % 3 == 1 ? 0xea6d50 : 0xffc372;
            for (int j = 0; j < h; j++) {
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
        yaya(177, 168, ms, 7, 1200, 55);
    } else {
        for (int i = 0; i < 220; i++)
            box(0, i, 240, 1, mix(0x071123, 0x17293e, 220 - mag(110 - i) * 2));
        for (int j = 0; j < 151; j++) {
            int x = hash32(j + 142) % 240, y = hash32(j + 821) % 200;
            sparkle(x, y, (j + ms / 250) % 11 ? 0 : 1, 0x749bbb);
        }
        // Orthographic rotating globe with a terminator.
        for (int y = std::max(top, 27); y < std::min(bottom, 183); y++)
            for (int x = 55; x <= 211; x++) {
                int u = x - 133, v = y - 105, r2 = u * u + v * v;
                if (r2 > 77 * 77) continue;
                int d = (u + 100 + ms / 120) % 180;
                int z = (int)(hash32(d / 12 + 151 * (v + 80) / 11) % 11);
                Color c = z < 4 ? 0x67ad98 : z < 6 ? 0x407281 : 0x1c4974;
                if ((d % 28 == 1) || (v % 27 == 1)) c = mix(c, 0x749bbb, 85);
                if (r2 > 74 * 74) c = 0x82d8d8;
                px(x, y, mix(c, 0x081025, cap((u + v + 7) * 4, 0, 238)));
            }
        line(28, 142, 226, 68, 0xffbf71);
        sparkle(185, 83, 3, cream);
        for (int k = 0; k < 39; k++)
            box(24 + 5 * k, 191, 1, k % 5 ? 3 : 7, k == 19 ? coral : 0xeab979);
        yaya(184, 170, ms, 7, 0, 34);
    }
    cael(94, 159, ms, 5, 1300, id == 1 ? 1 : 3);
    center(236, id == 1 ? "TIDAL" : "NIGHT", cream, 4);
    center(280, id == 1 ? "BAY  /  01" : "RADIO  /  02", mint, 2);
}
static void roomHeader() {
    char tmp[8];
    clockText(tmp);
    label(23, 15, tmp, ink, 2);
    label(22, 14, tmp, cream, 2);
    bluetooth(181, 14);
    battery(195, 15, cream);
}
static void room(int phase, int pose, int t, int ms, int f, int rest = -1, bool waking = false) {
    bool working = (pose == 1 || pose == 8) && rest < 90;
    Act event = rest < 0 ? s.act : Act::none;
    sea(phase, ms, s.count - (event == Act::letter && t < 2890 && s.count > 0 ? 1 : 0));
    if (rest > 0) {
        roomHeader();
        dusk::nightfall(rest);
    }
    if (top < 220 && bottom > 40) {
        const int lift = f * 5 / 9, tilt = pose == 5 ? 0 : s.tiltX / 25;
        if (f < 82) {
            // Shelf bolted to a folding mast rather than floating over the desk.
            box(15, 83 + lift, 4, 69, ink);
            box(16, 83 + lift, 1, 66, 0x955d53);
            collection(86 + lift);
            // Padded seat, anodized steel foot, exposed cable.
            cut(61, 113 + lift, 59, 53, 9, ink);
            cut(63, 115 + lift, 55, 47, 8, 0x44354c);
            box(65, 123 + lift, 5, 23, 0x7f5162);
            monitor(135 + tilt, 91 + lift, 47, 47, ms, working, rest);
            if (pose == 8)
                monitor(172 + tilt, 82 + lift, 34, 30, ms, working, rest);
            else
                tideClock(ms);
            lamp(30, 157 + lift, fuel() >= 0 && fuel() < 20, rest);
        }
        if (f >= 70) {
            // The folded workbench becomes a little sailing skiff.
            for (int i = 0; i < 22; i++) {
                box(17 + i * 2, 158 + i, 202 - i * 4, 1,
                    i < 3    ? 0xffd385
                    : i < 7  ? 0x913844
                    : i < 9  ? cream
                    : i < 16 ? 0x315272
                             : 0x15273e);
            }
            for (int x = 47; x < 198; x += 21) {
                oval(x, 170, 3, 3, ink);
                oval(x, 170, 2, 2, 0xffc262);
            }
            box(44, 181, 150, 1, 0x76bac1);
            box(55, 183, 50, 1, 0xc7eac9);
        } else
            deck(f, working, ms);
        if (f < 70) {
            batteryJar(210 - f / 3, 159 + f / 4, fuel(), ms);
            cut(46, 146, 12, 13, 1, ink);
            box(47, 146, 10, 10, cream);
            box(48, 147, 8, 2, 0x74393b);
            box(57, 149, 4, 5, cream);
            box(57, 150, 3, 3, ink);
            for (int i = 0; i < 2; i++)
                line(49 + i * 4, 143, 47 + i * 4 + wave(ms, 900, 2), 137, 0xffe4bb);
        } else
            pack(156, 166);
        if (rest > 12)
            actor::restCael(49 + tilt, 61 + s.tiltY / 50, ms, pose, phase, rest, waking);
        else
            cael(94 + tilt, 159 + (pose == 5 ? 0 : s.tiltY / 50), ms, pose, t, phase);
        int wind = event == Act::breeze ? s.wind : (f >= 70 ? 50 + wave(ms, 3600, 33) : 0);
        if (rest > 118) {
            yaya(f >= 70 ? 176 : 186, f >= 70 ? 140 : 154, ms, 9, rest, 0);
            dusk::dreams(f >= 70 ? 184 : 194, f >= 70 ? 105 : 119, rest);
        } else
            yaya(f >= 70 ? 176 : 186, f >= 70 ? 140 : 154, ms, event == Act::breeze ? 7 : pose, t, wind);
        if (f >= 70) {
            line(40, 157, 40, 84, ink);
            line(41, 157, 41, 84, 0xffdf89);
            for (int k = 0; k < 23; k++) {
                int h = (24 - k) * 14 / 24;
                box(39 - k, 88 + wave(ms + 28 * k, 1200, 3), 1, h, k % 5 ? coral : 0xffaa60);
            }
            line(12, 156, 38, 102, ink);
            for (int k = 0; k < 52; k++)
                box(38 - k / 2, 104 + k, 1 + k / 2, 1, k >= 37 && k < 44 ? coral : k < 28 ? cream : 0xffd78d);
        }
    }
    if (event == Act::restore) mechanic(t);
    if (event == Act::letter) flight(t);
    if (event == Act::breeze) {
        micGauge();
        for (int i = 0; i < 9; i++) {
            int x = (ms / 5 + 32 * i) % 295 - 35;
            box(x, 61 + i * 13, s.wind / 4, 1, 0xe6faff);
        }
        if (s.wind > 15) airplane(4 + t * 232 / 3000, 69 + wave(ms, 900, 12), 1);
    }
    if (event == Act::wave) {
        int yy = 57 + wave(t, 700, 2);
        cut(131, yy, 44, 24, 4, ink);
        cut(133, yy + 2, 40, 20, 3, cream);
        line(137, yy + 24, 132, yy + 28, ink);
        label(142, yy + 5, "HI", ink, 2);
    }
    if (rest <= 0) roomHeader();
    wordmark();
}
#ifndef CAEL_BAKE
#include "portal.inc"
static void innerSpace(int id, int p, int phase) {
    int t = p * p / 1000;
    int w = 18 + (222 * t / 1000), h = w * 4 / 3;
    int left = 108 + 12 * t / 1000 - w / 2, up = 129 + 31 * t / 1000 - h / 2;
    if (bottom <= up || top >= up + h) return;
    int frame = id == 2 ? 2 + phase : id;
    for (int y = std::max(top, up); y < std::min(bottom, up + h); y++) {
        int r = frame * 320 + (y - up) * 320 / h;
        int acc = 0, x = 0;
        uint16_t *dst = pixels + (y - top) * 240;
        for (auto j = portIndex[r]; j < portIndex[r + 1]; j++) {
            unsigned v = portRuns[j];
            acc += (v >> 16) * w;
            while (x * 240 < acc && x < w) {
                dst[left + x] = (uint16_t)v;
                ++x;
            }
        }
    }
}
#endif
static int ambientPose(int ms) {
    return !s.online ? 7 : s.idle ? 6 : s.active > 1 ? 8 : s.active ? 1 : (ms % 31000 > 25600 ? 6 : 0);
}
static void workshop() {
    int t = int(s.now - s.start), ms = (int)(s.now % 86400000), phase = season();
    int pose = ambientPose(ms);
    int f = s.online ? 0 : 100;
    switch (s.act) {
    case Act::wave:
        pose = 2;
        break;
    case Act::stretch:
        pose = 3;
        break;
    case Act::letter:
        pose = 4;
        break;
    case Act::portal:
        pose = 5;
        break;
    case Act::open:
        f = 100 - cap(t * 100 / 1050, 0, 100);
        break;
    case Act::fold:
        f = cap(t * 100 / 1050, 0, 100);
        break;
    default:
        break;
    }
    if (s.act == Act::portal && t >= 900 && t < 5400) {
        int stage = (t - 900) / 1500, p = (t - 900) % 1500;
        if (stage == 0)
            room(phase, pose, t, ms, f);
        else
            postcard(stage, ms);
#ifndef CAEL_BAKE
        innerSpace(stage, std::min(1000, p * 1000 / 1499), phase);
#else
        (void)p;
#endif
    } else
        room(phase, pose, t, ms, f);
}
static void restScene(int progress, bool waking) {
    int p = cap(progress, 0, 1000), ms = int(s.now % 86400000);
    if (p >= 978) {
        box(0, 0, 240, 320, 0);
    } else {
        room(season(), ambientPose(ms), 0, ms, s.online ? 0 : 100, p, waking);
        dusk::dim(p);
        dusk::lanterns(p, ms);
    }
    dusk::northStar(p, waking);
}

// Yaya is one whole seed. The two-tone curl is the underside of one folded
// leaf, not a pair of antennae. Its motion trails her glance and footwork.
static constexpr auto kernel = [] {
    Layer<-19, -32, 39, 31> a;
    a.p(edge, {{-18, -15},
               {-15, -21},
               {-10, -27},
               {-4, -31},
               {1, -32},
               {8, -29},
               {13, -24},
               {17, -18},
               {19, -12},
               {18, -7},
               {14, -4},
               {9, -2},
               {-7, -2},
               {-13, -4},
               {-17, -7},
               {-19, -11}});
    a.p(beige, {{-17, -15},
                {-14, -21},
                {-9, -27},
                {-3, -30},
                {1, -31},
                {7, -28},
                {12, -24},
                {16, -18},
                {18, -12},
                {17, -7},
                {13, -5},
                {8, -3},
                {-7, -3},
                {-12, -5},
                {-16, -7},
                {-18, -11}});
    a.p(linen, {{-17, -15},
                {-14, -21},
                {-9, -27},
                {-3, -30},
                {2, -30},
                {9, -26},
                {14, -20},
                {16, -14},
                {16, -9},
                {12, -5},
                {7, -4},
                {-7, -4},
                {-12, -5},
                {-16, -7},
                {-18, -11}});
    a.p(ivory, {{-17, -14},
                {-14, -21},
                {-9, -27},
                {-2, -30},
                {4, -29},
                {9, -26},
                {14, -19},
                {15, -14},
                {13, -9},
                {8, -6},
                {0, -5},
                {-9, -5},
                {-15, -7},
                {-18, -11}});
    a.p(white, {{-16, -17}, {-13, -23}, {-8, -27}, {-4, -28}, {-11, -21}, {-15, -14}});
    a.r(-13, -17, 2, 1, white);
    a.r(-11, -22, 3, 1, white);
    a.r(10, -7, 3, 1, linen);
    return a;
}();
static constexpr auto curl = [] {
    Layer<-16, -13, 23, 16> a;
    a.p(edge, {{-2, 2},
               {-4, -4},
               {-7, -1},
               {-12, 1},
               {-15, 0},
               {-16, -3},
               {-14, -7},
               {-9, -10},
               {-4, -12},
               {1, -12},
               {5, -8},
               {7, -3},
               {7, 2}});
    a.p(ivory,
        {{-1, 2}, {-4, -7}, {-14, -1}, {-15, -4}, {-12, -7}, {-6, -10}, {-1, -11}, {3, -9}, {6, -4}, {7, 2}});
    a.p(moss, {{-4, -6}, {-7, -2}, {-11, 0}, {-14, -1}, {-15, -3}, {-12, -6}, {-7, -8}});
    a.p(sage, {{-5, -7}, {-9, -3}, {-12, -1}, {-14, -1}, {-15, -3}, {-12, -6}, {-8, -8}});
    a.p(sprout, {{-6, -7}, {-12, -5}, {-14, -3}, {-12, -6}, {-8, -8}});
    a.l(-10, -8, -6, -10, white);
    a.r(-5, -10, 5, 1, white);
    a.l(0, -10, 3, -8, white);
    a.l(4, -7, 6, -2, linen);
    return a;
}();
inline void leaf(int x, int y, int bend, int flutter) {
    for (int v = -13; v <= 2; ++v) {
        int j = y + v;
        if (j < top - 4 || j >= bottom + 4) continue;
        int offset = (2 - v) * bend / 13;
        for (int u = -16; u <= 6; ++u) {
            int index = curl.data[v + 13][u + 16];
            if (index) px(x + u + offset, j + (u < 0 ? -u * flutter / 16 : 0), palette[index]);
        }
    }
}
inline void foot(int x, int y, bool left) {
    oval(x, y - 3, 4, 2, palette[edge]);
    box(x - 2, y - 4, 5, 4, palette[edge]);
    oval(x, y - 3, 3, 2, palette[left ? ivory : linen]);
    box(x - 2, y - 5, 5, 4, palette[left ? ivory : linen]);
    box(x - 1, y - 2, 3, 1, palette[left ? linen : beige]);
}
inline void dotEye(int x, int y, int closed) {
    if (closed) {
        int dy = closed == 2 ? -1 : 1;
        box(x - 2, y, 5, 1, palette[edge]);
        box(x - 1, y + dy, 3, 1, palette[edge]);
        return;
    }
    box(x - 2, y - 2, 5, 5, 0x192027);
    box(x - 1, y - 3, 3, 7, 0x192027);
    box(x - 1, y - 2, 2, 2, palette[white]);
    px(x + 1, y + 2, palette[jade]);
}
inline void drawYaya(int cx, int base, int ms, int pose, int t, int wind) {
    int tx = 0, ty = 0, gaze = -1, look = 0, step = 0, bend = 0, flutter = 0, surprise = 0;
    const int beat = ms % 4970;
    int closed = (beat > 1980 && beat < 2110) || (beat > 4490 && beat < 4610) ? 1 : 0;
    int breath = wave(ms + 110, 2340, 1);
    int delayed = wave(ms + 2180, 2340, 1);
    gaze = beat < 3110 ? -2 : 0;
    if (pose == 9) {
        // One last look at the traveller. The soft leaf settles after the eyes.
        tx = tween(0, -5, t, 260, 460);
        ty = tween(0, 2, t, 390, 595);
        bend = tween(0, -3, t, 331, 502) + tween(0, 1, t, 548, 646);
        flutter = tween(0, 3, t, 456, 633);
        breath = t >= 486 ? 0 : breath;
        delayed = t >= 486 ? 0 : delayed;
        gaze = -2;
        look = t < 300 ? -1 : 1;
        closed = t >= 415 || (t >= 266 && t < 320);
        surprise = t >= 331 && t < 494;
    } else if (pose == 7) {
        wind = wind < 0 ? 0 : wind > 100 ? 100 : wind;
        // The feet plant a little further apart before she leans into the gust.
        int gust = wave(ms, 330, 3) - 1;
        step = wind / 38;
        tx = wind / 32;
        ty = wind / 58;
        bend = wind * (6 + gust) / 100;
        flutter = wind > 26 ? wave(ms, 310, 5) - 3 : -1;
        closed = wind > 54 ? 2 : closed;
        surprise = wind > 16;
        gaze = -1;
        look = -1;
    } else if (pose == 2 && s.greeting != 0) {
        int up = tween(0, 100, t, 120, 440) - tween(0, 100, t, 1280, 1720);
        tx = s.greeting == 1 ? 0 : -up / 9;
        ty = s.greeting == 1 ? -up / 28 : up / 16;
        bend = -up / 20;
        closed = t > 490 && t < 1090 ? 2 : 0;
        gaze = 0;
        look = -1;
    } else if (pose == 2 || pose == 5 || pose == 4) {
        int delay = pose == 2 ? 280 : pose == 4 ? 890 : 580;
        int j = t - delay;
        // Squat, two feet leave together, land with the leaf still rising.
        if (j >= 0 && j < 800) {
            ty = tween(0, 2, j, 0, 120) - tween(0, 9, j, 120, 320) + tween(0, 8, j, 320, 555) -
                 tween(0, 1, j, 555, 725);
            bend = tween(0, -3, j, 135, 375) + tween(0, 5, j, 375, 570) - tween(0, 2, j, 570, 770);
            flutter = wave(j, 400, 4) - 2;
            step = ty < 0 ? -1 : 1;
            closed = j < 125 || j > 255 ? 2 : 0;
        }
        surprise = (pose == 4 && t < 1450) || (pose == 5 && t > 570);
        gaze = pose == 2 ? 0 : -2;
        look = pose == 4 && t >= 2100 ? 1 : -1;
    } else if (pose == 3 || pose == 6) {
        int k = pose == 3 ? t : ms % 5980;
        if (k > 390 && k < 1800) {
            closed = 1;
            surprise = 1;
            ty = 1;
            bend = -2;
            flutter = 2;
        }
    } else if (pose == 1 || pose == 8) {
        gaze = beat < 3340 ? -2 : 1;
        look = beat < 3340 ? 1 : -1;
        bend = wave(ms, 1050, 3) - 1;
        flutter = wave(ms, 1050, 2) - 1;
    } else if (beat > 3450 && beat < 4210) {
        look = -2;
        gaze = -2;
        flutter = wave(beat - 3450, 750, 3);
    }
    if (pose == 0) {
        int n = ms % 8400;
        tx = tween(0, -6, n, 6480, 6980) + tween(0, 6, n, 7300, 7800);
        if (tx) { gaze = -2; look = 2; }
    }
    int x = cx + tx, y = base + ty - breath;
    int feet = ty < 0 ? base + ty : base;
    int stance = pose == 9 ? x : cx;
    foot(stance - 8 - step, feet, true);
    foot(stance + 8 + step, feet, false);
    kernel.put(x, y);
    box(x - 2, y - 30, 6, 4, palette[ivory]);
    leaf(x - 1, y - 29, bend + wave(ms + 2070, 2340, 2) - 1, flutter + breath - delayed);
    box(x - 3, y - 27, 7, 1, palette[ivory]);
    int u = x + gaze, v = y - 16 + look;
    dotEye(u - 6, v, closed);
    dotEye(u + 7, v, closed);
    box(u - 12, v + 3, 4, 2, 0xe6a858);
    box(u + 10, v + 3, 4, 2, 0xe6a858);
    px(u - 11, v + 3, palette[gold]);
    px(u + 12, v + 3, palette[gold]);
    if (pose == 2 && s.greeting == 1) {
        int raise = tween(0, 16, t, 185, 525) - tween(0, 16, t, 1260, 1580);
        if (raise) {
            int u = x + 17 - raise / 4, v = y - 10 - raise;
            oval(u, v, 6, 3, palette[edge]);
            oval(u, v, 5, 2, palette[ivory]);
            if (raise >= 14) sparkle(u + 9, v - 4, 2, palette[gold]);
        }
    }
    if (surprise) {
        box(u - 1, v + 2, 3, 3, palette[edge]);
        px(u, v + 4, palette[peach]);
    } else {
        px(u - 1, v + 2, palette[edge]);
        box(u, v + 3, 2, 1, palette[edge]);
        px(u + 2, v + 2, palette[edge]);
    }
}

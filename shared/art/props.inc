static constexpr auto palm = [] {
    Layer<0, 0, 21, 23> a;
    a.p(edge,
        {{1, 11}, {4, 10}, {6, 12}, {4, 5},  {5, 3},   {8, 4},   {8, 2},   {10, 0}, {12, 1}, {13, 4}, {15, 2},
         {17, 3}, {17, 8}, {20, 6}, {21, 8}, {19, 16}, {16, 20}, {15, 23}, {7, 23}, {6, 19}, {0, 14}});
    a.p(shade,
        {{1, 12}, {3, 11},  {7, 14}, {5, 5},  {7, 4},   {10, 10}, {9, 2},   {11, 1}, {12, 9}, {15, 3},
         {16, 4}, {15, 12}, {19, 7}, {20, 9}, {18, 15}, {15, 20}, {14, 22}, {8, 22}, {7, 18}, {1, 14}});
    a.p(light, {{1, 12},
                {3, 11},
                {8, 15},
                {6, 5},
                {7, 5},
                {10, 11},
                {10, 2},
                {11, 2},
                {12, 11},
                {15, 4},
                {16, 4},
                {15, 12},
                {19, 8},
                {19, 11},
                {16, 16},
                {13, 19},
                {9, 19}});
    a.l(8, 14, 12, 14, shade);
    a.l(13, 13, 15, 13, shade);
    a.l(10, 15, 11, 17, shade);
    a.r(10, 2, 1, 3, lemon);
    a.r(6, 5, 1, 2, lemon);
    return a;
}();

static constexpr auto grasp = [] {
    Layer<0, 0, 15, 17> a;
    a.p(edge, {{0, 6}, {4, 2}, {10, 0}, {13, 1}, {13, 4}, {15, 5}, {15, 12}, {10, 16}, {4, 17}, {0, 14}});
    a.p(shade, {{1, 7}, {5, 3}, {10, 1}, {12, 2}, {10, 5}, {14, 6}, {14, 11}, {10, 15}, {5, 16}, {1, 13}});
    a.p(skin, {{1, 8}, {5, 3}, {11, 1}, {12, 2}, {9, 7}, {13, 6}, {13, 11}, {8, 14}, {3, 14}});
    a.p(light, {{3, 6}, {6, 3}, {11, 2}, {7, 6}, {13, 6}, {13, 9}, {5, 11}, {2, 10}});
    a.l(7, 7, 12, 5, toast);
    a.r(8, 9, 6, 1, coral);
    a.r(9, 12, 3, 1, coral);
    a.r(6, 4, 3, 1, lemon);
    return a;
}();

static constexpr auto cup = [] {
    Layer<-13, -11, 29, 23> a;
    a.p(edge, {{-11, -8}, {-8, -11}, {10, -11}, {12, -8}, {10, 8}, {7, 11}, {-7, 11}, {-10, 8}});
    a.r(8, -6, 7, 12, edge);
    a.r(8, -5, 6, 10, ivory);
    a.r(9, -3, 3, 6, navy);
    a.p(putty, {{-10, -8}, {-8, -10}, {9, -10}, {11, -8}, {9, 7}, {6, 10}, {-6, 10}, {-9, 7}});
    a.p(ivory, {{-9, -8}, {10, -8}, {8, 7}, {5, 9}, {-4, 9}, {-7, 6}});
    a.r(-7, -10, 15, 4, white);
    a.r(-7, -9, 15, 2, mahogany);
    a.r(-4, -8, 7, 1, tea);
    a.r(-8, -5, 17, 1, linen);
    a.r(-7, 6, 14, 1, peach);
    a.r(-6, 7, 12, 1, orange);
    a.r(7, -4, 1, 7, white);
    // A tiny sprout printed on the mug.
    a.r(-1, 0, 1, 5, jade);
    a.l(-1, 2, 2, -1, moss);
    a.r(1, -2, 3, 2, moss);
    a.r(-4, -1, 3, 2, sage);
    a.d(-3, 1, moss);
    return a;
}();

inline void steam(int x, int y, int f) {
    for (int i = 0; i < 2; ++i) {
        int t = (f + i * 580) % 1270;
        if (t >= 1130) continue;
        int j = x + 4 + i * 5, k = y - 11 - t / 79;
        for (int v = 0; v < 6 && v < t / 72; ++v)
            box(j + wave(t + v * 76, 620, 3), k - v, 1, 1, t > 850 ? 0xa0afc2 : 0xffeed0);
    }
}
inline void passport(int x, int y) {
    cut(x - 12, y - 16, 24, 32, 3, palette[edge]);
    cut(x - 11, y - 15, 22, 30, 2, palette[fog]);
    cut(x - 11, y - 15, 21, 29, 2, palette[white]);
    box(x - 9, y - 12, 18, 24, palette[edge]);
    box(x - 3, y - 15, 6, 1, palette[denim]);
    box(x - 5, y + 12, 10, 2, palette[putty]);
    box(x - 2, y + 12, 4, 1, palette[pool]);
    px(x + 3, y + 12, palette[orange]);
    box(x + 9, y - 13, 1, 25, palette[sky]);
}

// One silhouette at a time. The fold and camera angle carry the paper's
// orange crease continuously from the plane's nose to the boat's keel.
inline void foldPaper(int x, int y, int t, int phase) {
    constexpr unsigned lit = 0xfff5d9, mid = 0x82b4c3, crease = 0xf9ae64;
    if (t < 1200) {
        for (int i = 0; i < 25; ++i) {
            int h = i * 7 / 24;
            box(x - 12 + i, y - h, 1, h * 2 + 1, mid);
            box(x - 12 + i, y - h, 1, h, lit);
            px(x - 12 + i, y, crease);
            int k = 24 - i;
            if (k > 4 && k < 12) box(x - 12 + i, y + 1, 1, 10 - k / 2, 0xffdb9c);
        }
    } else if (t < 1460) {
        int w = tween(12, 8, t, 1200, 1460);
        for (int i = -w; i <= w; ++i) {
            int h = w - (i < 0 ? -i : i);
            box(x + i, y - h, 1, h * 2 + 1, i < 0 ? lit : mid);
        }
        line(x, y - w, x, y + w, crease);
    } else if (t < 1770) {
        int w = tween(7, 10, t, 1460, 1770);
        for (int i = -w; i <= w; ++i) {
            int a = i < 0 ? -i : i, h = w - a;
            box(x + i, y - h + 2, 1, h + 2, i < 0 ? lit : mid);
            box(x + i, y + 2 - h / 2, 1, h / 2 + 1, crease);
        }
    } else {
        boat(x, y + 4, 10, phase >= 2);
    }
}

// A fold-out map of the same coastline. One red dotted route, no labels
// small enough to turn into noise at the actual panel pitch.
static constexpr auto map = [] {
    Layer<0, 0, 39, 28> a;
    a.p(edge, {{0, 4}, {13, 0}, {26, 5}, {39, 1}, {36, 25}, {23, 28}, {13, 25}, {2, 28}});
    a.p(ivory, {{1, 5}, {13, 1}, {26, 6}, {38, 2}, {35, 24}, {23, 27}, {13, 24}, {3, 27}});
    a.p(putty, {{13, 1}, {26, 6}, {23, 27}, {13, 24}});
    a.p(linen, {{13, 1}, {24, 6}, {22, 26}, {13, 24}});
    a.p(sage, {{1, 5}, {10, 3}, {15, 4}, {17, 8}, {13, 8}, {12, 12}, {6, 12}, {1, 17}});
    a.p(sprout, {{2, 6}, {10, 4}, {9, 7}, {6, 8}, {6, 12}, {2, 14}});
    a.p(pool, {{17, 25}, {20, 20}, {25, 20}, {27, 14}, {32, 14}, {35, 8}, {37, 8}, {35, 23}, {23, 26}});
    a.p(sky, {{26, 22}, {32, 17}, {35, 14}, {35, 23}, {25, 25}});
    a.l(4, 22, 13, 17, beige);
    a.l(13, 17, 21, 17, beige);
    a.l(21, 17, 33, 9, white);
    a.l(25, 6, 23, 25, tan);
    a.l(26, 6, 24, 25, white);
    a.r(9, 17, 2, 1, scarlet);
    a.r(13, 18, 2, 1, scarlet);
    a.r(17, 19, 2, 1, scarlet);
    a.r(20, 17, 2, 1, scarlet);
    a.r(18, 14, 2, 1, scarlet);
    a.r(21, 11, 2, 1, scarlet);
    a.l(26, 8, 30, 12, brick);
    a.l(26, 12, 30, 8, brick);
    a.r(27, 9, 3, 3, flame);
    a.r(27, 22, 3, 1, ice);
    a.r(19, 5, 2, 1, ivory);
    return a;
}();

inline void scarf(int x, int y, int ms) {
    if (bottom <= y + 52 || top >= y + 80) return;
    // Implied wind runs out along the free end, anchored at the collar.
    for (int i = 0; i < 37; ++i) {
        int u = x + 20 - i, v = y + 63 + (wave(ms + 1600 - 34 * i, 1230, 12) - 6) * i / 37;
        int h = 10 + (i > 25 ? 1 : 0) - (i > 31 ? (i - 31) : 0);
        box(u, v, 1, h, palette[edge]);
        if (i == 36) continue;
        box(u, v + 1, 1, h - 2, palette[jade]);
        box(u, v + 1, 1, h - 5, 0x267e8f);
        if (i > 6 && i < 20) box(u, v + 1, 1, 2, 0x70cdb8);
        if (i == 26 || i == 27 || i == 30) box(u, v + 1, 1, h - 2, palette[ivory]);
        px(u, v + 1, palette[neon]);
    }
}

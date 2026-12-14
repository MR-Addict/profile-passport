// Cael's portrait is drawn in head-local coordinates. Cheeks, brows and eye
// glints sit on separate planes from the headphones and the fringe.
static constexpr auto portrait = [] {
    Layer<3, 0, 76, 68> a;
    a.p(edge, {{8, 32},  {6, 28},  {9, 20},  {8, 17},  {13, 18}, {19, 12}, {25, 10}, {23, 6},  {30, 6},
               {32, 7},  {32, 3},  {43, 1},  {51, 3},  {55, 0},  {59, 0},  {56, 5},  {63, 5},  {69, 9},
               {61, 9},  {71, 14}, {74, 20}, {78, 22}, {76, 25}, {73, 26}, {76, 34}, {75, 38}, {72, 36},
               {73, 42}, {70, 49}, {68, 55}, {59, 64}, {51, 67}, {29, 64}, {23, 61}, {21, 65}, {15, 60},
               {14, 56}, {7, 59},  {9, 53},  {3, 53},  {7, 46},  {4, 45},  {5, 38}});
    a.p(night, {{10, 32}, {8, 27},  {10, 22}, {13, 20}, {23, 11}, {30, 10}, {40, 8},  {57, 9},
                {69, 17}, {71, 30}, {47, 54}, {35, 55}, {26, 61}, {22, 58}, {20, 61}, {15, 52},
                {10, 56}, {13, 48}, {6, 51},  {9, 43},  {6, 45},  {8, 35}});
    a.p(denim, {{5, 44}, {7, 36}, {12, 30}, {11, 39}});
    a.l(7, 50, 13, 46, blue);
    a.p(steel, {{9, 56}, {12, 50}, {15, 51}});
    a.p(denim, {{16, 56}, {18, 59}, {22, 61}, {21, 63}});
    a.p(edge, {{64, 41}, {70, 45}, {73, 50}, {72, 56}, {67, 62}, {61, 65}, {51, 67}, {37, 65}, {25, 55}});
    a.p(mahogany, {{22, 38},
                   {34, 20},
                   {62, 18},
                   {69, 35},
                   {69, 45},
                   {72, 50},
                   {71, 55},
                   {66, 61},
                   {60, 64},
                   {51, 66},
                   {37, 63},
                   {25, 55}});
    a.p(coral, {{24, 37},
                {38, 24},
                {61, 21},
                {68, 34},
                {68, 45},
                {71, 50},
                {70, 55},
                {65, 60},
                {58, 64},
                {49, 65},
                {38, 62},
                {26, 53}});
    a.p(skin, {{30, 36},
               {43, 25},
               {63, 28},
               {68, 37},
               {68, 46},
               {70, 50},
               {70, 55},
               {64, 61},
               {56, 64},
               {47, 63},
               {39, 60},
               {32, 54}});
    a.p(light, {{42, 32},
                {62, 31},
                {66, 37},
                {67, 45},
                {70, 51},
                {69, 55},
                {64, 60},
                {57, 63},
                {45, 61},
                {40, 58},
                {36, 52}});
    a.p(shade, {{30, 29},
                {43, 20},
                {67, 28},
                {68, 40},
                {61, 35},
                {61, 39},
                {54, 35},
                {48, 35},
                {41, 43},
                {41, 39},
                {33, 47},
                {34, 51},
                {28, 55}});
    a.p(coral, {{33, 32},
                {63, 22},
                {67, 36},
                {58, 32},
                {57, 35},
                {53, 32},
                {45, 38},
                {45, 34},
                {39, 41},
                {34, 42},
                {29, 48}});
    a.p(lemon, {{64, 37}, {67, 41}, {67, 46}, {70, 50}, {70, 53}, {67, 56}, {65, 54}});
    a.r(68, 48, 2, 4, lemon);
    a.r(40, 56, 4, 1, lemon);
    a.r(50, 61, 7, 1, lemon);
    a.l(33, 50, 33, 55, coral);
    a.l(34, 53, 37, 57, shade);
    return a;
}();

// Light from the monitor falls across the right cheek. Shorter streaks in the
// fringe are cool specular accents, separate from the warmer sky reflection.
inline void monitorLight(int x, int y, int ms) {
    unsigned reflected = wave(ms, 1240, 3) > 1 ? 0xa8e9ec : 0xc0ebe5;
    line(x + 65, y + 38, x + 67, y + 43, 0xffedc2);
    line(x + 67, y + 44, x + 70, y + 50, 0xcbeedc);
    box(x + 69, y + 49, 2, 5, reflected);
    box(x + 67, y + 48, 2, 7, 0xedf0d7);
    line(x + 69, y + 54, x + 64, y + 59, reflected);
    line(x + 67, y + 54, x + 63, y + 58, 0xf2f1d0);
    line(x + 63, y + 60, x + 59, y + 62, 0xd6ead9);
    box(x + 56, y + 62, 4, 1, 0xffefc3);
    box(x + 54, y + 48, 2, 1, 0xfff5d5);
}

static constexpr auto fringe = [] {
    Layer<8, 0, 70, 54> a;
    // Heavy outer lock, parted at the temple.
    a.p(edge, {{18, 30}, {25, 13}, {39, 6},  {55, 7},  {65, 12}, {71, 19}, {73, 29}, {72, 37}, {65, 31},
               {67, 37}, {60, 34}, {55, 30}, {56, 35}, {54, 38}, {51, 33}, {52, 30}, {45, 37}, {41, 39},
               {43, 34}, {36, 41}, {35, 48}, {32, 52}, {30, 46}, {27, 49}, {20, 45}});
    a.p(night, {{15, 26}, {19, 18}, {29, 11}, {26, 7},  {36, 9},  {34, 5},  {41, 3},  {52, 5},  {56, 1},
                {53, 7},  {61, 6},  {65, 8},  {57, 8},  {69, 15}, {72, 21}, {76, 22}, {73, 25}, {71, 24},
                {74, 34}, {68, 29}, {70, 33}, {61, 26}, {64, 34}, {55, 28}, {51, 26}, {52, 29}, {45, 35},
                {48, 28}, {41, 34}, {38, 33}, {32, 43}, {34, 35}, {28, 41}, {23, 39}});
    // Crown and locks get cool reflected light from the desk.
    a.p(navy, {{14, 22}, {24, 14}, {30, 13}, {28, 9},  {36, 11}, {33, 6},  {41, 4},  {49, 6},
               {47, 8},  {56, 9},  {56, 11}, {65, 11}, {61, 13}, {70, 19}, {63, 18}, {70, 24},
               {66, 24}, {68, 28}, {59, 23}, {65, 30}, {55, 25}, {56, 28}, {50, 22}, {50, 26},
               {43, 32}, {45, 25}, {36, 32}, {37, 28}, {26, 37}, {27, 31}, {22, 37}});
    a.p(steel, {{27, 15},
                {34, 11},
                {40, 12},
                {35, 7},
                {40, 6},
                {47, 10},
                {43, 9},
                {52, 11},
                {57, 15},
                {51, 14},
                {54, 18},
                {46, 15},
                {40, 17},
                {46, 16},
                {37, 23},
                {37, 20},
                {32, 23},
                {34, 19},
                {26, 26}});
    a.p(steel, {{55, 12}, {63, 15}, {67, 19}, {62, 17}, {61, 18}});
    a.p(denim, {{32, 12}, {40, 12}, {37, 13}, {40, 13}, {32, 17}});
    a.p(denim, {{43, 13}, {49, 13}, {54, 16}, {47, 15}, {48, 16}, {43, 16}, {45, 14}});
    a.r(36, 12, 4, 1, blue);
    a.r(43, 13, 3, 1, blue);
    a.r(49, 15, 2, 1, blue);
    a.d(54, 16, blue);
    a.p(denim, {{27, 23}, {32, 20}, {28, 26}, {26, 26}});
    a.p(coal, {{41, 12}, {39, 20}, {33, 25}, {37, 20}});
    a.p(coal, {{47, 17}, {45, 23}, {39, 29}, {42, 24}});
    a.p(coal, {{51, 11}, {57, 15}, {64, 24}, {57, 18}});
    a.p(coal, {{59, 13}, {65, 14}, {70, 18}});
    a.p(steel, {{58, 19}, {62, 21}, {66, 26}});
    a.p(navy, {{30, 36}, {34, 34}, {35, 44}, {32, 50}});
    a.l(33, 40, 32, 45, denim);
    a.p(coal, {{39, 27}, {37, 37}, {34, 41}});
    a.p(coal, {{50, 24}, {45, 37}, {48, 29}});
    a.l(55, 32, 54, 35, navy);
    a.l(58, 23, 61, 28, steel);
    // The sun catches the individual spikes, not the whole outline.
    a.l(35, 5, 42, 3, blue);
    a.l(42, 3, 48, 4, blue);
    a.r(44, 3, 4, 1, glow);
    a.r(48, 4, 4, 1, glow);
    a.l(52, 4, 55, 1, glow);
    a.l(57, 6, 62, 6, glow);
    a.r(62, 7, 3, 1, sun);
    a.l(61, 10, 68, 14, glow);
    a.l(68, 14, 72, 20, glow);
    a.l(72, 21, 75, 22, sun);
    a.l(67, 19, 70, 21, tan);
    a.l(71, 24, 74, 34, peach);
    a.l(68, 29, 71, 34, sun);
    a.l(62, 30, 65, 35, tan);
    a.r(58, 11, 3, 1, tan);
    a.d(63, 15, peach);
    a.r(66, 16, 2, 1, tan);
    a.l(42, 8, 45, 9, denim);
    a.l(29, 17, 27, 20, blue);
    a.r(57, 16, 2, 1, denim);
    return a;
}();

static constexpr auto phones = [] {
    Layer<5, 3, 36, 57> a;
    // Bent headband with fabric shadow and a two-part sliding hinge.
    a.p(edge, {{9, 40},
               {10, 26},
               {14, 17},
               {21, 10},
               {30, 6},
               {39, 5},
               {40, 7},
               {36, 10},
               {31, 11},
               {25, 17},
               {21, 25},
               {20, 37}});
    a.p(denim, {{12, 34}, {13, 21}, {20, 13}, {32, 7}, {38, 7}, {30, 11}, {23, 18}, {20, 25}, {19, 34}});
    a.p(putty,
        {{11, 34}, {12, 23}, {17, 14}, {25, 9}, {33, 6}, {38, 6}, {29, 11}, {21, 18}, {17, 26}, {17, 34}});
    a.p(ivory,
        {{12, 30}, {12, 23}, {17, 15}, {24, 10}, {31, 7}, {37, 6}, {27, 11}, {20, 18}, {16, 26}, {15, 30}});
    a.l(15, 20, 18, 15, white);
    a.l(18, 15, 25, 10, white);
    a.l(26, 10, 31, 8, white);
    a.l(14, 22, 13, 25, sky);
    a.r(11, 27, 7, 6, edge);
    a.r(12, 28, 5, 4, blue);
    a.r(13, 28, 2, 4, sky);
    a.r(16, 29, 1, 3, navy);
    // Deep, dark ear cushions behind the warm porcelain shells.
    a.p(edge, {{7, 38},
               {10, 33},
               {16, 30},
               {25, 30},
               {30, 33},
               {33, 39},
               {33, 51},
               {28, 57},
               {24, 59},
               {15, 58},
               {9, 54},
               {6, 48}});
    a.p(navy, {{17, 33}, {24, 32}, {29, 34}, {31, 39}, {31, 50}, {27, 55}, {23, 57}, {18, 56}});
    a.l(28, 34, 30, 38, denim);
    a.r(30, 40, 1, 8, steel);
    a.p(beige, {{7, 40},
                {10, 35},
                {15, 32},
                {22, 32},
                {26, 35},
                {28, 40},
                {28, 49},
                {24, 55},
                {18, 57},
                {12, 55},
                {8, 51}});
    a.p(putty,
        {{7, 39}, {11, 34}, {16, 32}, {22, 32}, {26, 36}, {27, 42}, {24, 51}, {18, 54}, {11, 53}, {8, 50}});
    a.p(ivory,
        {{8, 39}, {11, 34}, {18, 32}, {23, 33}, {26, 37}, {26, 45}, {24, 51}, {18, 54}, {11, 52}, {8, 48}});
    a.l(10, 37, 13, 34, white);
    a.r(14, 33, 7, 1, white);
    a.l(22, 34, 24, 36, white);
    a.r(8, 39, 2, 8, white);
    a.r(9, 48, 1, 2, sky);
    a.l(12, 54, 16, 55, blue);
    a.r(18, 55, 3, 1, sky);
    // Circular driver and its three tiny, uneven audio bars.
    a.p(tan, {{11, 40}, {14, 36}, {20, 36}, {24, 40}, {24, 48}, {20, 52}, {15, 52}, {11, 48}});
    a.p(navy, {{12, 40}, {15, 37}, {20, 37}, {23, 40}, {23, 47}, {20, 51}, {15, 51}, {12, 47}});
    a.r(14, 40, 7, 8, coal);
    a.r(15, 39, 5, 10, coal);
    a.r(15, 43, 1, 3, peach);
    a.r(17, 41, 1, 7, sun);
    a.r(19, 42, 1, 4, orange);
    a.l(14, 39, 17, 38, denim);
    a.l(21, 47, 19, 49, steel);
    a.r(13, 52, 7, 1, linen);
    a.r(15, 52, 4, 1, white);
    a.r(25, 42, 1, 4, white);
    return a;
}();

// The near eye is two pixels wider than the foreshortened one. Iris, catchlight
// and lid all move independently. Blink 0=open, 1=half, 2=closed, 3=smiling.
inline void eye(int x, int y, int width, int gaze, int look, int blink, int effort) {
    auto b = [=](int u, int v, int w, int h, Ink c) { box(x + u, y + v, w, h, palette[c]); };
    if (blink >= 2) {
        int s = blink == 3 ? -1 : 1;
        b(0, 5, 2, 2, coal);
        b(2, 5 + s, width - 4, 2, coal);
        b(width - 2, 5, 2, 2, coal);
        if (blink == 3) b(3, 3, width - 6, 1, mahogany);
        return;
    }
    int h = blink ? 6 : effort ? 8 : 10;
    int v = 10 - h - (look < 0 ? 1 : 0);
    b(0, v + 1, width, h - 3, white);
    b(1, v, width - 2, h - 1, white);
    b(1, v + 1, width - 2, 1, putty);
    int w = width - 3, u = gaze > 0 ? 3 : gaze < 0 ? 1 : 2;
    b(u, v + 1, w, h - 2, umber);
    b(u + 1, v, w - 2, h, umber);
    b(u + 1, v + 1, w - 2, h - 2, tea);
    b(u + 1, v + 1, w - 2, h - 4, edge);
    b(u + 1, v + h - 3, w - 2, 2, honey);
    b(u + 1, v + h - 3, 2, 1, mango);
    b(u + w - 2, v + h - 4, 1, 1, honey);
    b(u, v + h - 2, 1, 1, shade);
    b(u + 2, v + h - 1, w - 3, 1, mahogany);
    b(0, v, width - 1, 1, mahogany);
    b(2, v - 1, width - 4, 2, edge);
    b(-1, v + 1, 2, 2, coal);
    b(0, v, 3, 1, coal);
    b(-1, v, 1, 1, mahogany);
    b(width - 2, v, 2, 2, coal);
    b(u + 1, v + 1, 2, 2, white);
    if (h >= 8) b(u + w - 2, v + 4, 1, 1, white);
    if (effort && !blink) {
        b(u + 1, v + 1, 2, 1, neon);
        b(u + w - 2, v + 3, 1, 1, ice);
    }
}
inline void features(int x, int y, int gaze, int look, int blink, int expression) {
    bool busy = expression == 1;
    int dx = gaze < 0 ? -2 : gaze > 0 ? 1 : 0;
    x += dx;
    y += look;
    int h = busy ? 1 : 0;
    line(x + 37, y + 37 - h, x + 41, y + 35, palette[mahogany]);
    line(x + 41, y + 35, x + 46, y + 36 + h, palette[mahogany]);
    box(x + 39, y + 36, 5, 1, palette[umber]);
    line(x + 58, y + 36 + h, x + 63, y + 35, palette[mahogany]);
    box(x + 62, y + 35, 3, 1, palette[umber]);
    eye(x + 38, y + 40, 11, gaze, look, blink, busy);
    eye(x + 59, y + 40, 8, gaze, look, blink, busy);
    box(x + 35, y + 51, 7, 2, palette[cheek]);
    box(x + 37, y + 50, 4, 1, palette[shade]);
    box(x + 62, y + 51, 5, 2, palette[cheek]);
    for (int i = 0; i < 3; ++i) {
        px(x + 36 + i * 2, y + 52, palette[coral]);
        px(x + 37 + i * 2, y + 51, palette[coral]);
    }
    box(x + 54, y + 49, 2, 1, palette[shade]);
    px(x + 55, y + 50, palette[coral]);
    if (expression == 2) { // greeting
        box(x + 49, y + 55, 9, 2, palette[mahogany]);
        box(x + 50, y + 57, 7, 2, palette[mahogany]);
        box(x + 51, y + 55, 6, 1, palette[white]);
        box(x + 52, y + 57, 4, 2, palette[cheek]);
        box(x + 53, y + 58, 2, 1, palette[coral]);
    } else if (expression == 3 || expression == 4) {
        int ht = expression == 3 ? 5 : 3;
        box(x + 51, y + 55, 5, ht, palette[mahogany]);
        box(x + 52, y + 54, 3, ht + 2, palette[mahogany]);
        box(x + 52, y + 54 + ht, 3, 1, palette[cheek]);
    } else if (busy) {
        box(x + 51, y + 56, 5, 1, palette[toast]);
        box(x + 54, y + 56, 3, 1, palette[mahogany]);
    } else {
        box(x + 49, y + 56, 6, 1, palette[mahogany]);
        px(x + 48, y + 55, palette[mahogany]);
        px(x + 55, y + 55, palette[mahogany]);
        px(x + 56, y + 55, palette[mahogany]);
        box(x + 51, y + 57, 3, 1, palette[shade]);
    }
}

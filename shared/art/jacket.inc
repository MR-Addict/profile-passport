// A padded rescue-orange shell, fleece-lined collar and a webbing zip.
static constexpr auto jacket = [] {
    Layer<8, 51, 58, 48> a;
    a.p(edge, {{17, 71},
               {9, 67},
               {9, 62},
               {16, 54},
               {25, 52},
               {48, 55},
               {60, 58},
               {64, 70},
               {61, 74},
               {64, 82},
               {64, 98},
               {15, 98}});
    a.p(maroon, {{10, 66},
                 {11, 62},
                 {20, 54},
                 {40, 57},
                 {58, 59},
                 {63, 68},
                 {59, 74},
                 {62, 82},
                 {62, 97},
                 {16, 97},
                 {21, 71}});
    a.p(brick, {{10, 65}, {13, 59}, {21, 54}, {37, 54}, {32, 68}, {15, 69}});
    a.p(orange, {{11, 64}, {15, 59}, {21, 55}, {26, 56}, {20, 61}, {18, 66}, {14, 67}});
    a.l(12, 64, 15, 60, sun);
    a.l(15, 60, 21, 56, gold);
    a.p(scarlet, {{23, 65}, {34, 64}, {43, 72}, {47, 92}, {45, 97}, {18, 97}});
    a.p(flame, {{27, 66}, {33, 65}, {45, 73}, {48, 84}, {46, 96}, {34, 96}, {36, 87}, {32, 80}});
    a.p(orange, {{31, 67}, {46, 74}, {48, 79}, {40, 78}, {44, 81}, {39, 80}});
    a.p(brick, {{31, 71}, {38, 78}, {44, 80}, {33, 78}, {39, 83}, {34, 85}});
    a.p(orange, {{52, 77}, {58, 68}, {62, 78}, {62, 94}, {56, 89}, {53, 96}});
    a.p(flame, {{55, 75}, {58, 72}, {60, 78}, {56, 80}, {58, 86}, {53, 88}});
    a.l(58, 74, 61, 81, glow);
    a.r(61, 81, 1, 8, sun);
    a.p(coal, {{26, 60}, {56, 59}, {55, 73}, {53, 77}, {54, 98}, {47, 98}, {46, 76}, {36, 70}});
    a.p(steel, {{32, 64}, {50, 69}, {56, 66}, {53, 72}, {49, 75}, {39, 70}});
    a.p(putty, {{35, 63}, {54, 66}, {50, 71}, {47, 70}});
    a.p(navy, {{17, 61}, {21, 59}, {32, 62}, {46, 69}, {47, 73}, {38, 70}, {32, 71}, {25, 66}});
    a.p(flame, {{16, 62}, {22, 61}, {36, 67}, {44, 73}, {43, 76}, {33, 71}, {25, 69}});
    a.p(orange, {{22, 63}, {31, 66}, {41, 71}, {42, 74}, {34, 70}, {26, 67}});
    a.l(21, 62, 31, 66, peach);
    a.l(31, 66, 40, 71, sun);
    a.p(maroon, {{21, 69}, {32, 69}, {38, 73}, {31, 72}});
    a.p(scarlet, {{53, 70}, {55, 65}, {61, 62}, {62, 68}, {54, 76}});
    a.l(53, 75, 61, 66, gold);
    a.l(54, 76, 60, 71, peach);
    a.r(50, 76, 1, 21, denim);
    a.r(48, 77, 1, 20, steel);
    for (int i = 0; i < 9; i++)
        a.d(51, 78 + i * 2, putty);
    a.r(49, 75, 4, 4, edge);
    a.r(50, 76, 2, 2, sky);
    a.r(50, 78, 2, 6, linen);
    a.r(50, 81, 2, 2, glow);
    a.r(39, 71, 4, 3, maroon);
    a.r(40, 72, 2, 1, linen);
    a.l(40, 73, 37, 87, coal);
    a.l(41, 74, 38, 87, navy);
    a.r(37, 85, 2, 3, sky);
    a.l(56, 73, 57, 83, navy);
    a.r(56, 82, 2, 4, coal);
    a.r(56, 84, 2, 2, sky);
    a.r(39, 87, 6, 4, maroon);
    a.r(40, 88, 4, 1, putty);
    a.r(41, 89, 3, 1, ivory);
    a.r(21, 93, 2, 3, scarlet);
    return a;
}();

static constexpr auto shoulder = [] {
    Layer<9, 65, 29, 33> a;
    a.p(edge,
        {{9, 88}, {11, 76}, {16, 69}, {21, 66}, {28, 66}, {34, 70}, {36, 77}, {35, 85}, {37, 97}, {13, 97}});
    a.p(brick,
        {{10, 88}, {12, 76}, {18, 69}, {22, 67}, {28, 67}, {33, 70}, {35, 78}, {33, 84}, {34, 96}, {14, 96}});
    a.p(flame, {{12, 82}, {13, 76}, {18, 69}, {27, 67}, {33, 71}, {34, 76}, {30, 84}, {20, 90}, {11, 88}});
    a.p(orange, {{12, 81}, {14, 74}, {19, 69}, {27, 68}, {32, 71}, {21, 72}, {20, 76}, {16, 76}});
    a.l(15, 73, 20, 69, sun);
    a.r(20, 69, 6, 1, sun);
    a.r(21, 69, 3, 1, glow);
    a.l(11, 82, 12, 78, peach);
    a.l(32, 72, 34, 77, peach);
    a.p(scarlet, {{32, 73}, {33, 80}, {25, 87}, {20, 85}, {28, 82}});
    a.p(maroon, {{14, 86}, {20, 88}, {25, 86}, {23, 89}, {28, 90}, {21, 92}});
    a.l(12, 86, 17, 88, orange);
    return a;
}();

// C embroidered in 7x7, under a single reflective tab.
static constexpr auto patch = [] {
    Layer<0, 0, 14, 14> a;
    a.p(maroon, {{1, 3}, {4, 0}, {11, 0}, {14, 3}, {14, 10}, {11, 14}, {3, 14}, {0, 11}});
    a.r(2, 2, 10, 10, coal);
    a.r(1, 4, 12, 6, night);
    a.r(4, 1, 6, 12, night);
    a.r(4, 2, 6, 1, denim);
    a.r(4, 11, 6, 1, steel);
    a.r(5, 3, 5, 2, ivory);
    a.r(4, 4, 2, 6, ivory);
    a.r(3, 5, 1, 4, ivory);
    a.r(5, 9, 5, 2, ivory);
    a.r(9, 4, 2, 1, ivory);
    a.r(9, 9, 2, 1, ivory);
    a.r(9, 6, 2, 2, orange);
    return a;
}();

// Extrude a padded sleeve along the elbow-wrist axis. Only a small viewport
// of 20 rows is needed, regardless of the length or direction of the sleeve.
inline void sleeve(int x, int y, int ex, int ey, int phase, bool far) {
    if ((y - 8 >= bottom && ey - 8 >= bottom) || (y + 8 < top && ey + 8 < top)) return;
    constexpr int reach[9] = {8, 8, 8, 7, 7, 6, 5, 4, 2};
    for (int start = top; start < bottom; start += 20) {
        int n = bottom - start > 20 ? 20 : bottom - start;
        int l[20], r[20], u = x, v = y;
        for (int i = 0; i < n; ++i) {
            l[i] = 500;
            r[i] = -500;
        }
        int dx = u < ex ? ex - u : u - ex, dy = v < ey ? ey - v : v - ey, sx = u < ex ? 1 : -1,
            sy = v < ey ? 1 : -1, err = dx - dy;
        for (;;) {
            int lo = v - start - 8, hi = v - start + 8;
            for (int i = lo > 0 ? lo : 0; i <= hi && i < n; ++i) {
                int d = start + i - v, offset = reach[d < 0 ? -d : d];
                if (u - offset < l[i]) l[i] = u - offset;
                if (u + offset > r[i]) r[i] = u + offset;
            }
            if (u == ex && v == ey) break;
            int e = err * 2;
            if (e > -dy) {
                err -= dy;
                u += sx;
            }
            if (e < dx) {
                err += dx;
                v += sy;
            }
        }
        int low = (y > ey ? y : ey) + 8, high = (y < ey ? y : ey) - 8;
        for (int i = 0; i < n; ++i) {
            int z = start + i, w = r[i] - l[i] + 1;
            if (w <= 0) continue;
            box(l[i], z, w, 1, palette[edge]);
            if (z == low || z == high || w < 3) continue;
            box(l[i] + 1, z, w - 2, 1, palette[z > low - 4 ? maroon : brick]);
            if (z >= low - 3 || w < 6) continue;
            box(l[i] + 3, z, w - 5, 1, palette[far ? scarlet : flame]);
            if (z + 4 <= low && w >= 9) box(l[i] + w / 2, z, w / 2 - 1, 1, palette[far ? flame : orange]);
            if (z <= high + 3)
                box(l[i] + 2, z, w - 4, 1, pigment(z == high + 1 ? glow : peach, phase));
            else if (z < low - 5)
                px(r[i] - 1, z, palette[sun]);
        }
    }
}
static constexpr auto cuff = [] {
    Layer<0, 0, 14, 16> a;
    a.p(edge, {{0, 3}, {8, 0}, {12, 2}, {14, 12}, {11, 15}, {4, 16}, {1, 13}});
    a.p(navy, {{1, 4}, {9, 1}, {11, 3}, {13, 12}, {10, 14}, {4, 15}});
    a.l(3, 4, 5, 13, coal);
    a.l(6, 4, 8, 13, coal);
    a.l(8, 3, 10, 12, blue);
    a.l(2, 3, 8, 1, fog);
    a.r(5, 3, 3, 2, sky);
    a.r(4, 7, 3, 2, orange);
    return a;
}();
// Three visible fingers in the typing pose. Keys are on the desk layer below.
static constexpr auto fingers = [] {
    Layer<0, 0, 19, 13> a;
    a.p(edge,
        {{0, 3}, {6, 0}, {13, 1}, {18, 5}, {19, 9}, {16, 11}, {13, 10}, {11, 12}, {7, 11}, {4, 12}, {1, 10}});
    a.p(shade, {{1, 4}, {6, 1}, {12, 2}, {17, 5}, {18, 9}, {15, 9}, {12, 8}, {10, 11}, {6, 10}, {2, 11}});
    a.p(skin, {{1, 4}, {6, 1}, {12, 2}, {17, 5}, {17, 8}, {13, 7}, {10, 10}, {6, 8}, {2, 9}});
    a.p(light, {{2, 4}, {6, 1}, {12, 2}, {16, 5}, {11, 4}, {7, 6}});
    a.l(11, 5, 14, 9, toast);
    a.l(7, 6, 9, 10, coral);
    a.r(4, 3, 4, 1, lemon);
    a.r(14, 5, 2, 1, lemon);
    a.r(9, 5, 2, 1, light);
    return a;
}();

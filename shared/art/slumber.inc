// Off-duty poses. Use the same earpiece as the day portrait, but rotate its
// folding headband in depth as the near hand lifts it free of the hair.
static constexpr auto liftedCup = [] {
    Layer<-12, -17, 28, 33> a;
    for (int v = -17; v <= 15; ++v)
        for (int u = -12; u <= 15; ++u)
            a.d(u, v, Ink(phones.data[v + 41][u + 12]));
    return a;
}();
static constexpr auto temple = [] {
    Layer<4, 9, 31, 49> a;
    a.p(navy, {{8, 30}, {13, 19}, {27, 10}, {21, 23}, {27, 21}, {19, 32}, {22, 31}, {19, 38}, {9, 40}});
    a.p(steel, {{10, 28}, {13, 21}, {21, 15}, {16, 23}, {19, 22}, {12, 35}, {13, 27}});
    a.l(12, 24, 14, 21, blue);
    a.l(16, 20, 19, 17, denim);
    a.l(11, 36, 8, 41, steel);
    a.p(navy, {{8, 47}, {15, 41}, {18, 45}, {16, 51}, {12, 53}, {14, 47}});
    a.p(mahogany, {{32, 45}, {26, 40}, {21, 41}, {20, 45}, {23, 52}, {28, 55}, {33, 54}});
    a.p(shade, {{31, 46}, {26, 41}, {22, 42}, {21, 45}, {24, 51}, {29, 54}, {32, 53}});
    a.p(skin, {{30, 46}, {25, 42}, {22, 43}, {22, 46}, {24, 49}, {27, 51}});
    a.r(23, 45, 4, 1, coral);
    a.l(27, 45, 29, 49, toast);
    a.l(26, 50, 28, 48, coral);
    a.r(26, 52, 2, 1, light);
    return a;
}();

inline void headband(int x, int y, int p) {
    if (bottom <= y - 44 || top >= y + 15) return;
    // The far pad turns edge-on as the headset is folded and set down.
    int span = tween(47, -17, p, 253, 400);
    int high = tween(37, 29, p, 281, 480);
    int farX = x + span, farY = y + tween(-1, 3, p, 344, 456);
    int pivot = x + span / 2 - 3;
    for (int pass = 0; pass < 3; ++pass) {
        int r = 3 - pass;
        unsigned color = palette[pass == 0 ? edge : pass == 1 ? beige : ivory];
        for (int i = 0; i <= 30; ++i) {
            // Pairs of quadratic arcs meet with a horizontal tangent at the crown.
            int t = 30 - i;
            int v = y - high + (high - 12) * t * t / 900;
            if (v + r < top || v - r >= bottom) continue;
            int left = x - 3 + (pivot - x + 3) * i * i / 900;
            int right = farX + 2 + (pivot - farX - 2) * i * i / 900;
            box(left - r, v - r, r * 2 + 1, r * 2 + 1, color);
            box(right - r, v - r, r * 2 + 1, r * 2 + 1, color);
        }
    }
    cut(farX - 9, farY - 13, 19, 25, 5, palette[edge]);
    cut(farX - 8, farY - 12, 16, 23, 5, palette[putty]);
    cut(farX - 6, farY - 11, 15, 21, 4, palette[navy]);
    cut(farX - 3, farY - 8, 9, 15, 3, palette[edge]);
    box(farX - 8, farY - 6, 1, 11, palette[ivory]);
}

inline void restCael(int x, int y, int ms, int pose, int phase, int p, bool waking) {
    if (top > y + 111 || bottom <= y - 24) return;
    // The eyes move first. The wrists leave the keyboard a little later.
    Blocking a = direct(ms, pose, 0);
    int hx = x + tween(a.faceX, 0, p, 5, 138) + tween(0, 6, p, 305, 480) + tween(0, 6, p, 562, 758);
    int hy = y + tween(a.faceY, 0, p, 15, 130) + tween(0, 4, p, 206, 344) - tween(0, 3, p, 344, 505) +
             tween(0, 22, p, 515, 749);
    int earX = x + 17 - tween(0, 9, p, 188, 259) - tween(0, 15, p, 236, 340) + tween(0, 8, p, 380, 530);
    int earY = y + 44 - tween(0, 24, p, 206, 328) + tween(0, 68, p, 342, 522);
    int rx = x + tween(a.rightX, 68, p, 20, 150) + tween(0, 9, p, 150, 245) - tween(0, 12, p, 341, 545);
    int ry = y + tween(a.rightY, 88, p, 20, 115) - tween(0, 35, p, 115, 238) + tween(0, 34, p, 264, 490);
    int lx = tween(x + a.leftX, earX - 3, p, 40, 186);
    int ly = tween(y + a.leftY, earY + 13, p, 40, 186);
    lx = tween(lx, x + 64, p, 520, 713);
    ly = tween(ly, y + 91, p, 520, 688) - tween(0, 13, p, 470, 560) + tween(0, 13, p, 560, 700);
    int elbowX = x + 18 - tween(0, 21, p, 105, 331) + tween(0, 21, p, 331, 490);
    int elbowY = y + 89 - tween(0, 29, p, 82, 300) + tween(0, 29, p, 350, 535);
    if (pose == 7) scarf(x, y, ms);
    arm(x + 54, y + 76, rx - 1, y + 83, rx - 3, ry, phase, true);
    cuff.put(rx - 7, ry - 7, phase);
    if (p < 125 || p > 345)
        fingers.put(rx + 2, ry - 5, phase);
    else
        grasp.put(rx - 9, ry - 14, phase, true);
    jacket.put(x, y, phase);
    if (pose == 6) {
        int u = x + tween(a.propX, 99, p, 0, 153), v = y + tween(a.propY, 86, p, 0, 142);
        cup.put(u, v, phase);
    }
    if (pose == 7 && p < 228) {
        int v = y + tween(a.propY, 87, p, 5, 120);
        // Close the folded map along the original creases before tucking it away.
        int spread = tween(39, 2, p, 52, 228);
        for (int row = 0; row < 28; ++row) {
            if (v - 16 + row < top || v - 16 + row >= bottom) continue;
            for (int i = 0; i < spread; ++i) {
                int c = map.data[row][i * 39 / spread];
                if (c) px(x + 60 + i - spread / 2, v - 16 + row, pigment(c, phase));
            }
        }
    }
    if (p > 196) headband(earX, earY, p);
    portrait.put(hx, hy, phase);
    if (p > 185) temple.put(hx, hy, phase);
    int lid = p < 60 ? a.lid : p < 205 ? 0 : p < 260 ? 1 : p < 362 ? 2 : p < 439 ? 0 : p < 503 ? 1 : 2;
    if (waking && p > 489 && p < 598) lid = 1;
    int look = p < 115 ? a.look : p < 270 ? -1 : p < 500 ? 1 : 2;
    int expression = p < 85 ? a.expression : p > 398 && p < 570 ? 3 : 0;
    features(hx, hy, p < 50 ? a.gaze : p < 550 ? -1 : 0, look, lid, expression);
    fringe.put(hx, hy, phase);
    if (p <= 196)
        phones.put(hx, hy, phase);
    else
        liftedCup.put(earX, earY, phase);
    // The patch follows the upper sleeve. The hand stays attached to its cuff.
    if (p < 100 || p >= 495)
        shoulder.put(x, y, phase);
    else
        sleeve(x + 22, y + 74, elbowX, elbowY, phase, false);
    sleeve(elbowX, elbowY, lx - 3, ly, phase, false);
    patch.put(x + 15 + (elbowX - x - 18) / 2, y + 72 + (elbowY - y - 89) / 2, phase);
    cuff.put(lx - 7, ly - 7, phase);
    if (p < 102 || p >= 598) {
        fingers.put(lx + 2, ly - 4, phase);
        line(lx - 13, ly - 5, lx - 9, ly - 2, palette[scarlet]);
        line(lx - 11, ly + 4, lx - 8, ly + 1, palette[brick]);
        if (p > 640) {
            line(x + 23, y + 94, x + 29, y + 91, palette[scarlet]);
            line(x + 25, y + 95, x + 31, y + 92, palette[peach]);
            line(x + 41, y + 85, x + 49, y + 90, palette[scarlet]);
            line(x + 43, y + 85, x + 48, y + 88, palette[peach]);
        }
    } else
        grasp.put(lx - 7, ly - 17, phase);
}

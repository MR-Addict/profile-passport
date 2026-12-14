static void batteryJar(int x, int y, int charge, int ms) {
    if (bottom <= y - 37 || top >= y + 2) return;
    Color tint = charge < 0 ? 0x638392 : charge < 20 ? 0xff8749 : 0x66ffcb;
    cut(x - 11, y - 37, 23, 39, 4, ink);
    cut(x - 9, y - 32, 19, 28, 2, 0x536a7c);
    cut(x - 8, y - 31, 17, 25, 2, 0x15313f);
    if (charge >= 0) {
        int n = 23 * charge / 100;
        box(x - 7, y - 6 - n, 15, n, mix(tint, ink, 75));
        box(x - 7, y - 7 - n, 15, 2, tint);
        box(x - 6, y - 6 - n, 5, n, mix(tint, ink, 36));
        box(x + 5, y - 6 - n, 2, n, mix(tint, ink, 128));
        for (int i = 0; n && i < 3; i++)
            px(x - 4 + i * 3, y - 7 - ((ms / 135 + i * 8) % n), cream);
    } else
        label(x - 2, y - 21, "-", pale);
    box(x - 7, y - 29, 2, 8, 0xd1f5ec);
    box(x + 7, y - 23, 1, 14, 0x8faabc);
    for (int yy : {y - 36, y - 5}) {
        cut(x - 10, yy, 21, 6, 1, ink);
        box(x - 8, yy + 1, 17, 3, 0x59657b);
        box(x - 7, yy + 1, 5, 2, 0x9daeb8);
        box(x + 3, yy + 1, 4, 2, 0x343849);
        px(x + 6, yy + 2, tint);
    }
}
static void monitor(int x, int y, int w, int h, int ms, bool work, int sleep = 0) {
    if (bottom <= y - 1 || top > y + h + 12) return;
    // Perspective: left edge faces the viewer and is slightly taller.
    box(x + w / 2 - 4, y + h - 2, 9, 13, ink);
    box(x + w / 2 - 3, y + h, 4, 9, 0x5c5361);
    cut(x + 4, y + h + 8, w - 7, 4, 2, ink);
    box(x + 7, y + h + 8, w - 14, 1, 0x988188);
    for (int i = 0; i < w; i++) {
        int d = i * 5 / w;
        box(x + i, y + d, 1, h - d * 2, ink);
        box(x + i, y + d + 1, 1, 2, 0x6a6472);
        if (i > 2 && i < w - 5) box(x + i, y + d + 4, 1, h - d * 2 - 7, work ? 0x0a3447 : 0x172432);
    }
    box(x + w - 4, y + 6, 2, h - 12, 0x49435a);
    box(x + 6, y + 7, 2, 1, coral);
    box(x + 9, y + 7, 2, 1, 0xffc478);
    box(x + 12, y + 7, 2, 1, mint);
    for (int j = 0; j < (h - 18) / 3; j++) {
        int k = (j + ms / 360) % 9;
        int start = 5 + (k % 3) * 2;
        box(x + start, y + 11 + j * 3, 4, 1, work ? (k % 3 == 1 ? coral : mint) : 0x395462);
        box(x + start + 6, y + 11 + j * 3, 2 + (k * 9) % (w - 20), 1,
            work ? (k % 3 == 2 ? 0x8bbaff : cream) : 0x496878);
    }
    if (work && ms % 800 < 500) box(x + 5, y + h - 9, 4, 2, mint);
    px(x + w - 8, y + h - 7, work ? mint : coral);
    if (sleep <= 130 || top >= y + h || bottom <= y) return;
    // The raster folds into a luminous horizontal thread, then a single dot.
    int cy = y + h / 2, half = actor::tween(h / 2, 0, sleep, 130, 275);
    for (int i = 3; i < w - 5; ++i) {
        int inset = i * 5 / w + 4;
        int band = std::min(h / 2 - inset, half);
        box(x + i, y + inset, 1, cy - band - y - inset, 0x0d1928);
        box(x + i, cy + band, 1, y + h - inset - cy - band + 1, 0x0d1928);
    }
    int beam = actor::tween(w - 10, 0, sleep, 260, 342);
    if (beam && half < 4) box(x + (w - beam) / 2 - 1, cy, beam, 1, 0xa3f9ff);
    if (!beam) {
        line(x + 8, y + 12, x + 16, y + 8, 0x1b2d3f);
        line(x + 9, y + 14, x + 15, y + 11, 0x152437);
        px(x + w - 8, y + h - 7, 0xc87944);
    }
}
static void lamp(int x, int y, bool amber, int sleep = 0) {
    if (top > y + 6 || bottom <= y - 65) return;
    for (int i = -2; i <= 2; i++) {
        Color c = i == 1 ? 0xf1b571 : i == 0 ? 0x9e5050 : ink;
        line(x + i, y, x + i - 8, y - 39, c);
        line(x + i - 8, y - 39, x + i + 7, y - 60, c);
    }
    for (int i = 0; i < 3; i++) {
        int a = x + (i == 0 ? -8 : i == 1 ? 0 : 7), b = y - (i == 0 ? 39 : i == 1 ? 0 : 60);
        oval(a, b, 4, 4, ink);
        oval(a, b, 2, 2, 0xca7650);
        px(a, b, cream);
    }
    cut(x - 10, y - 2, 21, 6, 2, ink);
    box(x - 8, y - 2, 17, 2, 0xe25e3e);
    int a = x + 11, b = y - 59;
    for (int j = 0; j < 12; j++) {
        int w = 4 + j * 2 / 3;
        box(a - w, b + j, 2 * w, 1, ink);
        if (j > 0 && j < 10) {
            box(a - w + 1, b + j, 2 * w - 2, 1, j <= 6 ? 0xdf4837 : 0xac3641);
            box(a - w + 3, b + j, 5, 1, coral);
        }
    }
    int dim = actor::tween(0, 256, sleep, 580, 705);
    box(a - 9, b + 10, 18, 2, mix(amber ? 0xffad35 : 0xffe489, 0x492436, dim));
    oval(a, b + 12, 4, 2, mix(amber ? 0xffc55e : 0xfff7d2, 0x3c4355, dim));
    if (dim < 160)
        for (int j = -1; j <= 1; j++)
            line(a + j * 6, b + 16, a + j * 8, b + 19 - dim / 50, amber ? coral : 0xffd971);
}
static void deck(int fold, bool working, int ms, int deployed, int recoil, int parallel) {
    if (top >= 191 || bottom <= 141) return;
    // Half-lap timber carried by a pair of cantilevered rails.
    int inset = fold * 71 / 100 + (100 - deployed) / 12;
    int x = 8 + inset - recoil, w = 224 - inset * 2;
    cut(x + 11, 164, w - 22, 22, 5, 0x111724);
    cut(x + 20, 170, w - 40, 17, 3, 0x382639);
    for (int i = 0; i < 2; i++) {
        int a = x + 15 + i * (w - 40);
        box(a, 173, 12, 17, ink);
        box(a + 2, 175, 8, 11, 0x734045);
        box(a + 2, 178, 8, 3, 0xf08951);
        box(a + 5, 182, 5, 5, 0x492a3b);
    }
    cut(x, 164, w, 14, 2, 0x171222);
    box(x + 2, 166, w - 4, 9, 0x914541);
    box(x + 3, 167, w - 6, 4, 0xc46c41);
    box(x + 5, 174, w - 10, 1, 0x673346);
    for (int j = 0; j < 25; j++) {
        int a = 18 - j * 18 / 25;
        box(x + a, 142 + j, w - 2 * a, 1,
            j == 0       ? ink
            : j % 6 == 1 ? 0x8d4b45
            : j % 6 == 2 ? 0xec9a58
            : j < 13     ? 0xb56b52
                         : 0xd68553);
    }
    box(x + 1, 166, w - 2, 2, 0xffc372);
    for (int j = 0; j < 9; j++) {
        int a = hash32(j + 45) % (w - 19);
        box(x + 6 + a, 171 + j % 3, 7, 1, 0xa5533e);
    }
    for (int i = 0; i < 4; i++) {
        int a = x + 7 + i * (w - 17) / 3;
        box(a, 170, 3, 3, 0x603246);
        px(a, 170, cream);
    }
    if (fold < 30) {
        cut(81, 152, 69, 13, 2, ink);
        box(84, 153, 63, 10, 0x585970);
        for (int j = 0; j < 3; j++)
            for (int k = 0; k < 12; k++) {
                int tx = 85 + k * 5 + (2 - j), ty = 153 + j * 3 + (working && (ms / 90) % 12 == k ? 1 : 0);
                Color key = (k == 11 || k == 0) ? coral : 0xffe0ad;
                if (parallel && (ms / 80 + 12 - k + j) % 12 < 3) key = 0x77ffe3;
                box(tx - recoil, ty, 4, 2, key);
            }
        box(101, 159, 22, 2, 0xacbfc7);
        box(169, 158, 4, 2, 0x6a3b42);
        line(164, 157, 185, 162, 0x3f313f);
        line(166, 157, 174, 159, cream);
        box(182, 160, 10, 4, 0x282c40);
        box(182, 160, 8, 2, 0xc8543e);
    }
}
static void collection(int y) {
    if (top >= y + 6 || bottom <= y - 24) return;
    // Short shelf, dog-eared books and the brass tabletop globe.
    cut(12, y, 54, 6, 1, ink);
    box(14, y + 1, 50, 2, 0xeb925c);
    box(16, y + 3, 46, 2, 0x812f35);
    const Color books[] = {0xa33741, 0x307776, 0xdb7838, 0x394565};
    for (int i = 0; i < 4; i++) {
        int h = 13 + i % 3 * 3, x = 15 + i * 5;
        box(x, y - h, 6, h, ink);
        box(x + 1, y - h + 1, 4, h - 1, books[i]);
        box(x + 1, y - h + 3, 3, 1, cream);
    }
    oval(49, y - 12, 11, 11, ink);
    oval(49, y - 12, 10, 10, 0xffcc74);
    oval(49, y - 12, 9, 9, ink);
    oval(49, y - 12, 7, 7, 0x376f86);
    oval(47, y - 15, 4, 2, mint);
    oval(52, y - 9, 2, 4, 0x68af87);
    line(41, y - 4, 57, y - 20, 0xe4ba75);
    box(43, y - 2, 13, 2, 0xe8ab63);
}
static void pack(int x, int y) {
    if (top >= y + 2 || bottom <= y - 33) return;
    cut(x - 10, y - 33, 21, 9, 3, ink);
    box(x - 7, y - 30, 15, 5, 0xee9651);
    cut(x - 23, y - 27, 47, 29, 4, ink);
    cut(x - 21, y - 25, 43, 25, 3, 0x9a443e);
    box(x - 20, y - 24, 41, 4, 0xf99942);
    box(x - 21, y - 18, 43, 2, 0x47263b);
    for (int i : {-15, 13}) {
        box(x + i, y - 25, 4, 25, 0x553339);
        box(x + i, y - 19, 4, 4, cream);
    }
    label(x - 10, y - 14, "CAEL", cream);
}

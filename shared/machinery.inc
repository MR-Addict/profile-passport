// All linkage positions are in the badge's 240 x 220 scene. Only the hinges move:
// shafts end at their pivot centres, the short copper sleeve slides on the piston.
namespace rig {
using actor::tween;
constexpr Color edge = 0x101727, gun = 0x304159, alloy = 0x71869a, shine = 0xbcd2d7,
                rust = 0x8f382a, amber = 0xffaf45, aqua = 0x6affe0;
static bool economy() {
    return (s.power >= 0 && s.power <= 12) || screen.phase == Dim;
}
static void hinge(int x, int y, Color tint) {
    if (bottom <= y - 6 || top > y + 6) return;
    cut(x - 6, y - 6, 13, 13, 4, edge);
    cut(x - 5, y - 5, 11, 11, 3, alloy);
    box(x - 2, y - 5, 5, 1, shine);
    cut(x - 4, y - 3, 9, 8, 2, gun);
    cut(x - 3, y - 3, 7, 7, 2, edge);
    cut(x - 2, y - 2, 5, 5, 1, tint);
    box(x - 1, y - 2, 3, 1, cream);
    box(x - 1, y, 3, 1, rust);
}
static void piston(int x, int y, int u, int v, Color tint) {
    if (bottom <= std::min(y, v) - 5 || top > std::max(y, v) + 5) return;
    bool tall = mag(y - v) > mag(x - u);
    int dx = tall ? 1 : 0, dy = tall ? 0 : 1;
    int a = x + (u - x) * 3 / 5, b = y + (v - y) * 3 / 5;
    constexpr Color shaft[] = {edge, shine, alloy, gun, edge};
    for (int i = -2; i <= 2; ++i)
        line(a + i * dx, b + i * dy, u + i * dx, v + i * dy, shaft[i + 2]);
    Color shell[] = {edge, shine, tint, tint, tint, rust, gun, edge};
    for (int i = -4; i < 4; ++i)
        line(x + dx * i, y + dy * i, a + dx * i, b + dy * i, shell[i + 4]);
    cut(a - 4, b - 4, 9, 9, 2, edge);
    cut(a - 3, b - 3, 7, 6, 1, alloy);
    box(a - 2, b - 2, 5, 2, gun);
    px(a - 2, b - 2, aqua);
}
// A two-stage arm on each side. The left one stays below the chin and
// the right wrist arrives at the paper just as Cael starts to crease it.
static void manipulators(int t, int charge, int recoil) {
    if (bottom <= 78 || top > 189) return;
    int open = tween(0, 100, t, 0, 690) - tween(0, 100, t, 2410, 3150);
    if (!open) return;
    int grip = tween(0, 100, t, 430, 1000) - tween(0, 100, t, 1700, 2150);
    int close = tween(0, 5, t, 830, 1130) - tween(0, 5, t, 1650, 1870);
    for (int d : {-1, 1}) {
        int x = 119 + d * 96 - recoil, y = 169;
        int ax = x - d * open / 9, ay = y - (d < 0 ? 55 : 78) * open / 100;
        int bx = ax - d * (open / 4 + grip * (d < 0 ? 31 : 50) / 100);
        int by = ay + (d < 0 ? 16 : 10) * open / 100 + grip * (d < 0 ? 13 : 34) / 100;
        int cable = x - d * 5;
        line(x - d * 3, y, cable, ay + 15, edge);
        line(cable, ay + 15, ax, ay, amber);
        piston(x, y, ax, ay, coral);
        piston(ax, ay, bx, by, amber);
        hinge(x, y, coral);
        hinge(ax, ay, aqua);
        hinge(bx, by, charge > 0 ? aqua : amber);
        for (int jaw : {-1, 1}) {
            int gap = jaw * (8 - close);
            for (int i = -1; i <= 1; ++i) {
                Color c = i == 0 ? shine : edge;
                line(bx - d * 4, by + i, bx - d * 8, by + gap + i, c);
                line(bx - d * 8, by + gap + i, bx - d * 15, by + gap + i, c);
            }
            box(bx - d * 15 - 1, by + gap - 1, 3, 3, coral);
        }
    }
}
static void flywheel(int x, int y, int ms, Color light) {
    static constexpr int dx[] = {6,5,4,2,0,-2,-4,-5,-6,-5,-4,-2,0,2,4,5};
    for (int i = 0; i < 16; i += 4) {
        int a = (ms / 175 + i) & 15;
        box(x + dx[a] - 1, y + dx[(a + 4) & 15] - 1, 3, 3, alloy);
    }
    hinge(x, y, light);
    int j = ms / 175 & 15;
    px(x + dx[j] / 2, y + dx[(j + 4) & 15] / 2, cream);
}
// Exposed runners and a pair of radiators emerge from below the timber.
static void chassis(int open, int parallel, int ms, int phase, int rest, int shift) {
    if (top >= 202 || bottom <= 118) return;
    Color edgeLight = actor::reflection[phase][0];
    Color light = rest > 620 ? gun : open ? aqua : mix(rust, amber, 128 + wave(ms, 3200, 110));
    int span = 78 + open / 4;
    for (int d : {-1, 1}) {
        int x = 120 + d * span - shift;
        int h = 5 + open / 8;
        cut(x - 9, 166 - h, 18, h + 16, 3, edge);
        cut(x - 7, 167 - h, 14, h + 13, 2, gun);
        box(x - 5, 168 - h, 10, 2, edgeLight);
        box(x - 4, 171 - h, 2, h, shine);
        box(x, 171 - h, 4, h, coral);
        if (parallel) {
            for (int i = 0; i < 4; ++i) {
                int y = 150 - (9 + i * 6) * parallel / 100;
                int a = x + 5 * d;
                cut(a - 7, y, 15, 7, 2, edge);
                box(a - 5, y + 1, 10, 2, i == 3 ? coral : alloy);
                box(a - 4, y + 4, 7, 1, light);
            }
        }
        if (phase >= 2 && open && !economy() && rest < 320) {
            for (int i = 0; i < 4; ++i)
                box(x - 7 + wave(ms + i * 200, 1200, 3), 188 + i * 3, 14 - i * 3, 1,
                    mix(aqua, 0x1b3952, 100 + i * 40));
        }
    }
}
static void fascia(int open, int ms, int phase, int shift, int rest, int charge) {
    if (top >= 192 || bottom <= 162) return;
    int cx = 120 - shift, span = 72 + open / 5;
    Color edgeLight = actor::reflection[phase][0];
    Color light = rest > 620 ? gun : open ? aqua : mix(rust, amber, 128 + wave(ms, 3200, 110));
    cut(cx - span, 168, span * 2, 15, 4, edge);
    cut(cx - span + 2, 169, span * 2 - 4, 12, 3, gun);
    box(cx - span + 6, 169, span * 2 - 12, 1, alloy);
    for (int d : {-1, 1}) {
        int a = cx + d * (span - 8);
        flywheel(a, 175, ms, light);
        int width = span - 45;
        int x = cx + (d < 0 ? -span + 17 : 28);
        cut(x, 172, width, 6, 2, edge);
        box(x + 2, 174, width - 4, 1, open ? 0x267370 : 0x624736);
        int len = (width - 9) * open / 100;
        if (len && rest < 420) {
            int u = ms / 28 % len;
            box(x + (d > 0 ? 2 + u : width - 7 - u), 174, 5, 2, light);
        }
        for (int i = 0; i < 3; ++i)
            line(cx + d * (19 + i * 3), 177, cx + d * (17 + i * 3), 172, edgeLight);
    }
    cut(cx - 17, 170, 34, 14, 3, edge);
    cut(cx - 15, 171, 30, 11, 2, alloy);
    box(cx - 13, 173, 26, 7, gun);
    for (int i = 0; i < 3; ++i) {
        Color lamp = charge > i ? amber : charge == 0 ? light : 0x1a2a40;
        box(cx - 11 + i * 8, 174, 6, 5, lamp);
        if (charge > i) box(cx - 11 + i * 8, 174, 6, 2, cream);
    }
}
static void launcher(int t, int charge, int kick) {
    if (t < 1720 || t >= 2880 || bottom < 143 || top > 186) return;
    int h = tween(0, 19, t, 1720, 2110) - tween(0, 19, t, 2460, 2880);
    int x = 128 - kick, y = 174 - h;
    piston(x - 15, 175, x + 4, y, coral);
    piston(x + 23, 175, x + 8, y, coral);
    cut(x - 13, y - 4, 52, 10, 3, edge);
    box(x - 11, y - 3, 48, 2, shine);
    box(x - 10, y, 47, 3, gun);
    box(x - 8, y, 40 * charge / 3, 1, aqua);
    for (int i = 0; i < 3; ++i)
        box(x + 15 + 6 * i, y + 1, 4, 2, i < charge ? amber : alloy);
    if (t >= 2200 && t < 2340) sparkle(x + 34, y - 4, 4, cream);
}
static void exhaust(int t, int power) {
    if (t < 2300 || t > 2670 || bottom < 120 || top >= 188) return;
    int q = t - 2300;
    int n = economy() ? 3 : 6 + power / 10;
    for (int i = 0; i < n; ++i) {
        unsigned a = hash32(173 + i);
        int x = 133 - q * (30 + int(a % 62)) / 350;
        int y = 151 + q * (int(a % 51) - 29) / 350 + q * q / 12000;
        box(x, y, 1 + (370 - q) / 70, 1, (a & 1) ? amber : cream);
    }
    for (int i = 0; i < 3; ++i)
        box(123 - q / 7, 149 + i * 3, (380 - q) / (12 + i * 2), 1, i == 1 ? aqua : cream);
}
static void steam(int t) {
    if (t > 950 || bottom < 76 || top > 164) return;
    for (int d : {-1, 1})
        for (int i = 0; i < 5; ++i) {
            int k = t - 86 * i;
            if (k < 0 || k > 550) continue;
            int x = 120 + d * (94 + k / 65) + wave(k + i * 120, 550, 3);
            oval(x, 150 - k / 10, 1 + k / 116, 2 + k / 115, mix(cream, alloy, k / 3));
        }
}
} // namespace rig

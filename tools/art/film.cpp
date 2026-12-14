// First Light. A 20 second, entirely procedural vertical short.
// Use the same in-memory viewport that the RGB565 device hands to the panel.
#include "../../shared/badge.cpp"
#include "mock.hpp"
#include "credit.inc"
#include <cmath>
#include <array>

namespace {
constexpr int H = 428;
using Screen = std::array<uint16_t, 240 * H>;
Screen scene, twilightFrame, chassis;
constexpr Color gold = 0xffbc72, white = 0xfffcdf;
void stage(Screen &v) {
    top = 0;
    bottom = H;
    pixels = v.data();
}
double ease(double a, double b, double x) {
    double u = std::clamp((x - a) / (b - a), 0., 1.);
    return u * u * (3 - 2 * u);
}
int tween(int a, int b, double t) {
    return int(std::round(a + (b - a) * t));
}
void lettering(const char16_t *str, int y, int step, Color c, bool bold = false) {
    int n = 0;
    while (str[n])
        ++n;
    int x = (240 - ((n - 1) * step + 16 + bold)) / 2;
    for (int j = 0; j < n; ++j, x += step)
        for (auto &g : credits)
            if (str[j] == g.cp) {
                for (int r = 0; r < 16; r++)
                    for (int i = 0; i < 16; i++)
                        if (g.row[r] & (0x8000 >> i)) box(x + i, y + r, 1 + bold, 1, c);
            }
}
void field(int ms, double height) {
    for (int y = 0; y < H; y++) {
        auto k = int(height * 130);
        int u = y - k;
        auto c = u < 100 ? mix(0x050c1c, 0x172443, u + 135) : mix(0x172443, 0x505684, u - 100);
        box(0, y, 240, 1, c);
    }
    for (int j = 0; j < 180; j++) {
        auto k = hash32(j + 3082);
        int x = k % 240;
        int y = ((k >> 9) % H + int(height * (j % 4 + 1) * 80) + ms / (100 + (k % 100))) % H;
        int r = wave(ms + j * 851, 2800, 7);
        if (j % 16 == 1)
            sparkle(x, y, r < 3 ? 0 : r / 2, r > 0 ? white : 0xaaa4a3);
        else
            px(x, y, mix(0x27365d, 0xb7c7cb, (r + 7) * 13));
    }
}
void sky(int ms, double lift) {
    int dy = std::lround(670 * lift);
    if (dy > H) return;
    stage(twilightFrame);
    bottom = 220;
    sea(2, ms, 0);
    stage(scene);
    for (int y = 0; y < std::min(115 + dy, H); y++) {
        int a = cap(255 - (115 + dy - y) * 2, 0, 255);
        auto row = &scene[y * 240];
        for (int x = 0; x < 240; x++) {
            // Extend the same hand-drawn sunset to the ceiling.
            int k = (hash32(y * 41 + x) % 8);
            if (a > k && ((row[x] & 0xf800) < 0x7000)) row[x] = rgb(mix(0x172443, 0x292445, a));
        }
    }
    for (int j = 0; j < 220 && j + dy + 115 < H; ++j)
        std::copy_n(twilightFrame.data() + j * 240, 240, scene.data() + (j + dy + 115) * 240);
    // Window frame and sunlit brass mullions.
    box(0, dy, 5, 297, ink);
    box(5, dy, 2, 297, 0x9b4d3f);
    box(235, dy, 6, 297, ink);
    box(233, dy, 2, 297, 0xe57b4b);
    for (int x : {27, 198}) {
        box(x, dy, 6, 190, 0x131828);
        box(x + 1, dy, 1, 187, 0x3d3140);
        box(x + 6, dy, 1, 188, 0xc77659);
    }
    box(0, dy + 18, 240, 8, ink);
    box(0, dy + 26, 240, 1, 0x793e41);
    // Gentle string of incandescent bulbs.
    for (int x = 0; x < 240; x++) {
        int y = dy + 26 + x * (240 - x) / 630;
        px(x, y, ink);
        if (x % 29 == 11) {
            int h = x % 5 + 2;
            box(x, y, 1, h, ink);
            cut(x - 2, y + h, 5, 5, 1, gold);
            box(x - 1, y + h + 1, 3, 3, cream);
            if (wave(ms + x * 71, 3200, 5) > 3) sparkle(x, y + h + 2, 4, white);
        }
    }
    center(71 + dy, "C A E L", cream, 3);
    lettering(u"一纸初光", 99 + dy, 24, gold, true);
}
void mac(int ms, double lift) {
    int y = 184 + std::lround(745 * lift);
    if (y > H) return;
    for (int j = 0; j < 168; j++) {
        Color c = j < 5 ? 0xffae65 : j < 11 ? 0x6d3639 : mix(0xa24832, 0x201829, j * 2);
        box(0, y + 96 + j, 240, 1, c);
        if (j % 27 == 26) box(0, y + 96 + j, 240, 1, 0x351f2b);
    }
    for (int i = 0; i < 170; i++) {
        auto z = hash32(i + 971);
        box(z % 240, y + 112 + (z >> 16) % 127, 2 + (z >> 8) % 30, 1, 0x693039);
    }
    oval(120, y + 158, 116, 8, 0x2a1c29);
    cut(22, y - 1, 196, 132, 7, 0xffc385);
    cut(22, y, 196, 132, 7, ink);
    cut(26, y + 4, 188, 123, 4, 0x252c49);
    cut(26, y + 4, 188, 17, 4, 0x424b69);
    box(26, y + 16, 188, 5, 0x424b69);
    cut(104, y + 3, 32, 6, 2, ink);
    px(119, y + 6, 0x4ca4c9);
    label(34, y + 10, "CAEL STATION", cream);
    label(178, y + 10, "17:32", cream);
    if (ms < 2500) {
        // Same 17 x 12 pixels as the menu bar template.
        const int plane[] = {0x3,    0x1f,   0xfb,  0x7e6, 0x3f9e, 0x1fe7e,
                             0x79fc, 0x17fc, 0xf3c, 0xe08, 0xc00,  0x800};
        for (int j = 0; j < 12; j++)
            for (int i = 0; i < 17; i++)
                if (plane[j] & (65536 >> i)) px(152 + i, y + 6 + j, ms > 2080 ? gold : white);
    }
    cut(32, y + 26, 176, 94, 4, ink);
    for (int j = 0; j < 3; j++)
        oval(40 + j * 7, y + 34, 2, 2, j == 0 ? coral : j == 1 ? gold : mint);
    center(y + 32, "PAPER PLANE", pale);
    box(32, y + 41, 176, 1, 0x243451);
    bool done = ms >= 2350;
    label(41, y + 50, ">", coral, 2);
    const char *text = "HELLO CAEL";
    for (int i = 0; i < 10; i++) {
        if (ms < 225 + i * 100) break;
        char c[] = {text[i], 0};
        label(59 + 12 * i, y + 50, c, cream, 2);
    }
    if (ms < 1250 && ms % 330 < 250) box(59 + 12 * cap((ms - 125) / 100, 0, 10), y + 50, 2, 14, mint);
    for (int j = 0; j < 4; j++) {
        int w = cap((ms - 1180 - j * 172) / 2, 0, 44 + (17 * j) % 55);
        box(42 + (j % 3) * 7, y + 73 + j * 6, w, 2, j % 2 ? 0x86b5df : mint);
        if (w >= 44) box(45 + (j % 3) * 7 + w, y + 73 + j * 6, 22 - j * 4, 2, gold);
    }
    if (done) {
        line(43, y + 107, 46, y + 110, mint);
        line(46, y + 110, 53, y + 103, mint);
        label(60, y + 104, "SENT", mint);
    } else {
        label(41, y + 104, "...", pale);
    }
    box(84, y + 107, 104, 1, 0x354468);
    box(84, y + 107, cap(ms * 104 / 2350, 0, 104), 1, done ? mint : coral);
    // Keyboard, palm rest and trackpad.
    for (int j = 0; j < 27; j++)
        box(22 - j / 2, y + 130 + j, 196 + j, 1, j == 0 ? 0xf6e2ad : j == 26 ? cream : 0x879ba6);
    for (int j = 0; j < 5; j++)
        for (int i = 0; i < 15; i++)
            box(36 + 12 * i - j, y + 132 + j * 3, 10, 2,
                ms < 2350 && ((ms / 110) % 71 == i + 15 * j) ? coral : ink);
    box(88, y + 148, 64, 7, 0x637a89);
    box(89, y + 149, 62, 6, 0x8da1af);
    cut(9, y + 157, 222, 5, 2, 0x425575);
    box(93, y + 157, 54, 2, ink);
    // Porcelain mug in the foreground, two threads of steam.
    int k = y + 196;
    oval(49, k, 29, 6, 0x281b28);
    cut(14, k - 33, 22, 22, 4, ink);
    cut(17, k - 30, 16, 16, 3, 0xffce85);
    cut(21, k - 27, 12, 10, 2, 0x35202c);
    cut(26, k - 43, 41, 44, 6, ink);
    cut(28, k - 41, 37, 40, 5, cream);
    box(29, k - 38, 7, 34, 0xea9755);
    oval(46, k - 40, 20, 6, white);
    oval(46, k - 40, 17, 4, 0x702e2a);
    oval(46, k - 39, 15, 3, 0x431e2c);
    sparkle(48, k - 20, 6, coral);
    for (int i = 0; i < 2; i++)
        for (int j = 0; j < 15; j++) {
            int x = 40 + i * 12 + wave(ms + 40 * j, 1250, 2);
            box(x, k - 48 - j, 2, 1, 0xffdfae);
        }
    // Folded stationery, red pencil and a little sprout.
    for (int j = 0; j < 26; j++)
        box(135 - j / 2, k - 15 + j, 54, 1, j >= 23 ? 0xcea277 : cream);
    for (int j = 0; j < 4; j++)
        box(140 - j * 2, k - 11 + j * 4, 28 + j * 3, 1, 0x7992ac);
    for (int j = 0; j < 4; j++)
        line(160, k + 7 + j, 202, k - 6 + j, j == 1 ? gold : coral);
    yaya(204, k - 22, ms, 0, 0, 0);
}
// Transparent case, speaker grille, coral lanyard. Keep room for the offset LCD.
constexpr int left = 44, up = 51, glass = 126;
void hardware() {
    stage(chassis);
    chassis.fill(0);
    for (int j = 0; j < 3; j++) {
        cut(228, 116 + 53 * j, 10, 29, 3, 0x54687d);
        box(234, 121 + 53 * j, 2, 17, 0xa6bec2);
    }
    cut(4, 0, 230, 372, 19, 0x4f596c);
    cut(6, 1, 226, 366, 19, 0xccd9d9);
    cut(7, 3, 224, 363, 18, 0x84939e);
    cut(9, 6, 220, 357, 17, 0x45475e);
    cut(13, 9, 212, 351, 15, 0x2a3143);
    box(8, 44, 1, 162, 0xffd498);
    box(229, 112, 1, 196, 0x7dceeb);
    box(17, 247, 208, 1, 0x97b8ba);
    for (int i = 0; i < 19; i++) {
        box(185 + i * 2, 72, 1, 109, 0x33394a);
        px(186 + i * 2, 72 + (hash32(i) % 105), 0x51687a);
    }
    cut(29, 37, 154, 199, 4, 0x0d131d);
    cut(32, 40, 148, 194, 3, 0x586673);
    cut(33, 41, 146, 192, 3, 0x182231);
    cut(left - 2, up - 2, glass + 4, 172, 14, ink);
    for (int x : {26, 209})
        for (int y : {30, 235}) {
            oval(x, y, 9, 9, ink);
            oval(x, y, 6, 6, 0xaabfc5);
            oval(x, y, 4, 4, 0x685958);
            box(x - 3, y, 7, 1, ink);
            box(x, y - 3, 1, 7, ink);
            box(x - 4, y - 5, 6, 1, white);
        }
    for (int i = 0; i < 3; i++)
        box(8, 153 + 5 * i, 6, 2, mint);
    oval(194, 136, 14, 14, 0x111826);
    oval(194, 136, 12, 12, 0x242831);
    oval(194, 136, 4, 4, 0x3a4348);
    oval(194, 136, 2, 2, ink);
    cut(20, 252, 157, 104, 7, 0x151c28);
    cut(184, 265, 36, 89, 13, 0x101620);
    for (int k = 0; k < 9; k++)
        for (int i = 0; i < 4; i++)
            line(190, 287 + 7 * k + i, 211, 268 + 7 * k + i, 0x303849);
    cut(79, 5, 81, 28, 11, 0x617283);
    cut(85, 8, 69, 20, 9, 0x0f1925);
    cut(89, 11, 61, 14, 6, 0);
    cut(104, 9, 32, 13, 3, 0x7c373f);
    cut(104, 10, 32, 9, 2, coral);
    box(106, 18, 28, 1, 0xffb555);
    for (int j = 0; j < 3; j++)
        box(39 + j * 40, 268, 4, 3, j ? 0x344153 : coral);
    label(39, 284, "CAEL", cream, 4);

    sparkle(149, 295, 6, coral);
}
void passport(const Demo &d, int ms, double rise) {
    double push = ease(3960, 5000, ms) - ease(17100, 18150, ms);
    int w = tween(ms < 10000 ? 120 : 108, 240, push);
    int offset = std::lround((rise - 1) * 404);
    int dx = tween(ms < 10000 ? 48 : 55, 0, push), dy = offset + tween(ms < 10000 ? 90 : 58, 54, push);
    int x0 = dx + (120 - left) * w / glass;
    for (int j = 0; j < dy - up * w / glass + 14 * w / glass; j++) {
        int xx = x0 + wave(j + ms / 14, 256, 2);
        box(xx - 12, j, 24, 1, 0x712c31);
        box(xx - 10, j, 20, 1, coral);
        box(xx - 9, j, 2, 1, gold);
        box(xx + 8, j, 1, 1, gold);
        if ((j + ms / 160) % 23 < 3) box(xx - 6, j, 13, 1, cream);
    }
    for (int j = 0; j < H; j++) {
        int y = int(std::floor((j - dy) * glass / double(w))) + up;
        if (y < 0 || y >= 372) continue;
        for (int i = 0; i < 240; i++) {
            int x = int(std::floor((i - dx) * glass / double(w))) + left;
            if (x < 0 || x >= 240) continue;
            auto p = chassis[y * 240 + x];
            if (p) scene[j * 240 + i] = p;
        }
    }
    for (int j = 0; j < w * 4 / 3; j++) {
        int y = dy + j;
        if (y < 0 || y >= H) continue;
        for (int i = 0; i < w; i++) {
            int x = dx + i;
            if (x < 0 || x >= 240) continue;
            auto p = d.frame[(j * 240 / w) * 240 + (i * 240 / w)];
            if (p) scene[y * 240 + x] = p;
        }
    }
    if (w < 160) {
        int lx = dx - 5 * w / glass, ly = dy + 270 * w / glass;
        label(lx, ly, "CAEL PASSPORT", mint);
        label(lx, ly + 13, "04  /  FIRST LIGHT", 0x8895a0);
    }
    if (ms > 17650) {
        int y = 344 + int(24 * (1 - ease(17650, 18170, ms)));
        box(0, y - 9, 240, 92, ink);
        for (int a : {21, 219})
            sparkle(a, y + 9, 3 + wave(ms, 1500, 1), coral);
        if (ms > 17765) lettering(u"一纸初光", y, 23, cream);
        if (ms > 18100) center(y + 24, "FIRST LIGHT", mint, 2);
        if (ms > 18300) center(y + 52, "CAEL  /  04", gold);
    }
}
struct Point {
    double x, y;
};
Point route(double m) {
    // Two arcs and a bank into the upper right of the badge glass.
    auto bez = [](double t, Point a, Point b, Point c, Point d) {
        t = std::clamp(t, 0., 1.);
        double u = 1 - t, p = u * u * u, q = 3 * u * u * t, r = 3 * t * t * u, s = t * t * t;
        return Point{p * a.x + q * b.x + r * c.x + s * d.x, p * a.y + q * b.y + r * c.y + s * d.y};
    };
    if (m < 3230) return bez((m - 2500) / 730., {161, 195}, {245, 114}, {206, 60}, {103, 84});
    if (m < 3960) return bez((m - 3230) / 730., {103, 84}, {-10, 111}, {11, 276}, {135, 230});
    return bez((m - 3960) / 1040., {135, 230}, {235, 192}, {295, -4}, {242, 70});
}
void mail(int ms) {
    for (int k = 1; k < 540; k += 9) {
        if (ms - k < 2500) continue;
        auto p = route(ms - k);
        int r = (k / 9) % 10 == 1 ? 2 : 0;
        int x = p.x + wave(k, 64, k / 70), y = p.y + wave(k, 53, k / 44);
        if (((k + ms) / 52) % 4) sparkle(x, y, r, mix(white, coral, k * 256 / 540));
    }
    if (ms >= 5000) return;
    auto p = route(ms), next = route(ms + 8);
    double a = atan2(next.y - p.y, next.x - p.x), co = cos(a), si = sin(a);
    double scale = .62 + ease(2500, 3330, ms) * 1.25 - ease(4080, 5000, ms) * .87;
    for (int y = -32; y <= 32; y++)
        for (int x = -32; x <= 32; x++) {
            int u = std::round((x * co + y * si) / scale);
            int v = std::round((y * co - x * si) / scale);
            int w = (12 - u) * 7;
            if (u < -12 || u > 12) continue;
            if (std::abs(v) * 24 <= w)
                px(p.x + x, p.y + y, v < 0 ? white : v == 0 ? gold : 0x87c5ce);
            else if (u >= -7 && u < 0 && v >= 0 && v <= 4 - u / 2)
                px(p.x + x, p.y + y, 0xffc17e);
        }
}
uint16_t dissolve(uint16_t a, uint16_t b, unsigned t) {
    unsigned f = 256 - t;
    return uint16_t((((a & 0xf800) * f + (b & 0xf800) * t) >> 8 & 0xf800) |
                    (((a & 0x001f) * f + (b & 0x001f) * t) >> 8 & 0x001f) |
                    (((a & 0x07e0) * f + (b & 0x07e0) * t) >> 8 & 0x07e0));
}
void shot(Demo &d, int ms) {
    // A greeting, followed later by a separate work completion.
    if (ms == 5000 && !badge_receive(ms, "E2,3")) std::abort();
    if (ms == 8300) d.key(ms, 2);
    if (ms >= 9000 && ms < 9970) {
        // Render the two sides of the lighthouse wipe at the same instant.
        d.hour = 17;
        d.update(ms);
        d.run(ms, 1);
        std::copy_n(d.frame, 240 * 320, twilightFrame.data());
        d.hour = 22;
        d.update(ms);
    }
    if (ms == 10500 || ms == 12200) d.key(ms, 1);
    if (ms == 13000) {
        d.jobs = 0;
        ++d.completed;
        d.update(ms);
        if (!badge_receive(ms, "E2,1")) std::abort();
    }
    if (ms == 16400) d.key(ms, 2);
    // For the film, render every sample at 30 Hz including quiet poses.
    d.run(ms, 1);
    if ((ms == 6100 && (s.act != Act::letter || s.count)) || (ms == 11500 && !s.card) ||
        (ms == 14400 && (s.act != Act::award || s.count != 1))) std::abort();
    if (ms >= 9000 && ms < 9970) {
        // Wipe to night like a sweep of the lighthouse beam.
        for (int i = 0; i < 320 * 240; i++) {
            int x = i % 240, y = i / 240;
            int v = (ms - 9000) * 3 / 8 - x - y / 4;
            auto k = dissolve(twilightFrame[i], d.frame[i], cap(v * 7, 0, 256));
            if (mag(v - 19) < 5) k = dissolve(k, rgb(gold), 115 - mag(v - 19) * 22);
            d.frame[i] = k;
        }
    }
    double lift = ease(2810, 3870, ms);
    stage(scene);
    field(ms, lift);
    if (ms < 3920) {
        sky(ms, lift);
        mac(ms, lift);
    }
    if (ms >= 3400) passport(d, ms, ease(3400, 4150, ms));
    if (ms >= 2500 && ms < 5060) mail(ms);
    if (ms >= 8110 && ms <= 9130) {
        for (int i = 0; i < 13; i++) {
            double q = (ms - 8110) / 1020., a = i * 2.4;
            int x = 117 + std::cos(a) * q * (i % 5 + 2) * 7;
            int y = 255 + std::sin(a) * q * 22 - q * 42;
            sparkle(x, y, (1 - q) * (i % 4), i % 2 ? gold : cream);
        }
    }
    if (ms < 375 || ms > 19700) {
        unsigned k = std::lround(256 * (ease(0, 375, ms) - ease(19700, 19990, ms)));
        for (auto &p : scene)
            p = dissolve(rgb(ink), p, k);
    }
}
} // namespace
int main() {
    Demo d;
    d.hour = 17;
    d.jobs = 1;
    d.completed = 0;
    d.init();
    hardware();
    for (int frame = 0; frame < 600; frame++) {
        shot(d, frame * 1000 / 30);
        if (fwrite(scene.data(), 2, scene.size(), stdout) != scene.size()) return 1;
    }
    return 0;
}

// Offline procedural pixel art. Rebuild with scripts/assets.sh.
// Quantize colour before packing runs; no file system or decompressor on the C3.
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <vector>
#include "../shared/raster.inc"
static constexpr Color colors[][13] = {
    // zenith  mid      horizon  cloud-hi shadow    ridge1   ridge2    ridge3   sea      midsea   deep glitter
    // beam
    {0x173860, 0xb07c9a, 0xffdb92, 0xffe7bd, 0xd57677, 0xc5767f, 0x854e72, 0x513856, 0xe68d74, 0x545882,
     0x232c47, 0xffc995, 0xffefcd},
    {0x084465, 0x2fadda, 0xfff3cf, 0xffffed, 0x8acdcc, 0x80c0c2, 0x398aa5, 0x1a5772, 0x54c6c6, 0x187d97,
     0x0b344c, 0xa2ffed, 0xfff8cb},
    {0x281948, 0xa44876, 0xffac50, 0xffad78, 0x96406a, 0xe16a57, 0x983e55, 0x482341, 0xed7456, 0x783855,
     0x351f40, 0xffb163, 0xffe78a},
    {0x080d22, 0x203364, 0x5797ae, 0x4a6b97, 0x2e477d, 0x365589, 0x273d70, 0x14294a, 0x316685, 0x152f54,
     0x0b1a32, 0x68aaca, 0xc4eaf1}};
static void cloud(int x, int y, int w, int seed, Color hi, Color lo) {
    for (int pass = 0; pass < 3; pass++) {
        for (int i = 0; i < 22; i++) {
            unsigned n = hash32(i + seed);
            int cx = x + n % w, rx = 4 + (n >> 9) % 13;
            int ry = (rx * 2 / 3) + (int)((n >> 16) % 5) - mag(cx - x - w / 2) / 6;
            ry = std::max(2, ry);
            int cy = y - (int)((n >> 24) % 4);
            if (pass == 0) oval(cx, cy, rx, ry, hi);
            if (pass == 1) oval(cx - 2, cy + 2, rx - 1, ry - 1, mix(hi, lo, 116));
            if (pass == 2) oval(cx - 3, cy + 3, rx - 1, ry - 2, lo);
        }
    }
    for (int i = 0; i < 14; i++) {
        unsigned n = hash32(i * seed);
        box(x + (int)(n % (w + 24)) - 12, y + int((n >> 10) % 10), 3 + (n >> 14) % 18, 1 + (n >> 21) % 2,
            mix(lo, hi, (n >> 24) % 160));
    }
}
static void scenery(int phase) {
    auto &c = colors[phase];
    int sx = phase == 0 ? 161 : phase == 3 ? 156 : 163, sy = phase == 1 ? 43 : phase == 3 ? 54 : 69;
    for (int y = 0; y < 220; y++) {
        Color shade = y < 54    ? mix(c[0], c[1], y * 254 / 54)
                      : y < 96  ? mix(c[1], c[2], (y - 54) * 256 / 41)
                      : y < 154 ? mix(c[8], c[9], (y - 96) * 255 / 58)
                      : y < 191 ? mix(c[9], c[10], (y - 154) * 255 / 37)
                                : mix(c[10], ink, (y - 191) * 256 / 29);
        box(0, y, 240, 1, shade);
        if (y < 96)
            for (int x = 0; x < 240; x++) {
                int r2 = (x - sx) * (x - sx) + (y - sy) * (y - sy);
                int glow = (int)(std::exp(-r2 / 1800.) * (phase == 3 ? 45 : 110));
                if (phase == 2) glow = glow * 5 / 4;
                if (glow) px(x, y, mix(shade, c[11], glow / 6 * 6));
            }
    }
    if (phase == 3) {
        for (int i = 0; i < 185; i++) {
            auto n = hash32(817 + i);
            int x = n % 240, y = (n >> 10) % 84;
            px(x, y, mix(c[1], cream, n >> 24));
            if (i % 26 == 0) sparkle(x, y, 1, c[11]);
        }
        oval(sx, sy, 20, 20, c[11]);
        oval(sx - 1, sy, 19, 19, 0x4e8bcb);
        for (int j = -18; j <= 18; j++)
            for (int i = -18; i <= 18; i++) {
                int r = i * i + j * j;
                if (r >= 345) continue;
                int p = hash32((i + 30) / 4 + 100 * ((j + 30) / 3)) % 11;
                Color land = p > 5 ? 0x8ad9be : p == 4 ? 0x6bb5bf : 0x3e84b8;
                px(sx + i, sy + j, mix(land, 0x192654, cap((j - i) * 8 + 96, 0, 255)));
            }
        for (int i = -32; i <= 32; i++) {
            int y = sy - i / 3;
            if (mag(i) > 18 || i > 0) px(sx + i, y, 0xf2bd7b);
        }
        sparkle(sx + 28, sy - 9, 2, cream);
    } else {
        int r = phase == 1 ? 11 : 18;
        oval(sx, sy, r + 2, r + 2, mix(c[11], c[12], 95));
        oval(sx, sy, r, r, c[12]);
        for (int i = 1; i <= 3; i++)
            box(sx - r, sy + i * 4, 2 * r, 1, mix(c[11], c[12], 148));
    }
    cloud(-18, 47, 61, 471, c[3], c[4]);
    cloud(25, 69, 60, 831, c[3], c[4]);
    cloud(183, 61, 66, 274, c[3], c[4]);
    cloud(154, 79, 48, 13, c[3], c[4]);
    for (int i = 0; i < 44; i++) {
        unsigned n = hash32(i * 84);
        int x = n % 240, y = 44 + (n >> 12) % 45;
        if (mag(x - sx) > 26) box(x, y, 3 + n % 14, 1, mix(c[4], c[3], n >> 24));
    }
    for (int k = 0; k < 3; k++) {
        for (int x = 0; x < 240; x++) {
            double f = x;
            int h = (int)(7 + 3 * std::sin(.12 * f + k) + 5 * std::sin(.052 * f + 2 * k) +
                          .0009 * (x - 126) * (x - 126));
            h += int(hash32(x / 3 + k) % 4) - k * 3;
            if (h > 0) box(x, 96 - h, 1, h, c[5 + k]);
        }
    }
    // Far headland and rotating beacon.
    int x = 211, y = 82;
    for (int i = 0; i < 15; i++)
        box(x - 7 - i * 2, y + i, 16 + i * 5, 1, c[7]);
    for (int i = 0; i < 21; i++) {
        int w = 3 + i / 9;
        box(x - w, y - 20 + i, 2 * w + 1, 1, i >= 6 && i < 11 ? coral : c[12]);
        box(x - w, y - 20 + i, w - 1, 1, i >= 6 && i < 11 ? 0x7c3242 : 0x89485c);
    }
    box(x - 6, y - 21, 13, 2, ink);
    box(x - 4, y - 27, 9, 6, c[7]);
    box(x - 3, y - 26, 7, 4, 0xffdd81);
    box(x - 1, y - 26, 1, 4, cream);
    box(x, y - 35, 1, 8, ink);
    for (int i = 0; i < 5; i++)
        box(x - i - 1, y - 32 + i, i * 2 + 3, 1, i < 4 ? coral : ink);
    for (int i = 0; i < 33; i++) {
        unsigned n = hash32(163 + i);
        int xx = 5 + n % 196;
        if (xx > 55 && xx < 165) continue;
        int h = 3 + (n >> 12) % 10;
        box(xx, 95 - h, 7, h, c[7]);
        box(xx + 1, 96 - h, 2, 2, c[11]);
    }
    for (int i = 0; i < 825; i++) {
        unsigned n = hash32(817 + i);
        int x = n % 240, y = 96 + ((n >> 12) % 111), w = 2 + (n >> 24) % 10;
        int a = (mag(x - sx) < (y - 90) / 4 + 4 ? 145 : 14) + (int)(n >> 18) % 43;
        if (y > 172) a = a * (207 - y) / 35;
        Color base = y < 154 ? mix(c[8], c[9], (y - 96) * 255 / 58) : mix(c[9], c[10], (y - 154) * 255 / 37);
        box(x, y, w, 1, mix(base, c[11], a));
    }
}
int main() {
    static uint16_t buf[240 * 220];
    top = 0;
    bottom = 220;
    pixels = buf;
    puts("// Generated by scripts/bake.cpp. Per-row run offsets + (length, RGB565).");
    std::vector<unsigned> offsets, runs;
    for (int p = 0; p < 4; p++) {
        scenery(p);
        for (int y = 0; y < 220; y++) {
            offsets.push_back((unsigned)runs.size());
            for (int x = 0; x < 240;) {
                uint16_t v = buf[y * 240 + x];
                int start = x++;
                while (x < 240 && buf[y * 240 + x] == v)
                    x++;
                runs.push_back(((x - start) << 16) | v);
            }
        }
    }
    offsets.push_back((unsigned)runs.size());
    puts("static constexpr uint32_t rowsAt[]={");
    int i = 0;
    for (auto v : offsets)
        printf("%u,%s", v, ++i % 15 ? "" : "\n");
    puts("};\nstatic constexpr uint32_t coast[]={");
    i = 0;
    for (auto v : runs)
        printf("0x%06x,%s", v, ++i % 10 ? "" : "\n");
    puts("};");
}

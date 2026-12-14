// Hand-cut silhouettes. Bake them into indexed flash data at compile time, so a
// frame only touches the rows requested by the display driver.
enum Ink : uint8_t {
    none,
    edge,
    coal,
    night,
    navy,
    steel,
    denim,
    blue,
    fog,
    sky,
    ice,
    frost,
    white,
    ivory,
    linen,
    putty,
    beige,
    tan,
    toast,
    mahogany,
    wine,
    maroon,
    brick,
    scarlet,
    flame,
    orange,
    peach,
    sun,
    gold,
    coral,
    cheek,
    shade,
    skin,
    light,
    lemon,
    umber,
    tea,
    honey,
    mango,
    glow,
    jade,
    moss,
    sage,
    sprout,
    dew,
    pool,
    neon,
    shadow
};
static constexpr unsigned palette[] = {
    0,        0x100f22, 0x1a172b, 0x211f33, 0x322c46, 0x47425c, 0x575772, 0x6e7393, 0x95a4bc, 0xbdd2db,
    0xdae7eb, 0xe9f3f1, 0xfffbeb, 0xfff2ce, 0xf2dfb4, 0xd1bcaa, 0xb99b90, 0xab7e74, 0x955350, 0x622e3c,
    0x412134, 0x6c2438, 0x982f36, 0xcf3d30, 0xf45329, 0xff762f, 0xff9552, 0xffb554, 0xffd578, 0xe87c66,
    0xfa917d, 0xf8a576, 0xffc98f, 0xffdfa6, 0xffedbb, 0x60352c, 0x9c5330, 0xd87b29, 0xffbf3a, 0xffeba1,
    0x20424b, 0x327067, 0x6ea88b, 0xa4d69c, 0xd9efa7, 0x3593a2, 0x84f1ed, 0x0f1c32};
// The visor catches the station light. Only its glints and the contours of
// the jacket change with the sky, keeping the silhouette recognisable.
static constexpr unsigned reflection[][3] = {{0xffda8c, 0x8f849e, 0x615c82},
                                             {0xffedab, 0x8294b6, 0x536385},
                                             {0xffb66c, 0xb97b85, 0x7c526e},
                                             {0x84e4ee, 0x768cbe, 0x465786}};
constexpr unsigned pigment(int i, int phase) {
    return i == glow    ? reflection[phase][0]
           : i == blue  ? reflection[phase][1]
           : i == denim ? reflection[phase][2]
                        : palette[i];
}
// The portrait, fringe and jacket are palette-indexed. Convert all four
// palettes once at compile time, then clipping and mirroring cost one row each.
struct Paint {
    uint16_t colors[4][sizeof(palette) / sizeof(palette[0])]{};
    constexpr Paint() {
        for (int phase = 0; phase < 4; ++phase)
            for (unsigned i = 0; i < sizeof(palette) / sizeof(palette[0]); ++i)
                colors[phase][i] = rgb(pigment(i, phase));
    }
};
static constexpr Paint paint{};
struct Point {
    int x, y;
};

template <int L, int T, int W, int H> struct Layer {
    uint8_t data[H][W]{};

    constexpr void r(int x, int y, int w, int h, Ink color) {
        int x0 = x < L ? L : x, x1 = x + w > L + W ? L + W : x + w;
        for (int row = y < T ? T : y; row < y + h && row < T + H; ++row)
            for (int u = x0; u < x1; ++u)
                data[row - T][u - L] = color;
    }
    constexpr void d(int x, int y, Ink c) { r(x, y, 1, 1, c); }
    constexpr void l(int x, int y, int u, int v, Ink c) {
        int dx = u > x ? u - x : x - u, dy = v > y ? v - y : y - v, sx = u > x ? 1 : -1, sy = v > y ? 1 : -1,
            err = dx - dy;
        for (;;) {
            d(x, y, c);
            if (x == u && y == v) return;
            int e = err * 2;
            if (e > -dy) {
                err -= dy;
                x += sx;
            }
            if (e < dx) {
                err += dx;
                y += sy;
            }
        }
    }
    // Coordinates mark the outside of each pixel. Scan at half-integer Y,
    // inserting intersections in order so concave locks of hair stay crisp.
    template <size_t N> constexpr void p(Ink c, const Point (&a)[N]) {
        int y0 = a[0].y, y1 = y0;
        for (auto &b : a) {
            if (b.y < y0) y0 = b.y;
            if (b.y > y1) y1 = b.y;
        }
        for (int y = y0; y < y1; ++y) {
            int cut[N]{}, n = 0;
            for (size_t i = 0; i < N; ++i) {
                Point u = a[i], v = a[i + 1 == N ? 0 : i + 1];
                if ((u.y <= y) == (v.y <= y)) continue;
                if (u.y > v.y) {
                    auto temp = u;
                    u = v;
                    v = temp;
                }
                const int den = 2 * (v.y - u.y);
                const int x = u.x + ((2 * y + 1 - 2 * u.y) * (v.x - u.x) + den * 128 + den / 2) / den - 128;
                int j = n++;
                while (j && cut[j - 1] > x) {
                    cut[j] = cut[j - 1];
                    --j;
                }
                cut[j] = x;
            }
            for (int i = 0; i + 1 < n; i += 2)
                r(cut[i], y, cut[i + 1] - cut[i], 1, c);
        }
    }
    void put(int x, int y, int phase = 1, bool mirror = false) const {
        const int y0 = top - y > T ? top - y : T, y1 = bottom - y < T + H ? bottom - y : T + H;
        if (y1 <= y0) return;
        const int left = x + L, lo = std::max(0, -left), hi = std::min(W, 240 - left);
        if (hi <= lo) return;
        const uint16_t *colors = paint.colors[phase & 3];
        for (int v = y0; v < y1; ++v) {
            const uint8_t *row = data[v - T];
            uint16_t *dst = pixels + (v + y - top) * 240 + (left + lo);
            if (mirror) {
                for (int i = lo; i < hi; ++i) {
                    uint8_t c = row[W - 1 - i];
                    if (c) dst[i - lo] = colors[c];
                }
            } else {
                for (int i = lo; i < hi; ++i) {
                    uint8_t c = row[i];
                    if (c) dst[i - lo] = colors[c];
                }
            }
        }
    }
};
inline int tween(int a, int b, int t, int start, int end) {
    if (t <= start) return a;
    if (t >= end) return b;
    int u = (t - start) * 256 / (end - start);
    u = u * u * (768 - 2 * u) / 65536;
    return a + ((b - a) * u + (b > a ? 128 : -128)) / 256;
}
inline int wave(int ms, int period, int amp) {
    int t = ms % period;
    return t < period / 2 ? tween(0, amp, t, 0, period / 2) : tween(amp, 0, t, period / 2, period);
}

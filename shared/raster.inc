// Strip-local rasterizer. All geometry is expressed in physical pixels.
using Color = unsigned;
static constexpr Color ink = 0x09141e, cream = 0xfff0cd, coral = 0xff643d, mint = 0x89e6bb, pale = 0x90b4bc;
static int top, bottom;
static uint16_t *pixels;
static constexpr int cap(int n, int lo, int hi) {
    return n < lo ? lo : (n > hi ? hi : n);
}
static constexpr int mag(int x) {
    return x < 0 ? -x : x;
}
// Convert in either direction between numeric RGB565 and the strip format.
// The ESP32 writes strips directly to the MSB-first display. Desktop and
// browser clients retain native uint16_t pixels.
static constexpr uint16_t renderOrder(uint16_t pixel) {
#if defined(CAEL_LCD_WIRE_ORDER) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    return __builtin_bswap16(pixel);
#else
    return pixel;
#endif
}
static constexpr uint16_t rgb(Color c) {
    return renderOrder(uint16_t(((c >> 8) & 0xf800) | ((c >> 5) & 0x7e0) | ((c >> 3) & 31)));
}
static int wave(int n, int period, int range) {
    int v = (n % period + period) % period;
    return (period - 2 * mag(v * 2 - period)) * range / period;
}
static uint32_t hash32(uint32_t v) {
    v ^= v >> 16;
    v *= 0x7feb352dU;
    v ^= v >> 15;
    v *= 0x846ca68bU;
    return v ^ (v >> 16);
}
static Color mix(Color a, Color b, int t) {
    unsigned k = cap(t, 0, 256), f = 256 - k;
    return (((a & 0xff00ff) * f + (b & 0xff00ff) * k) >> 8 & 0xff00ff) |
           (((a & 0xff00) * f + (b & 0xff00) * k) >> 8 & 0xff00);
}
static inline void px(int x, int y, Color c) {
    if ((unsigned)x < 240 && y >= top && y < bottom) pixels[(y - top) * 240 + x] = rgb(c);
}
// Keep this common primitive small in the C3 instruction cache. Duplicating
// the clip/fill loop in hundreds of callers is expensive on the tiny display.
#ifdef ESP_PLATFORM
__attribute__((noinline))
#endif
static void box(int x, int y, int w, int h, Color c) {
    if (y >= bottom || y + h <= top || x >= 240 || x + w <= 0) return;
    int x0 = cap(x, 0, 240), x1 = cap(x + w, 0, 240), y1 = cap(y + h, top, bottom);
    if (x1 <= x0) return;
    uint16_t val = rgb(c);
    for (int r = cap(y, top, bottom); r < y1; ++r)
        std::fill_n(pixels + (r - top) * 240 + x0, x1 - x0, val);
}
static void line(int x, int y, int u, int v, Color c) {
    if ((y < top && v < top) || (y >= bottom && v >= bottom)) return;
    int dx = mag(u - x), dy = -mag(v - y), sx = x < u ? 1 : -1, sy = y < v ? 1 : -1, e = dx + dy;
    for (;;) {
        px(x, y, c);
        if (x == u && y == v) break;
        int k = e * 2;
        if (k >= dy) {
            e += dy;
            x += sx;
        }
        if (k <= dx) {
            e += dx;
            y += sy;
        }
    }
}
static void oval(int x, int y, int rx, int ry, Color c) {
    if (y + ry < top || y - ry >= bottom || rx < 0 || ry < 0) return;
    int r = rx;
    for (int i = 0; i <= ry; i++) {
        while (r > 0 && r * r * ry * ry + i * i * rx * rx > rx * rx * ry * ry)
            --r;
        box(x - r, y + i, r * 2 + 1, 1, c);
        if (i) box(x - r, y - i, r * 2 + 1, 1, c);
    }
}
static void cut(int x, int y, int w, int h, int b, Color c) {
    if (y >= bottom || y + h <= top) return;
    box(x, y + b, w, h - 2 * b, c);
    for (int i = 0; i < b; i++) {
        box(x + b - i, y + i, w - 2 * b + 2 * i, 1, c);
        box(x + b - i, y + h - i - 1, w - 2 * b + 2 * i, 1, c);
    }
}
static void sparkle(int x, int y, int r, Color c) {
    box(x - r, y, 2 * r + 1, 1, c);
    box(x, y - r, 1, 2 * r + 1, c);
    if (r >= 3) box(x - 1, y - 1, 3, 3, c);
}
#include "glyphs.inc"
// 5 x 7 hand-set terminal type
static const char *glyph(char c) {
    static const char *const letters[] = {
        "0E11131519110E", "040C040404040E", "0E11010204081F", "1E01010E01011E", "02060A121F0202",
        "1F10101E01011E", "0708101E11110E", "1F010204080808", "0E11110E11110E", "0E11110F01021C",
        "0E11111F111111", "1E11111E11111E", "0F10101010100F", "1E11111111111E", "1F10101E10101F",
        "1F10101E101010", "0F10101711110F", "1111111F111111", "0E04040404040E", "0702020202120C",
        "11121418141211", "1010101010101F", "111B1515111111", "11191513111111", "0E11111111110E",
        "1E11111E101010", "0E11111115120D", "1E11111E141211", "0F10100E01011E", "1F040404040404",
        "1111111111110E", "111111110A0A04", "1111111515150A", "11110A040A1111", "11110A04040404",
        "1F01020408101F"};
    if (c >= '0' && c <= '9') return letters[c - '0'];
    if (c >= 'A' && c <= 'Z') return letters[c - 'A' + 10];
    switch (c) {
    case ':':
        return "00040400040400";
    case '%':
        return "19190204081313";
    case '/':
        return "01010204081010";
    case '.':
        return "00000000000C0C";
    case '+':
        return "0004041F040400";
    case '-':
        return "0000001F000000";
    case '<':
        return "01020408040201";
    case '>':
        return "10080402040810";
    default:
        return "00000000000000";
    }
}
static int nib(char c) {
    return c <= '9' ? c - '0' : c - 'A' + 10;
}
static int labelW(const char *s, int z = 1) {
    return ((int)strlen(s) * 6 - 1) * z;
}
static void label(int x, int y, const char *s, Color c, int z = 1) {
    if (y >= bottom || y + 7 * z <= top) return;
    for (; *s; s++, x += 6 * z) {
        const char *p = glyph(*s);
        for (int r = 0; r < 7; r++) {
            int bits = 16 * nib(p[2 * r]) + nib(p[2 * r + 1]);
            for (int k = 0; k < 5; k++)
                if (bits & (16 >> k)) box(x + k * z, y + r * z, z, z, c);
        }
    }
}
static void center(int y, const char *s, Color c, int z = 1) {
    label((240 - labelW(s, z)) / 2, y, s, c, z);
}
static void han(int x, int y, const char *s, Color c, int step = 18, bool bold = false) {
    if (y >= bottom || y + 16 <= top) return;
    for (const unsigned char *p = (const unsigned char *)s; *p;) {
        if (*p < 128) {
            char st[2] = {(char)*p++, 0};
            label(x, y + 4, st, c);
            x += 7;
            continue;
        }
        if (*p < 224 || !p[1] || !p[2]) break;
        int cp = ((*p & 15) << 12) | ((p[1] & 63) << 6) | (p[2] & 63);
        p += 3;
        for (auto &g : glyphs)
            if (g.cp == cp) {
                for (int r = 0; r < 16; r++)
                    for (int j = 0; j < 16; j++)
                        if (g.row[r] & (0x8000 >> j)) box(x + j, y + r, bold ? 2 : 1, 1, c);
                break;
            }
        x += step;
    }
}

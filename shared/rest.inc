// The studio keeps its regular geometry. Match the registered night coast
// to the daylight runs in-place without allocating a second display buffer.
namespace dusk {
using actor::tween;
inline uint32_t spread(uint16_t v) {
    v = renderOrder(v);
    return ((uint32_t(v) << 16) | v) & 0x07e0f81f;
}
inline uint16_t fold(uint32_t v) {
    v = (v >> 5) & 0x07e0f81f;
    return renderOrder(uint16_t(v | (v >> 16)));
}
static void nightfall(int p) {
    int k = tween(0, 32, p, 152, 675);
    if (!k || top >= 220) return;
    for (int y = top; y < bottom && y < 220; ++y) {
        auto *row = pixels + (y - top) * 240;
        int n = 3 * 220 + y;
        for (auto j = rowsAt[n]; j < rowsAt[n + 1]; ++j) {
            uint32_t run = coast[j];
            int count = run >> 16;
            uint16_t color = renderOrder(uint16_t(run));
            if (k == 32) {
                std::fill_n(row, count, color);
                row += count;
            } else {
                uint32_t night = spread(color) * k;
                while (count--) {
                    *row = fold(spread(*row) * (32 - k) + night);
                    ++row;
                }
            }
        }
    }
}

static void dim(int p) {
    // The lettering and status icons recede first, then the workshop.
    int name = tween(32, 0, p, 274, 740);
    int light = 32 - tween(0, 9, p, 370, 725) - tween(0, 23, p, 797, 978);
    for (int y = top; y < bottom; ++y) {
        auto *row = pixels + (y - top) * 240;
        int k = y >= 220 ? name : light;
        if (k == 32) continue;
        if (!k) {
            std::fill_n(row, 240, uint16_t(0));
            continue;
        }
        for (int x = 0; x < 240; ++x)
            row[x] = fold(spread(row[x]) * k);
    }
}

static void lanterns(int p, int ms) {
    // Keep the day's boats at their real locations. On a quiet day the
    // lamp has a single paper reflection of its own during the transition.
    if (bottom <= 183 || top >= 219 || p <= 405 || p >= 975) return;
    constexpr int positions[] = {113, 42, 191, 77, 160, 19, 219, 135, 56, 97, 176, 12};
    int n = cap(s.count, 1, 12);
    for (int i = 0; i < n; ++i) {
        int x = positions[i] + wave(ms + 300 * i, 6800 + i * 200, 5);
        int y = (i % 2 ? 197 : 209) + wave(ms + 1141 * i, 1900 + i * 37, 2);
        int light = tween(0, 256, p, 406 + x / 2, 579 + x / 2) - tween(0, 256, p, 861, 975);
        if (!light) continue;
        int w = i % 2 ? 7 : 9;
        Color orange = mix(0x22314c, 0xff8946, light);
        Color amber = mix(0x364462, 0xffd378, light);
        Color core = mix(0x364462, 0xffffcb, light);
        for (int k = 0; k < w * 3 / 5; ++k) {
            box(x - k - 1, y - 4 - k, k + 1, 1, amber);
            box(x, y - 4 - k, w * 3 / 5 - k, 1, orange);
        }
        box(x - w, y - 4, 2 * w + 1, 1, core);
        box(x - w + 2, y - 3, w * 2 - 3, 1, orange);
        sparkle(x, y - 6, 1 + light / 160, core);
        for (int k = 0; k < 3; ++k)
            box(x - 3 + k + wave(ms + i * 90 + k * 155, 976, 2), y + 2 + k * 2, 7 - k * 2, 1,
                k == 0 ? amber : orange);
    }
}

// The last glint leaves the lamp (or the bow lantern) in an arc. During
// wake it returns to its source, trailing sparks in the opposite direction.
static void northStar(int p, bool waking) {
    if (p < 605 || bottom <= 29 || top > 185) return;
    for (int i = 7; i >= 0; --i) {
        int q = p + (waking ? 1 : -1) * i * 12;
        if (q < 605 || (i && (q >= 858 || p >= 886))) continue;
        int x = tween(s.online ? 41 : 47, 18, q, 605, 660) + tween(0, 102, q, 660, 848);
        int y = tween(s.online ? 110 : 170, 45, q, 605, 756) - tween(0, 3, q, 756, 848);
        int shine = tween(0, 256, q, 605, 677) - tween(0, 110, q, 950, 1000);
        if (i) {
            int v = wave(i * 157 + p, 530, 2);
            sparkle(x, y + v, i < 4 ? 1 : 0, mix(0x67424b, 0xffdfa4, shine * (8 - i) / 8));
        } else if (shine) {
            int r = tween(1, 4, q, 605, 769) + tween(0, 5, q, 769, 858) - tween(0, 9, q, 858, 1000);
            Color hot = mix(0, 0xfffbc4, shine);
            Color rim = mix(0, 0xff934e, shine);
            if (r > 2) {
                sparkle(x, y, r, rim);
                sparkle(x, y, r - 2, hot);
                for (int dx : {-1, 1})
                    for (int dy : {-1, 1})
                        if (r >= 5) px(x + dx * (r / 2), y + dy * (r / 2), rim);
            } else
                sparkle(x, y, r, hot);
        }
    }
}

static void dreams(int x, int y, int p) {
    for (int i = 0; i < 2; ++i) {
        int q = p - i * 88;
        if (q < 558 || q >= 810) continue;
        int u = x + tween(0, 6, q, 558, 790), v = y - tween(0, 18, q, 558, 810);
        int size = q > 644 ? 4 : 3;
        Color c = q > 740 ? 0x91b9c3 : 0xffdfac;
        box(u, v, size + 1, 1, c);
        line(u, v + size, u + size, v, c);
        box(u, v + size, size + 1, 1, c);
    }
}
} // namespace dusk

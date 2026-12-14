// Compare independent RGB565 rasters before laying them out or encoding video.
#include "../../shared/badge.cpp"
#include "mock.hpp"
#include <array>
#include <cassert>

namespace {
constexpr int width = 640, height = 480, interval = 50, frames = 3200 / interval;
constexpr Color amber = 0xffbd73, green = 0x67e7bf, rail = 0x34495c;
using Lcd = std::array<uint16_t, 240 * 320>;
struct Sample {
    Lcd full, retained;
    int first, end;
};
Sample take[frames];
uint16_t board[height][width];

int paint(Lcd &lcd, int first, int end, int strip) {
    int bytes = 0;
    for (int row = first; row < end; row += strip) {
        int n = std::min(strip, end - row);
        badge_render(lcd.data() + row * 240, row, n);
        bytes += n * 240 * sizeof(uint16_t);
    }
    return bytes;
}

void rect(int x, int y, int w, int h, Color c) {
    assert(x >= 0 && y >= 0 && x + w <= width && y + h <= height);
    for (int j = y; j < y + h; ++j) std::fill_n(board[j] + x, w, rgb(c));
}

void type(int x, int y, const char *str, Color c, int scale = 2) {
    for (; *str; ++str, x += 6 * scale) {
        if (*str == ',') {
            rect(x + 2 * scale, y + 5 * scale, 2 * scale, 2 * scale, c);
            rect(x + scale, y + 7 * scale, 2 * scale, scale, c);
            continue;
        }
        const char *g = glyph(*str);
        for (int j = 0; j < 7; ++j) {
            int bits = 16 * nib(g[2 * j]) + nib(g[2 * j + 1]);
            for (int k = 0; k < 5; ++k)
                if (bits & (16 >> k)) rect(x + k * scale, y + j * scale, scale, scale, c);
        }
    }
}

void panel(int left, const Lcd &lcd, int first, int end, int total, Color c, const char *title) {
    constexpr int y0 = 78;
    char buf[48];
    type(left, 49, title, cream);
    std::snprintf(buf, sizeof buf, "%d ROWS", end - first);
    type(left + 240 - labelW(buf, 2), 49, buf, c);

    // Keep the 20-row transfer markers entirely outside the LCD.
    for (int y = 0; y < 320; y += 20)
        rect(left + 253, y0 + y + 1, 5, 18, y >= first && y < end ? c : rail);
    rect(left + 246, y0 + end - 1, 19, 2, c);
    for (int y = -5; y < 325; ++y) {
        for (int x = -5; x < 245; ++x) {
            int dx = std::max({29 - x, x - 210, 0}), dy = std::max({29 - y, y - 290, 0});
            int r2 = dx * dx + dy * dy;
            if (r2 > 35 * 35) continue;
            auto &p = board[y0 + y][left + x];
            if (r2 <= 30 * 30 && x >= 0 && x < 240 && y >= 0 && y < 320)
                p = lcd[y * 240 + x];
            else if (r2 <= 32 * 32) p = rgb(0x030c15);
            else p = rgb(y < 20 ? 0x8194a2 : y < 160 ? 0x40566c : 0x283f54);
        }
    }
    std::snprintf(buf, sizeof buf, "%d,%03d,%03d B", total / 1000000, total / 1000 % 1000, total % 1000);
    type(left, 417, buf, c);
    type(left + 182, 417, "TOTAL", pale);
}
} // namespace

int main() {
    Demo d;
    d.boats = 4;
    d.init();
    d.run(0);
    d.run(1200);
    ++d.boats;
    d.update(1500);
    if (!badge_receive(1500, "E2,1")) return 1;
    int matched = 0, full = 0, partial = 0, shortened = 0;
    for (int i = 0; i < frames; ++i) {
        auto &f = take[i];
        if (!badge_tick(1500 + interval * i, &f.first, &f.end) || f.first || f.end != (i ? 220 : 320)) {
            std::fprintf(stderr, "Unexpected refresh at frame %d: [%d,%d)\n", i + 1, f.first, f.end);
            return 1;
        }
        f.full.fill(0xbada);
        if (i) f.retained = take[i - 1].retained;
        full += paint(f.full, 0, 320, 13);
        partial += paint(f.retained, f.first, f.end, 20);
        shortened += f.end < 320;
        if (std::memcmp(f.full.data(), f.retained.data(), f.full.size() * sizeof(uint16_t))) {
            auto pos = std::mismatch(f.full.begin(), f.full.end(), f.retained.begin()).first - f.full.begin();
            std::fprintf(stderr, "Frame %d differs at (%d,%d)\n", i + 1, int(pos % 240), int(pos / 240));
            return 1;
        }
        ++matched;
    }
    double saving = 100.0 * (full - partial) / full;
    std::fprintf(stderr, "%d/%d identical. %d x 320 rows + %d x 220 rows. RGB565 %d -> %d B (-%.2f%%)\n",
                 matched, frames, frames - shortened, shortened, full, partial, saving);

    char buf[48];
    rect(0, 0, width, height, 0x0c1928);
    for (int k = 0; k < 5; ++k) rect(40 + k * 2, 19 + 2 * k, 3, 3, green);
    for (int k = 0; k < 9; ++k) rect(48 + k * 2, 27 - 2 * k, 3, 3, green);
    std::snprintf(buf, sizeof buf, "%d/%d PIXEL MATCH", matched, frames);
    type(78, 10, buf, cream, 3);
    std::snprintf(buf, sizeof buf, "-%.1f%% BYTES", saving);
    type(600 - labelW(buf, 2), 14, buf, green);
    rect(32, 39, 576, 1, rail);
    for (int i = 0; i < frames; ++i) {
        const auto &f = take[i];
        rect(0, 40, width, 401, 0x0c1928);
        panel(40, f.full, 0, 320, full, amber, "FULL");
        panel(360, f.retained, f.first, f.end, partial, green, "PARTIAL");
        rect(32, 441, 576, 39, 0x142637);
        std::snprintf(buf, sizeof buf, "FRAME %02d", i + 1);
        type(40, 453, buf, cream);
        for (int k = 0; k < frames; ++k) rect(149 + k * 7, 455, 5, 10, k <= i ? green : rail);
        if (std::fwrite(board, sizeof board, 1, stdout) != 1) return 1;
    }
}

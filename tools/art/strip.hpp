#pragma once
#include "mock.hpp"
#include <array>

// Four native LCD captures. The enamel tabs and recessed metal lip lie
// outside the R30 glass. No annotations or image adjustments inside it.
struct Strip {
    static constexpr int width = 1032, height = 344;
    std::array<uint16_t, width * height> board;
    unsigned filled = 0;

    Strip() { board.fill(rgb(0x0e1b29)); }

    void capture(int slot, const Demo &d, Color accent) {
        if (slot < 0 || slot >= 4 || (filled & (1u << slot))) std::abort();
        filled |= 1u << slot;
        const int left = 12 + 256 * slot;
        for (int y = -5; y < 325; ++y) {
            for (int x = -5; x < 245; ++x) {
                const int dx = std::max({29 - x, x - 210, 0}), dy = std::max({29 - y, y - 290, 0});
                const int r2 = dx * dx + dy * dy;
                if (r2 > 35 * 35) continue;
                auto &dst = board[(12 + y) * width + left + x];
                if (r2 <= 30 * 30 && x >= 0 && x < 240 && y >= 0 && y < 320)
                    dst = d.frame[y * 240 + x];
                else if (r2 <= 32 * 32) dst = rgb(0x030c15);
                else if (y < 0 && x >= 105 && x < 135) dst = rgb(accent);
                else if (r2 <= 34 * 34) dst = rgb(y < 160 ? 0x3a5164 : 0x1c3041);
                else dst = rgb(y < 30 ? 0x8194a2 : 0x293f51);
            }
        }
    }

    bool save(const char *path) const {
        if (filled != 15) return false;
        FILE *out = std::fopen(path, "wb");
        if (!out) return false;
        const auto n = std::fwrite(board.data(), sizeof(uint16_t), board.size(), out);
        return !std::fclose(out) && n == board.size();
    }
};

// Fail media generation if a partial update leaves any stale LCD pixels.
inline bool matchesDisplay(const Demo &d, int t) {
    std::array<uint16_t, 240 * 13> strip;
    for (int y = 0; y < 320; y += 13) {
        const int n = std::min(13, 320 - y);
        strip.fill(0xbada);
        badge_render(strip.data(), y, n);
        if (std::memcmp(d.frame + y * 240, strip.data(), n * 240 * sizeof(uint16_t))) {
            const auto offset = std::mismatch(strip.begin(), strip.begin() + n * 240, d.frame + y * 240).first - strip.begin();
            std::fprintf(stderr, "LCD mismatch at %d ms at (%d,%d)\n", t, int(offset % 240), y + int(offset / 240));
            return false;
        }
    }
    return true;
}

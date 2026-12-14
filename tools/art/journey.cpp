// One continuous 20 Hz run. Observe the private state only to check that
// the two holds open and leave Settings; all input goes through the device API.
#include "mock.hpp"
#include "../../shared/badge.cpp"
#include <array>

extern "C" int journey_sound(const char *path, const uint8_t *cues, int frames);

namespace {
constexpr int step = 50, frames = 13000 / step, start = 600;
static_assert(kPortalMs == 8600 && kFirstStop == 1950 && kStopMs == 1900 && kReturn == 7650);

// Complete LCD captures in recessed, colour-coded bezels. All borders
// lie outside the actual R30 display mask.
constexpr int width = 1032, height = 344;
uint16_t board[height][width];

void capture(const Demo &d, int slot) {
    const int left = 12 + 256 * slot;
    constexpr Color accent[] = {coral, mint, 0xffae65, 0x8cc9ff};
    for (int y = -5; y < 325; ++y) {
        for (int x = -5; x < 245; ++x) {
            const int dx = std::max({29 - x, x - 210, 0}), dy = std::max({29 - y, y - 290, 0});
            const int r2 = dx * dx + dy * dy;
            if (r2 > 35 * 35) continue;
            auto &dst = board[12 + y][left + x];
            if (r2 <= 30 * 30 && x >= 0 && x < 240 && y >= 0 && y < 320)
                dst = d.frame[y * 240 + x];
            else if (r2 <= 32 * 32) dst = rgb(0x030c15);
            else if (y < 0 && x >= 105 && x < 135) dst = rgb(accent[slot]);
            else if (r2 <= 34 * 34) dst = rgb(y < 160 ? 0x3a5164 : 0x1c3041);
            else dst = rgb(y < 30 ? 0x8194a2 : 0x293f51);
        }
    }
}
} // namespace

int main(int argc, char **argv) {
    if (argc != 3) return 1;
    for (auto &row : board) std::fill_n(row, width, rgb(0x0e1b29));
    std::array<uint8_t, frames> cues{};
    Demo d;
    d.init();
    d.run(0);
    d.run(1200); // Let the initial connection finish before recording.
    if (!badge_receive(1200, "C2,1,0,3,1")) return 1;
    const auto prefs = badge_prefs();
    for (int i = 0; i < frames; ++i) {
        int t = i * step;
        uint32_t now = 1200 + t;
        switch (t) {
        case start - 150:
        case 9750:
        case 11300: badge_key(now, 1, 1); break;
        case start:
        case 10500:
        case 12050: badge_key(now, 1, 0); break;
        }
        d.run(now);
        cues[i] = uint8_t(badge_sound());
        bool travelling = t >= start && t < start + 8600;
        bool settings = t >= 10300 && t < 11850;
        if ((s.act == Act::portal) != travelling || s.page != (settings ? 0 : -1) ||
            s.menu != Menu::Settings || badge_prefs() != prefs || badge_mic()) {
            std::fprintf(stderr, "Unexpected journey or key state at %d ms\n", t);
            return 1;
        }
        switch (t - start) {
        case 1000: capture(d, 0); break;
        case 1950 + 300: capture(d, 1); break;
        case 3850 + 300: capture(d, 2); break;
        case 5750 + 300: capture(d, 3); break;
        }
        d.write();
    }
    if (cues[start / step] != 2 || cues[(start + 1950) / step] != 7 || cues[(start + 3850) / step] != 8 ||
        cues[(start + 5750) / step] != 9 || cues[(start + 7650) / step] != 1)
        return 1;
    FILE *image = std::fopen(argv[1], "wb");
    if (!image || !std::fwrite(board, sizeof board, 1, image) || std::fclose(image)) return 1;
    return journey_sound(argv[2], cues.data(), frames);
}

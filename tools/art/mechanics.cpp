// One 20 Hz take of the shared renderer. The stills are sampled from the same
// retained LCD image; the only synthetic inputs are the public events and wind.
#include "mock.hpp"
#include <array>

extern "C" int mechanics_score(const char *path, const uint8_t *cues, int frames);

namespace {
constexpr int frame_ms = 50, frames = 20000 / frame_ms;
constexpr int width = 1032, height = 344;
uint16_t plate[height][width];

constexpr uint16_t rgb(unsigned c) {
    return uint16_t((c >> 8 & 0xf800) | (c >> 5 & 0x7e0) | (c >> 3 & 31));
}

// A two-tone machined lip around each complete 240 x 320 display. Follow
// the LCD's 30-pixel corner mask so the plate shows through its cutouts.
void still(const Demo &d, int slot) {
    const int left = 12 + 256 * slot;
    for (int y = -5; y < 325; ++y) {
        for (int x = -5; x < 245; ++x) {
            int dx = std::max({29 - x, x - 210, 0}), dy = std::max({29 - y, y - 290, 0});
            int r2 = dx * dx + dy * dy;
            if (r2 > 35 * 35) continue;
            auto &p = plate[12 + y][left + x];
            if (r2 <= 30 * 30 && x >= 0 && x < 240 && y >= 0 && y < 320)
                p = d.frame[y * 240 + x];
            else if (r2 <= 32 * 32) p = rgb(0x030c15);
            else if (r2 <= 34 * 34) p = rgb(y < 160 ? 0x3a5164 : 0x1c3041);
            else p = rgb(y < 30 ? 0x8194a2 : 0x293f51);
        }
    }
}

void event(uint32_t now, const char *message) {
    if (!badge_receive(now, message)) std::abort();
}

int wind(int t) {
    // Three tapered gusts after the microphone's noise-floor calibration.
    auto gust = [t](int center, int power) { return std::max(0, power - std::abs(t - center) / 6); };
    return std::max({gust(13100, 48), gust(13850, 74), gust(14850, 93)});
}
} // namespace

int main(int argc, char **argv) {
    if (argc != 3) return 1;
    for (auto &row : plate) std::fill_n(row, width, rgb(0x0e1b29));
    std::array<uint8_t, frames> cues{};
    Demo d;
    d.hour = 6;
    d.jobs = 0;
    d.boats = 4;
    d.init();
    event(0, "C2,1,0,3,1"); // Enable the same sound preference as the physical badge.
    for (int i = 0; i < frames; ++i) {
        const uint32_t m = i * frame_ms;
        switch (m) {
        case 1500:
            d.jobs = 1;
            d.update(m);
            event(m, "E2,4");
            break;
        case 3000:
            d.hour = 14;
            d.jobs = 2;
            d.update(m);
            event(m, "E2,4");
            break;
        case 4500:
            d.jobs = 1;
            ++d.boats;
            d.update(m);
            event(m, "E2,1");
            break;
        case 5500:
            d.hour = 17;
            d.update(m);
            break;
        case 8000:
            d.jobs = 0;
            d.update(m);
            event(m, "E2,2");
            break;
        case 10000:
            d.hour = 22;
            d.update(m);
            break;
        case 10500:
            d.online = false;
            d.update(m);
            break;
        case 12000: badge_key(m, 0, 1); break;
        case 12700: badge_key(m, 0, 0); break;
        }
        badge_sensors(d.battery, 0, 0, wind(int(m)));
        d.run(m);
        cues[i] = uint8_t(badge_sound());
        if (badge_mic() && cues[i]) return 1;
        switch (m) {
        case 2400: still(d, 0); break;
        case 5050: still(d, 1); break;
        case 6700: still(d, 2); break;
        case 17950: still(d, 3); break;
        }
        d.write();
    }
    for (int start : {4500, 15550}) {
        if (cues[start / frame_ms] != 3 || cues[(start + 1800) / frame_ms] != 4 ||
            cues[(start + 2300) / frame_ms] != 5 || cues[(start + 2900) / frame_ms] != 6)
            return 1;
    }
    FILE *sheet = std::fopen(argv[1], "wb");
    if (!sheet || !std::fwrite(plate, sizeof plate, 1, sheet) || std::fclose(sheet)) return 1;
    return mechanics_score(argv[2], cues.data(), frames);
}

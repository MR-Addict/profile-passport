// Reveal the hidden trip through the same card and button inputs as the badge.
#include "../../shared/badge.cpp"
#include "strip.hpp"

extern "C" int journey_sound(const char *path, const uint8_t *cues, int frames);

int main(int argc, char **argv) {
    if (argc != 3) return 1;
    constexpr int step = 50, frames = 13000 / step, start = 2650;
    static Strip stops;
    std::array<uint8_t, frames> cues{};
    Demo d;
    d.jobs = 0;
    d.init();
    d.run(0);
    d.run(1200);
    if (!badge_receive(1200, "C2,1,0,3,1")) return 1;
    const auto prefs = badge_prefs();
    for (int i = 0; i < frames; ++i) {
        const int t = i * step;
        const uint32_t now = 1250 + t;
        switch (t) {
        case 400: badge_key(now, 1, 1); break;
        case 550: badge_key(now, 1, 0); break;
        case 2000:
        case 2250:
        case 2500: badge_key(now, 2, 1); break;
        case 2150:
        case 2400:
        case start: badge_key(now, 2, 0); break;
        }
        if (d.run(now) && !matchesDisplay(d, t)) return 1;
        cues[i] = uint8_t(badge_sound());
        const int elapsed = t - start;
        const bool travelling = elapsed >= 0 && elapsed < int(kPortalMs);
        if ((s.act == Act::portal) != travelling || (t == 1900 && !s.card) ||
            s.page >= 0 || s.reveal || badge_prefs() != prefs || badge_mic()) {
            std::fprintf(stderr, "Unexpected card or journey state at %d ms\n", t);
            return 1;
        }
        switch (elapsed) {
        case 1000: stops.capture(0, d, coral); break;
        case kFirstStop + 300: stops.capture(1, d, mint); break;
        case kFirstStop + kStopMs + 300: stops.capture(2, d, 0xffae65); break;
        case kFirstStop + 2 * kStopMs + 300: stops.capture(3, d, 0x8cc9ff); break;
        }
        d.write();
    }
    if (std::ferror(stdout) || !stops.save(argv[1])) return 1;
    return journey_sound(argv[2], cues.data(), frames);
}

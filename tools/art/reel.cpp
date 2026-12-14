// One continuous 20 Hz take. Only the public buttons, snapshots and events
// direct the renderer. The galleries use unmodified frames from this take.
#include "../../shared/badge.cpp"
#include "strip.hpp"

extern "C" int reel_score(const char *path, const uint8_t *cues, int frames);

int main(int argc, char **argv) {
    if (argc != 4) return 1;
    constexpr int step = 50, frames = 20000 / step;
    std::array<uint8_t, frames> cues{};
    static Strip moods, scenes;
    Demo d;
    d.hour = 6;
    d.jobs = 0;
    d.completed = 2;
    d.init();
    d.run(0);
    d.run(1200);
    if (!badge_receive(1200, "C2,1,0,3,1")) return 1;
    for (int i = 0; i < frames; ++i) {
        const int t = i * step;
        const uint32_t now = 5600 + t; // Align the last still with the coffee sip.
        switch (t) {
        case 850: badge_key(now, 2, 1); break;
        case 1000: badge_key(now, 2, 0); break;
        case 3000:
            d.hour = 14;
            d.update(now);
            break;
        case 4000:
            if (!badge_receive(now, "E2,3")) return 1;
            break;
        case 7350: badge_key(now, 0, 1); break;
        case 7500:
            d.jobs = 1;
            d.update(now);
            badge_key(now, 0, 0);
            break;
        case 9000:
            d.hour = 17;
            d.jobs = 0;
            ++d.completed;
            d.update(now);
            if (!badge_receive(now, "E2,1")) return 1;
            break;
        case 12350:
        case 16850:
        case 19100: badge_key(now, 0, 1); break;
        case 12500:
        case 19250: badge_key(now, 0, 0); break;
        case 13850:
        case 16050: badge_key(now, 1, 1); break;
        case 14000:
        case 16200: badge_key(now, 1, 0); break;
        case 17000:
            d.hour = 22;
            d.update(now);
            badge_key(now, 0, 0);
            break;
        }
        if (d.run(now) && !matchesDisplay(d, t)) return 1;
        cues[i] = uint8_t(badge_sound());
        if (badge_mic() || s.reveal || s.page >= 0) return 1;
        if (s.count != d.completed || (s.act == Act::letter) != (t >= 4000 && t < 7200) ||
            (s.act == Act::award) != (t >= 9000 && t < 12200)) {
            std::fprintf(stderr, "Unexpected event or completion count at %d ms\n", t);
            return 1;
        }
        switch (t) {
        case 600:
        case 8500:
        case 13500:
        case 18300: moods.capture(s.mood, d, moodInk[s.mood]); break;
        case 1700:
            if (s.act != Act::wave) return 1;
            scenes.capture(0, d, mint);
            break;
        case 5150: scenes.capture(1, d, 0x8cc9ff); break;
        case 15250:
            if (!s.card) return 1;
            scenes.capture(2, d, coral);
            break;
        case 11150: scenes.capture(3, d, 0xffae65); break;
        }
        d.write();
    }
    if (s.card || s.mood || std::ferror(stdout) || !moods.save(argv[1]) || !scenes.save(argv[2])) return 1;
    return reel_score(argv[3], cues.data(), frames);
}

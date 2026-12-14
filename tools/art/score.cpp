// 一纸初光 / First Light, Folded
// Original 20-second miniature for music box, felt keys, chip and paper.
// c++ -O2 -std=c++17 tools/art/score.cpp -o out/score
// out/score > out/score.raw          PCM signed 16-bit LE, stereo, 48000 Hz
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <vector>

namespace {
constexpr int rate = 48000, samples = 20 * rate;
constexpr double tau = 6.283185307179586, beat = 60. / 96.;
struct Stereo {
    double l = 0, r = 0;
    void add(double a, double b) { l += a; r += b; }
};
Stereo dry[samples], room[samples];

double hz(int key) { return 440. * std::exp2((key - 69) / 12.); }
double ramp(double x) {
    x = std::clamp(x, 0., 1.);
    return x * x * (3. - 2. * x);
}
double noise() {
    static uint32_t seed = 0x4341454c;
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return seed / 2147483648. - 1.;
}

// Equal-power placement with a separate ambience send per instrument.
// Tiny attacks/tails protect even the shortest foley cues from sample clicks.
template<class V>
void play(double time, double duration, double level, double pan, double send, V voice,
          double travel = 0.) {
    int start = std::lround(time * rate);
    int n = std::min(int(std::lround(duration * rate)), samples - start);
    const double l = std::cos((pan + 1) * tau / 8), r = std::sin((pan + 1) * tau / 8);
    double dl = std::cos((pan + travel + 1) * tau / 8) - l;
    double dr = std::sin((pan + travel + 1) * tau / 8) - r;
    for (int i = 0; i < n; ++i) {
        double t = i / double(rate), p = ramp(t / duration);
        double amp = level * voice(t) * ramp(t * 2700) * ramp((duration - t) * 85);
        const double a = amp * (l + dl * p), b = amp * (r + dr * p);
        dry[start + i].add(a, b);
        room[start + i].add(a * send, b * send);
    }
}

// Plucked metal tines. Damp the higher modes early, leaving a nearly pure
// singing fundamental and a faint, slowly beating sympathetic tine.
void tine(double time, int note, double hold, double amp, double pan) {
    double w = tau * hz(note);
    play(time, hold + 1., amp, pan, .46, [=](double t) {
        double p = w * t + .05 * (1 - std::exp(-110 * t));
        double env = (1 - std::exp(-570 * t)) * std::exp(-1.25 * t - 7 * std::max(t - hold, 0.));
        double body = .85 * std::sin(p) + .15 * std::sin(p * 1.0016 + .12);
        double sheen = .23 * std::sin(2.011 * p) * std::exp(-4 * t)
                     + .115 * std::sin(3.86 * p) * std::exp(-10 * t)
                     + .055 * std::sin(5.26 * p) * std::exp(-26 * t);
        return env * (body + sheen + .042 * noise() * std::exp(-440 * t));
    });
}

// Felt hammers and resonant wooden keys beneath the tines.
void felt(double time, int note, double length, double amp, double pan) {
    double w = tau * hz(note);
    play(time, length + .62, amp, pan, .27, [=](double t) {
        double p = w * t;
        double tail = std::exp(-1.8 * t - 9 * std::max(0., t - length));
        return ramp(t / .009) * tail * (std::sin(p + .11 * std::sin(2.001 * p))
             + .28 * std::sin(2.003 * p) * std::exp(-2 * t)
             + .12 * std::sin(3.014 * p) * std::exp(-9 * t));
    });
}

// A low, rounded pulse. Limited harmonics keep the small chip voice soft.
void chip(double time, int note, double length, double amp, double pan, double slide = 0) {
    double w = tau * hz(note);
    play(time, length + .24, amp, pan, .39, [=](double t) {
        double p = w * t + .03 * std::sin(31 * t) + w * slide * .04 * (1 - std::exp(-25 * t));
        double tone = std::sin(p) + .14 * std::sin(2 * p) - .18 * std::sin(3 * p)
                    + .061 * std::sin(5 * p) - .023 * std::sin(7 * p);
        return tone * ramp(t / .013) * std::exp(-1.4 * t - 21 * std::max(0., t - length));
    });
}
void bass(double time, int note, double length, double amp) {
    double w = tau * hz(note);
    play(time, length + .31, amp, 0., .046, [=](double t) {
        double p = w * t + .19 * (1 - std::exp(-70 * t));
        double body = std::sin(p) + .36 * std::sin(2 * p) + .13 * std::sin(3 * p) * std::exp(-3 * t);
        return body * ramp(t / .022) * std::exp(-.76 * t - 17 * std::max(t - length, 0.));
    });
}

// Each part has its own slow drift. The alternating placements keep both
// sides harmonically complete, even on a single small loudspeaker.
void halo(double time, int note, double length, double amp, double pan) {
    double w = tau * hz(note), phase = note * .78;
    play(time, length + .54, amp, pan, .55, [=](double t) {
        double p = w * t + phase + .26 * std::sin(4.8 * t + phase);
        double body = .62 * std::sin(p) + .38 * std::sin(p * 1.0032)
                    + .14 * std::sin(2.001 * p + .4 * std::sin(3.6 * t));
        return body * ramp(t / .3) * (1 - ramp((t - length + .14) / .68));
    });
}

struct Bar { double at, beats; int root, fifth; std::array<int, 4> notes; };
constexpr Bar changes[] = {
    { 0,   4,   38, 45, {57, 61, 64, 66}}, // Dmaj9
    { 4,   4,   37, 40, {57, 59, 64, 69}}, // Aadd9/C#
    { 8,   4,   35, 42, {54, 57, 62, 66}}, // Bm7
    {12,   2.5, 31, 38, {55, 59, 62, 66}}, // Gmaj7, first lantern
    {14.5, 2.5, 34, 41, {55, 58, 62, 64}}, // Gm6/Bb, dusk
    {17,   3,   30, 38, {57, 62, 64, 66}}, // Dadd9/F#
    {20,   3,   31, 40, {59, 62, 64, 66}}, // Em9/G
    {23,   3,   33, 40, {57, 61, 64, 68}}, // Amaj7
    {26,   2,   33, 40, {55, 59, 61, 64}}, // A9
    {28,   4,   38, 45, {54, 57, 59, 64}}, // D6/9
};
void accompaniment() {
    constexpr double seats[4] = {-.58, .46, -.24, .66};
    constexpr int pattern[8] = {0, 1, 3, 2, 1, 0, 2, 3};
    for (const auto &bar : changes) {
        const double a = bar.at * beat, span = bar.beats * beat;
        const bool ending = bar.at == 28, portal = bar.beats == 3;
        bass(a, bar.root, ending ? 1.48 : .53 * span, bar.at == 0 ? .125 : .161);
        if (bar.beats > 2 && !ending) {
            bass(a + span * .61, bar.fifth, .22 * span, .082);
        }
        for (int i = 0; i < 4; ++i)
            halo(a + .018 * i, bar.notes[i], ending ? 1.85 : span, portal ? .054 : .043, seats[i]);
        for (int i = 0; i < bar.beats * 2; ++i) {
            if (ending && i >= 4) break;
            if (i == 3 && bar.at == 8) continue; // a breath for the paper catch
            int k = pattern[i];
            double delay = i % 2 ? .021 : .006;
            double start = a + (ending ? .118 : beat / 2) * i + delay;
            felt(start, bar.notes[k] - (i == 0 ? 12 : 0), ending ? 1.34 : .67,
                 i % 2 ? .064 : .084, seats[k] * .61);
            if (portal && i % 2) chip(start, bar.notes[k] + 12, .12, .026, -seats[k]);
        }
    }
}
void melody() {
    // The four notes F# A E D are the signature. The three journeys move
    // this shape upwards by step, switching from four to three beats per bar.
    struct Note { double at; int key; double length, level; };
    constexpr Note line[] = {
        { .27,66,.44,.136}, { .91,69,.5,.157}, {1.73,76,.77,.172}, {2.75,74,.93,.179},
        {4.00,71,.53,.175}, {4.52,76,.64,.174}, {5.42,73,.53,.149}, {6.13,78,.76,.162},
        {7.25,81,.51,.134}, {8.00,78,1.12,.177}, {9.46,74,.45,.135}, {10.15,71,.64,.161},
        {11.25,69,.41,.129}, {12,71,.68,.168}, {12.71,74,.43,.132}, {13.28,78,1.08,.184},
        {14.5,76,.8,.154}, {15.54,70,.47,.143}, {16.18,69,.52,.132},
        {17,66,.44,.16}, {17.5,69,.43,.143}, {18.26,76,.65,.168}, {19.1,74,.64,.148},
        {20,67,.45,.148}, {20.5,71,.44,.139}, {21.26,78,.64,.155}, {22.1,76,.67,.147},
        {23,69,.45,.174}, {23.5,73,.41,.154}, {24.26,80,.63,.148}, {25.1,78,.65,.17},
        {26.12,76,.38,.17}, {26.65,73,.48,.149}, {27.28,69,.38,.137}, {28.48,74,1.65,.216}
    };
    for (const Note &n : line) {
        double t = n.at * beat;
        double pan = .105 * std::sin(n.at * 1.3);
        tine(t, n.key, n.length, n.level, pan);
        // The answer comes from across the water at a dotted-eighth delay.
        if (n.at < 27)
            tine(t + beat * .75, n.key, .38, .016, n.key % 2 ? -.72 : .71);
    }
    // Small answering phrases at the same pitches as the interface sounds.
    chip(1.27, 57, .26, .056, .23);
    chip(1.64, 61, .36, .046, .36);
    chip(2.50, 71, .13, .073, -.24);
    chip(2.64, 76, .18, .063, -.11);
    for (int i = 0; i < 4; ++i) {
        constexpr int ascent[] = {64, 69, 71, 76};
        chip(3.38 + i * .313, ascent[i], .16, .048, -.42 + i * .24, -.015);
    }
    chip(5.08, 62, .54, .065, .24);
    chip(5.64, 66, .32, .055, .19);
    chip(7.39, 62, .45, .044, -.37);
    chip(8.31, 71, .29, .052, .25);
    tine(8.355, 83, .64, .063, .31);
    chip(9.28, 67, .34, .045, .43);
    chip(9.76, 64, .57, .049, .17);
    chip(13.61, 59, .53, .048, -.41);
    chip(14.02, 62, .34, .045, -.26);
    tine(15.20, 81, .38, .043, -.39);
    chip(16.40, 69, .117, .068, -.36, -.07);
    chip(16.60, 73, .164, .060, -.24, -.04);
    felt(17.74, 66, 1.15, .115, -.22);
    tine(17.89, 81, .82, .051, .32);
    tine(18.18, 78, .79, .055, -.37);
    chip(17.80, 62, .67, .045, .02);
}

// Noise passes through two one-pole filters. The difference gives a soft,
// band-limited texture whose spectral centre follows a passing object.
struct Texture {
    double a = 0, b = 0;
    double band(double low, double high) {
        double x = noise();
        a += high * (x - a);
        b += low * (a - b);
        return a - b;
    }
};
void air(double time, double duration, double amp, double pan, double travel, double brightness) {
    Texture wind;
    play(time, duration, amp, pan, .53, [&](double t) {
        double p = t / duration, h = std::sin(tau * .5 * p);
        double swell = h * h * (1.25 - .5 * p);
        return swell * wind.band(.015 + .036 * h, .052 + brightness * h);
    }, travel);
}
void paper(double time, double length, double amp, double pan) {
    Texture crease;
    play(time, length, amp, pan, .17, [&](double t) {
        double p = t / length;
        double ripple = .7 + .2 * std::sin(180 * t) + .1 * std::sin(344 * t);
        double envelope = ramp(p * 10) * (1 - ramp((p - .36) / .64));
        return envelope * ripple * crease.band(.18, .42 + .2 * p);
    }, .15);
}
void key(double time, double amp, double pan, double pitch) {
    Texture switchNoise;
    play(time, .11, amp, pan, .15, [&](double t) {
        double p = tau * pitch * t;
        double tap = .7 * std::sin(p) + .36 * std::sin(p * 1.75) + .15 * std::sin(p * 3.19);
        return tap * std::exp(-123 * t) + 1.4 * switchNoise.band(.11, .58) * std::exp(-235 * t);
    });
    play(time + .049, .063, amp * .33, pan, .1, [=](double t) {
        return std::sin(tau * pitch * 1.43 * t) * std::exp(-162 * t);
    });
}
void drop(double time, double from, double to, double length, double amp, double pan) {
    play(time, length, amp, pan, .46, [=](double t) {
        double k = 5. / length;
        double phase = tau * (to * t + (from - to) * (1 - std::exp(-k * t)) / k);
        return ramp(t / .004) * std::sin(phase) * std::exp(-k * t);
    });
}
void portal(double time, int note, int kind) {
    const bool under = kind == 1;
    const double sign = under ? -1. : 1.;
    air(time - .56, .92, under ? .15 : .108, -.57 * sign, 1.08 * sign, under ? .058 : .2);
    // A reversed fifth opens just before each crossing, then melts into a
    // different chord. The underwater pass leaves only the lower partials.
    for (int i = 0; i < 2; ++i) {
        const double w = tau * hz(note + 7 * i);
        play(time - .48, .54, .052 - i * .013, sign * (.45 - i * .79), .62,
            [=](double t) {
                double p = w * t + .33 * std::sin(21 * t);
                return ramp(t / .49) * (1 - ramp((t - .445) / .095))
                     * (std::sin(p) + .17 * std::sin(2 * p));
            });
    }
    drop(time + .012, 156, 72, .33, .067, .03);
    if (under) {
        for (int i = 0; i < 8; ++i)
            drop(time + .075 + .135 * i + .047 * noise(), 345 + 102 * noise(),
                 715 + 208 * noise(), .15, .035 + .01 * noise(), .56 * noise());
    } else {
        tine(time + .09, note + 19, .46, .046, -.66 * sign);
        tine(time + .22, note + 24, .61, .034, .68 * sign);
    }
}
void effects() {
    // Uneven key press/release pairs, then a lower, heavier return key.
    for (double t : {.10,.212,.309,.48,.567,.827,.93,1.122,1.195,1.31,1.581,1.70,
                     1.795,1.86,2.077,2.186})
        key(t, .064 + .015 * noise(), .23 * noise(), 422 + 97 * noise());
    key(2.393, .112, .15, 260);
    paper(2.53, .145, .105, -.55);
    paper(2.77, .208, .071, -.35);
    air(2.54, 1.17, .10, -.67, 1.04, .14);
    air(3.58, 1.65, .111, .64, -1.1, .11);
    air(4.70, .54, .104, -.64, .92, .27);
    drop(5., 634, 247, .155, .076, -.15);
    paper(5.84, .156, .167, .175);
    key(5.905, .073, .14, 302);
    paper(6.06, .178, .125, -.16);
    paper(6.38, .201, .138, .055);
    paper(6.79, .234, .108, -.17);
    air(7.17, .69, .121, .04, .47, .17);
    drop(7.30, 157, 375, .23, .093, .02);
    drop(7.386, 427, 818, .124, .056, .18);
    drop(7.521, 325, 651, .131, .04, .34);
    drop(8.296, 420, 986, .084, .041, .25);
    air(8.89, 1.32, .069, .33, -.80, .063);
    portal(17 * beat, 57, 0);
    portal(20 * beat, 55, 1);
    portal(23 * beat, 57, 2);
    air(16.29, .51, .051, -.54, .47, .147);
    paper(17.63, .24, .052, -.06);
}

// Eight mutually diffusing delay lines with a lightly damped high end.
// Orthogonal feedback retains a small stereo room without ringing metallically.
void space() {
    constexpr std::array<int, 8> lengths = {1301, 1699, 1931, 2153, 2441, 2711, 2969, 3163};
    std::array<std::vector<double>, 8> delay;
    double damp[8]{}, gain[8]{};
    for (int i = 0; i < 8; ++i) {
        delay[i].resize(lengths[i]);
        gain[i] = std::pow(.001, lengths[i] / (rate * 1.62));
    }
    for (int n = 0; n < samples; ++n) {
        double reflected = 0;
        for (int i = 0; i < 8; ++i) {
            double d = delay[i][n % lengths[i]];
            damp[i] += .44 * (d - damp[i]);
            reflected += damp[i] * .25;
        }
        for (int i = 0; i < 8; ++i) {
            double src = (i & 1) ? room[n].r : room[n].l;
            delay[i][n % lengths[i]] = ((i & 2) ? -src : src) + gain[i] * (reflected - damp[i]);
        }
        double l = damp[0] - damp[3] + damp[4] + damp[6];
        double r = damp[1] - damp[2] + damp[5] + damp[7];
        dry[n].add(.16 * l, .16 * r);
    }
}

// DC block, gently compress high crests, leave headroom for the video codec.
// Dither fades out with the final reverberation. Explicit byte order also
// keeps the stream identical on hosts with a different native byte order.
int writePcm() {
    Stereo slow{};
    double peak = 0;
    for (int i = 0; i < samples; ++i) {
        Stereo &v = dry[i];
        double t = i / double(rate);
        double fade = ramp(t / .04) * ramp((20. - t) / .57);
        slow.l += .0017 * (v.l - slow.l);
        slow.r += .0017 * (v.r - slow.r);
        v.l = fade * std::tanh(1.33 * (v.l - slow.l));
        v.r = fade * std::tanh(1.33 * (v.r - slow.r));
        peak = std::max({peak, std::abs(v.l), std::abs(v.r)});
    }
    double gain = std::min(1., .766 / std::max(.0001, peak));
    std::array<uint8_t, 4 * 4800> bytes{};
    for (int i = 0; i < samples; i += 4800) {
        size_t pos = 0;
        for (int j = i; j < i + 4800; ++j) {
            double scale = .5 * ramp(j / 480.) * ramp((samples - j) / 2400.);
            for (double value : {dry[j].l, dry[j].r}) {
                int pcm = int(std::lround(value * gain * 32767. + (noise() + noise()) * scale));
                bytes[pos++] = uint8_t(pcm & 255);
                bytes[pos++] = uint8_t((unsigned(pcm) >> 8) & 255);
            }
        }
        if (std::fwrite(bytes.data(), 1, pos, stdout) != pos) return 1;
    }
    return std::fflush(stdout) == 0 ? 0 : 1;
}
} // namespace
int main() {
    accompaniment();
    melody();
    effects();
    space();
    return writePcm();
}

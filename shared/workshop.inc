#include "machinery.inc"
#include "sea.inc"
#include "bench.inc"
#include "rest.inc"
static void micGauge() {
    cut(60, 32, 120, 27, 6, ink);
    box(86, 54, 82, 2, 0x344159);
    box(86, 54, 82 * s.energy / 100, 2, s.energy >= 95 ? 0xffb553 : mint);
    cut(70, 35, 6, 10, 2, coral);
    box(68, 44, 10, 2, cream);
    box(72, 46, 2, 5, cream);
    box(67, 41, 1, 4, cream);
    box(78, 41, 1, 4, cream);
    for (int k = 0; k < 21; k++) {
        int h = 1 + (k * 7 + s.now / 100) % 7 * s.wind / 100;
        box(86 + k * 4, 44 - h, 2, h * 2, k * 100 < 21 * s.wind ? mint : 0x506276);
    }
}
static void tideClock(int ms) {
    int x = 170, y = 146;
    cut(x - 13, y - 16, 27, 18, 3, ink);
    cut(x - 11, y - 14, 23, 13, 2, 0x354658);
    oval(x - 3, y - 8, 5, 5, 0x10172e);
    oval(x - 3, y - 8, 4, 4, 0x21628a);
    box(x - 5, y - 10, 2, 3, mint);
    line(x - 3, y - 6, x + 1, y - 8, 0xffda79);
    for (int j = 0; j < 3; j++)
        box(x + 4, y - 10 + j * 3, 2 + (ms / 900 + j) % 4, 1, 0xfbc478);
}
#include "journey.inc"
static void roomHeader() {
    if (top >= 30 || bottom <= 9) return;
    char tmp[8];
    clockText(tmp);
    label(23, 10, tmp, ink, 2);
    label(22, 9, tmp, cream, 2);
    bluetooth(181, 14);
    battery(195, 15, cream);
}
// The original tiny studio and skiff survive inside the hidden pass.
static void miniature(int phase, int t, int ms, int f) {
    int open = s.table.position(s.now), parallel = s.auxiliary.position(s.now);
    bool working = open >= 42;
    sea(phase, ms, 0);
    if (top < 220 && bottom > 40) {
        const int lift = f * 5 / 9;
        if (f < 35) rig::chassis(open, parallel, ms, phase, -1, 0);
        if (f < 82) {
            // Shelf bolted to a folding mast rather than floating over the desk.
            box(15, 83 + lift, 4, 69, ink);
            box(16, 83 + lift, 1, 66, 0x955d53);
            collection(86 + lift);
            // Padded seat, anodized steel foot, exposed cable.
            cut(61, 113 + lift, 59, 53, 9, ink);
            cut(63, 115 + lift, 55, 47, 8, 0x44354c);
            box(65, 123 + lift, 5, 23, 0x7f5162);
            int riser = 10 - open / 10;
            rig::piston(155, 154, 155, 127 + riser + lift, rig::alloy);
            monitor(135, 91 + riser + lift, 47, 47, ms, working);
            if (parallel > 0) {
                int py = 111 + lift - 29 * parallel / 100, px = 160 + 13 * parallel / 100;
                rig::piston(166, 127 + lift, px + 16, py + 12, rig::alloy);
                monitor(px, py, 34, 30, ms, working);
            } else if (top < 149 && bottom > 130)
                tideClock(ms);
            lamp(30, 157 + lift, s.power >= 0 && s.power < 20);
        }
        if (f >= 70) {
            // The folded workbench becomes a little sailing skiff.
            for (int i = 0; i < 22; i++) {
                box(17 + i * 2, 158 + i, 202 - i * 4, 1,
                    i < 3    ? 0xffd385
                    : i < 7  ? 0x913844
                    : i < 9  ? cream
                    : i < 16 ? 0x315272
                             : 0x15273e);
            }
            for (int x = 47; x < 198; x += 21) {
                oval(x, 170, 3, 3, ink);
                oval(x, 170, 2, 2, 0xffc262);
            }
            box(44, 181, 150, 1, 0x76bac1);
            box(55, 183, 50, 1, 0xc7eac9);
        } else {
            deck(f, working, ms, open, 0, parallel);
            if (f < 64) rig::fascia(open * (64 - f) / 64, ms, phase, 0, -1, 0);
        }
        if (f < 70) {
            batteryJar(210 - f / 3, 159 + f / 4, s.power, ms);
            cut(46, 146, 12, 13, 1, ink);
            box(47, 146, 10, 10, cream);
            box(48, 147, 8, 2, 0x74393b);
            box(57, 149, 4, 5, cream);
            box(57, 150, 3, 3, ink);
            for (int i = 0; i < 2; i++)
                line(49 + i * 4, 143, 47 + i * 4 + wave(ms, 900, 2), 137, 0xffe4bb);
        } else
            pack(156, 166);
        cael(94, 159, ms, 5, t, phase);
        yaya(f >= 70 ? 176 : 186, f >= 70 ? 140 : 154, ms, 5, t, 0);
        if (f >= 70) {
            line(40, 157, 40, 84, ink);
            line(41, 157, 41, 84, 0xffdf89);
            for (int k = 0; k < 23; k++) {
                int h = (24 - k) * 14 / 24;
                box(39 - k, 88 + wave(ms + 28 * k, 1200, 3), 1, h, k % 5 ? coral : 0xffaa60);
            }
            line(12, 156, 38, 102, ink);
            for (int k = 0; k < 52; k++)
                box(38 - k / 2, 104 + k, 1 + k / 2, 1, k >= 37 && k < 44 ? coral : k < 28 ? cream : 0xffd78d);
        }
    }
    roomHeader();
    wordmark();
}
#include "identity.inc"
static void workshop() {
    int t = int(s.now - s.start), ms = (int)(s.now % 86400000), phase = season();
    int f = s.online ? 0 : 100;
    if (s.act == Act::portal) {
        const int stage = portalStage(t);
        const int age = stage == 0 ? t : t - (kFirstStop + (stage - 1) * kStopMs);
        if (stage == 0)
            miniature(phase, t, ms, f);
        else if (stage < 4)
            postcard(stage, age);
        else {
            identity::front(phase, ms);
        }
#ifndef CAEL_BAKE
        if (stage < 4) {
            int poseTime = stage == 0 ? t : 1300;
            actor::Blocking hands = actor::direct(ms, 5, poseTime);
            int until = kFirstStop + stage * kStopMs - t;
            throughBadge(stage, phase, 49 + hands.propX, 61 + hands.propY, until, age);
        }
#endif
        if (t >= kReturn - 300 && t < kReturn + 340) latch(t - kReturn);
    } else {
        identity::display(phase, ms);
        if (s.key >= 0 && !s.consumed && !s.pressedInPortal) keyLight();
    }
}
static void restScene(int progress, bool waking) {
    int p = cap(progress, 0, 1000), ms = int(s.now % 86400000);
    if (p >= 978) {
        box(0, 0, 240, 320, 0);
    } else {
        identity::front(season(), ms, p);
        dusk::dim(p);
    }
    dusk::northStar(p, waking);
}

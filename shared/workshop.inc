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
    if (top >= 30 || bottom <= 13) return;
    char tmp[8];
    clockText(tmp);
    label(23, 15, tmp, ink, 2);
    label(22, 14, tmp, cream, 2);
    bluetooth(181, 14);
    battery(195, 15, cream);
}
static void room(int phase, int pose, int t, int ms, int f, int rest = -1, bool waking = false) {
    using actor::tween;
    Act event = rest < 0 ? s.act : Act::none;
    bool letter = event == Act::letter;
    int open = s.table.position(s.now), parallel = s.auxiliary.position(s.now);
    if (letter) {
        int extend = tween(0, 100, t, 0, 650) - tween(0, 100, t, 2630, 3200);
        open = std::max(open, extend);
        parallel = std::max(parallel, tween(0, 100, t, 260, 830) - tween(0, 100, t, 2600, 3200));
    }
    if (event == Act::stretch) {
        open = std::min(open, tween(100, 0, t, 0, 580) + tween(0, 100, t, 1480, 2000));
        parallel = std::min(parallel, open);
    }
    if (rest >= 0) {
        open = std::min(open, tween(100, 0, rest, 250, 610));
        parallel = std::min(parallel, open);
    }
    bool working = open >= 42 && rest < 90;
    int kick = letter ? tween(0, 2, t, 2290, 2340) - tween(0, 2, t, 2370, 2540) : 0;
    int charge = letter && t >= 1800 && t < 2300 ? 1 + std::min(2, (t - 1800) / 145) : 0;
    sea(phase, ms, s.fleet);
    if (rest > 0) {
        roomHeader();
        dusk::nightfall(rest);
    }
    if (top < 220 && bottom > 40) {
        const int lift = f * 5 / 9, tilt = pose == 5 ? 0 : s.tiltX / 25;
        if (f < 35) rig::chassis(open, parallel, ms, phase, rest, kick);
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
            rig::piston(155, 154, 155 + tilt, 127 + riser + lift, rig::alloy);
            monitor(135 + tilt, 91 + riser + lift, 47, 47, ms, working, rest);
            if (parallel > 0) {
                int py = 111 + lift - 29 * parallel / 100, px = 160 + tilt + 13 * parallel / 100;
                rig::piston(166 + tilt, 127 + lift, px + 16, py + 12, rig::alloy);
                monitor(px, py, 34, 30, ms, working, rest);
            } else if (top < 149 && bottom > 130)
                tideClock(ms);
            lamp(30, 157 + lift, fuel() >= 0 && fuel() < 20, rest);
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
            deck(f, working, ms, open, kick, parallel);
            if (f < 64) rig::fascia(open * (64 - f) / 64, ms, phase, kick, rest, charge);
            if (event == Act::stretch) rig::steam(t);
        }
        if (f < 70) {
            batteryJar(210 - f / 3, 159 + f / 4, fuel(), ms);
            cut(46, 146, 12, 13, 1, ink);
            box(47, 146, 10, 10, cream);
            box(48, 147, 8, 2, 0x74393b);
            box(57, 149, 4, 5, cream);
            box(57, 150, 3, 3, ink);
            for (int i = 0; i < 2; i++)
                line(49 + i * 4, 143, 47 + i * 4 + wave(ms, 900, 2), 137, 0xffe4bb);
        } else
            pack(156, 166);
        if (letter) {
            rig::manipulators(t, charge, kick);
            rig::launcher(t, charge, kick);
        }
        if (rest > 12)
            actor::restCael(49 + tilt, 61 + s.tiltY / 50, ms, pose, phase, rest, waking);
        else
            cael(94 + tilt, 159 + (pose == 5 ? 0 : s.tiltY / 50), ms, pose, t, phase);
        int wind = event == Act::breeze ? s.wind : (f >= 70 ? 50 + wave(ms, 3600, 33) : 0);
        if (rest > 118) {
            yaya(f >= 70 ? 176 : 186, f >= 70 ? 140 : 154, ms, 9, rest, 0);
            dusk::dreams(f >= 70 ? 184 : 194, f >= 70 ? 105 : 119, rest);
        } else
            yaya(f >= 70 ? 176 : 186, f >= 70 ? 140 : 154, ms, event == Act::breeze ? 7 : pose, t, wind);
        if (event == Act::none && pose == 0 && f == 0) {
            int n = ms % 8400;
            int press = tween(0, 5, n, 6810, 7050) - tween(0, 5, n, 7250, 7520);
            cut(157, 154, 12, 6, 2, ink);
            box(160, 150 + press, 6, 6, press > 3 ? mint : coral);
            box(160, 150 + press, 6, 1, cream);
            if (press) oval(170 - press, 148 + press, 4, 3, cream);
        }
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
    if ((event == Act::fold || event == Act::open) && f > 63) {
        // The transport latches lock in sequence as the workbench becomes a skiff.
        for (int i = 0; i < 4; ++i) {
            int x = 73 + i * 31;
            cut(x, 166, 11, 9, 2, ink);
            box(x + 2, 168, 7, 5, f > 69 + i * 8 ? mint : rig::amber);
            box(x + 3, 168, 5, 1, cream);
        }
    }
    if (event == Act::restore) mechanic(t);
    if (letter) {
        rig::exhaust(t, s.energy);
        flight(t, ms, phase);
    }
    if (event == Act::breeze) {
        micGauge();
        for (int i = 0; i < 9; i++) {
            int x = (ms / 5 + 32 * i) % 295 - 35;
            box(x, 61 + i * 13, s.wind / 4, 1, 0xe6faff);
        }
        if (s.wind > 15) airplane(4 + t * 232 / 3000, 69 + wave(ms, 900, 12), 1);
    }
    if (event == Act::wave) {
        int yy = 57 + wave(t, 700, 2);
        cut(131, yy, 44, 24, 4, ink);
        cut(133, yy + 2, 40, 20, 3, cream);
        line(137, yy + 24, 132, yy + 28, ink);
        label(142, yy + 5, "HI", ink, 2);
    }
    if (rest <= 0) roomHeader();
    wordmark();
}
static int ambientPose(int ms) {
    return !s.online ? 7 : s.idle ? 6 : s.active > 1 ? 8 : s.active ? 1 : (ms % 31000 > 25600 ? 6 : 0);
}
static void workshop() {
    int t = int(s.now - s.start), ms = (int)(s.now % 86400000), phase = season();
    int pose = ambientPose(ms);
    int f = s.online ? 0 : 100;
    switch (s.act) {
    case Act::wave:
        pose = 2;
        break;
    case Act::stretch:
        pose = 3;
        break;
    case Act::letter:
        pose = 4;
        if (s.demo && !s.online) f = actor::tween(0, 100, t, 2880, 3200);
        break;
    case Act::breeze:
        if (!s.online) {
            f = actor::tween(100, 0, t, 0, 920);
            if (f < 70) pose = 0;
        }
        break;
    case Act::open:
        f = 100 - cap(t * 100 / 1050, 0, 100);
        break;
    case Act::fold:
        f = cap(t * 100 / 1050, 0, 100);
        break;
    default:
        break;
    }
    if (s.act == Act::portal) {
        const int stage = portalStage(t);
        const int age = stage == 0 ? t : t - (kFirstStop + (stage - 1) * kStopMs);
        if (stage == 0)
            room(phase, 5, t, ms, f);
        else if (stage < 4)
            postcard(stage, age);
        else {
            // Under the closed shutter return to the live clock, mood, fleet
            // and link state. A lost connection during the trip lands at sea.
            int lower = actor::tween(1080, 0, age, 110, 790);
            room(phase, age < 780 ? 5 : ambientPose(ms), lower, ms, f);
            if (age < 780) {
                auto hands = actor::direct(ms, 5, lower);
                int x = 49 + hands.propX, y = 61 + hands.propY;
                // The return beacon contracts as the hands come down.
                int r = actor::tween(5, 0, age, 390, 760);
                sparkle(x, y, r, mint);
                if (r > 1) sparkle(x, y, 1, cream);
            }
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
        room(phase, pose, t, ms, f);
        if (s.key >= 0 && !s.consumed && !s.pressedInPortal) keyLight();
    }
}
static void restScene(int progress, bool waking) {
    int p = cap(progress, 0, 1000), ms = int(s.now % 86400000);
    if (p >= 978) {
        box(0, 0, 240, 320, 0);
    } else {
        room(season(), ambientPose(ms), 0, ms, s.online ? 0 : 100, p, waking);
        dusk::dim(p);
        dusk::lanterns(p, ms);
    }
    dusk::northStar(p, waking);
}

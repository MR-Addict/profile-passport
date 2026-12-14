// Off-duty poses. Use the same earpiece as the day portrait, but rotate its
// folding headband in depth as the near hand lifts it free of the hair.
static constexpr auto liftedCup = [] {
    Layer<-12, -17, 28, 33> a;
    for (int v = -17; v <= 15; ++v)
        for (int u = -12; u <= 15; ++u)
            a.d(u, v, Ink(phones.data[v + 41][u + 12]));
    return a;
}();
static constexpr auto temple = [] {
    Layer<4, 9, 31, 49> a;
    a.p(navy, {{8, 30}, {13, 19}, {27, 10}, {21, 23}, {27, 21}, {19, 32}, {22, 31}, {19, 38}, {9, 40}});
    a.p(steel, {{10, 28}, {13, 21}, {21, 15}, {16, 23}, {19, 22}, {12, 35}, {13, 27}});
    a.l(12, 24, 14, 21, blue);
    a.l(16, 20, 19, 17, denim);
    a.l(11, 36, 8, 41, steel);
    a.p(navy, {{8, 47}, {15, 41}, {18, 45}, {16, 51}, {12, 53}, {14, 47}});
    a.p(mahogany, {{32, 45}, {26, 40}, {21, 41}, {20, 45}, {23, 52}, {28, 55}, {33, 54}});
    a.p(shade, {{31, 46}, {26, 41}, {22, 42}, {21, 45}, {24, 51}, {29, 54}, {32, 53}});
    a.p(skin, {{30, 46}, {25, 42}, {22, 43}, {22, 46}, {24, 49}, {27, 51}});
    a.r(23, 45, 4, 1, coral);
    a.l(27, 45, 29, 49, toast);
    a.l(26, 50, 28, 48, coral);
    a.r(26, 52, 2, 1, light);
    return a;
}();

// The three close-up poses share the same wrists as the original sprites.
constexpr int listen = 10, toss = 11, pin = 12;
struct Blocking {
    // Local coordinates. Hands are anchored at the wrist, at the cuff seam.
    int faceX = 0, faceY = 0, look = 0, gaze = 0, lid = 0, expression = 0;
    int rightX = 70, rightY = 89, leftX = 45, leftY = 91;
    int raised = 0, reaching = 0, propX = 0, propY = 0;
};
inline Blocking direct(int ms, int pose, int t) {
    Blocking a;
    const int beat = ms % 6780;
    int blink = beat < 3860 ? beat - 2970 : beat - 6380;
    if (blink >= 0 && blink < 185) a.lid = blink < 45 || blink > 130 ? 1 : 2;
    if (beat > 6570 && beat < 6670) a.lid = 2;
    a.faceY = -wave(ms, 3030, 2);
    a.gaze = beat > 900 && beat < 2380 ? 1 : 0;
    if (pose == 1 || pose == 8) {
        const int speed = pose == 8 ? 250 : 360;
        int typing = ms % 4750;
        bool pause = typing > 4000 && pose == 1;
        a.expression = 1;
        a.gaze = (typing % 1730 < 1040 || pause) ? 1 : 0;
        a.look = pause ? -1 : 1;
        a.faceX = 2 + wave(ms, 2700, 2);
        a.faceY = pause ? -2 : 1 + wave(ms, speed * 2, 1);
        a.leftX += wave(ms, speed * 4, 4);
        a.rightX += wave(ms + speed, speed * 6, 3);
        if (!pause) {
            a.leftY += wave(ms, speed, 4) - 2;
            a.rightY += wave(ms + speed / 2, speed, 4) - 2;
        } else {
            a.leftY -= 2;
            a.rightY -= 3;
        }
    } else if (pose == 2) {
        // Anticipate, raise the forearm, pivot twice at the elbow, settle.
        int up = tween(0, 100, t, 95, 445) - tween(0, 100, t, 1360, 1770);
        int sway = wave(t + 68, 420, 11) - 5;
        a.faceX = -up / 32;
        a.faceY = tween(0, 2, t, 0, 120) - tween(0, 5, t, 120, 360) + tween(0, 1, t, 360, 520) +
                  tween(0, 2, t, 1390, 1780);
        a.expression = up > 30 ? 2 : 0;
        a.gaze = -1;
        if (up > 84) a.lid = (t > 730 && t < 1150) ? 3 : 0;
        a.rightX += (16 + sway) * up / 100;
        a.rightY -= 38 * up / 100;
        a.raised = up;
    } else if (pose == 3) {
        int up = tween(0, 100, t, 225, 850) - tween(0, 100, t, 1310, 1890);
        a.faceY = tween(0, 3, t, 0, 205) - up * 7 / 100 - tween(0, 3, t, 1670, 1960);
        a.faceX = up / 36;
        a.look = -up / 70;
        a.expression = up > 50 ? 3 : 0;
        a.lid = (t > 170 && t < 1600) ? 2 : 0;
        a.rightX += up * 19 / 100;
        a.leftX -= tween(0, 46, up, 0, 67);
        a.leftY -= up * 54 / 100;
        a.rightY -= up * 57 / 100;
        a.raised = up;
        a.reaching = up;
    } else if (pose == 4) {
        int reach = tween(0, 100, t, 340, 875) - tween(0, 100, t, 2250, 2870);
        int gather = tween(0, 100, t, 865, 1190) - tween(0, 100, t, 2070, 2590);
        int folds = wave(t + 145, 340, 3);
        a.gaze = t >= 1000 && t < 1900 ? 0 : 1;
        a.look = t < 880 ? -1 : 1;
        a.lid = t < 500 && t > 340 ? 1 : a.lid;
        a.expression = t < 990 ? 4 : (t < 1720 ? 1 : 0);
        a.faceX = reach / 31;
        a.faceY = 1 + gather / 55;
        if (t > 1790 && t < 2020) a.lid = 3;
        a.propX = 74 - tween(0, 12, t, 900, 1230) + tween(0, 18, t, 1740, 2200);
        a.propY = 64 + tween(0, 15, t, 900, 1210) + tween(0, 9, t, 1810, 2200);
        if (t >= 1210 && t < 1810) a.propY += folds;
        a.rightX = tween(70, a.propX + 6, reach, 0, 100);
        a.rightY = tween(89, a.propY + 5, reach, 0, 100);
        a.leftX = tween(45, a.propX - 17, gather, 0, 100);
        a.leftY = tween(91, a.propY + 4, gather, 0, 100);
        a.raised = reach;
        a.reaching = gather;
    } else if (pose == 5) {
        int lift = tween(0, 100, t, 120, 890);
        a.faceX = -lift / 19;
        a.faceY = -lift / 14;
        a.propX = 59 + tween(5, 0, t, 120, 740);
        a.propY = 68 + tween(14, 0, t, 120, 870);
        a.gaze = t > 1200 ? -1 : 0;
        a.look = t > 1200 ? 0 : 1;
        a.rightX = a.propX + 15;
        a.rightY = a.propY + 6;
        a.leftX = a.propX - 16;
        a.leftY = a.propY + 10;
        a.reaching = 100;
        a.raised = 100;
    } else if (pose == 6) {
        const int k = ms % 6980;
        int sip = tween(0, 100, k, 1660, 2690) - tween(0, 100, k, 3800, 4860);
        a.faceY = sip / 42 - wave(ms, 3630, 2);
        a.lid = sip > 75 || k < 850 ? 2 : a.lid;
        a.propX = 72 - sip * 17 / 100;
        a.propY = 84 - sip * 18 / 100 - wave(ms, 3520, 1);
        a.gaze = sip > 60 ? 0 : 1;
        a.rightX = a.propX + 15;
        a.rightY = a.propY + 2;
        a.leftX = a.propX - 13;
        a.leftY = a.propY + 3;
        a.reaching = 100;
        a.raised = 100;
    } else if (pose == 7) {
        a.gaze = beat < 2030 ? 0 : 1;
        a.look = beat < 2030 ? 1 : -1;
        a.faceX = wave(ms, 3090, 3) - 2;
        a.faceY -= wave(ms, 940, 1);
        a.lid = beat > 4680 && beat < 5430 ? 3 : a.lid;
        a.expression = beat > 4650 && beat < 5520 ? 2 : 0;
        a.propX = 59 + wave(ms, 3190, 1);
        a.propY = 84 - wave(ms, 1930, 2);
        a.rightX = a.propX + 19;
        a.rightY = a.propY + 3;
        a.leftX = a.propX - 20;
        a.leftY = a.propY + 4;
        a.raised = 100;
        a.reaching = 100;
    } else if (pose == listen) {
        a.gaze = beat > 5150 ? 1 : -1;
        a.faceX = wave(ms, 4900, 2);
        a.expression = beat > 4350 && beat < 5130 ? 2 : 0;
        if (beat > 4550 && beat < 4840) a.lid = 3;
    } else if (pose == toss) {
        int lift = tween(0, 100, t, 0, 680) - tween(0, 100, t, 1530, 2130);
        int flick = tween(0, 100, t, 935, kThrowMs) - tween(0, 100, t, kThrowMs, 1490);
        a.rightX += lift / 11 + flick / 10;
        a.rightY -= lift / 5 + flick / 6;
        a.faceY += lift / 44 - flick / 20;
        a.gaze = t < 1520 || t > 1920 ? 1 : -1;
        a.look = t < 920 ? 1 : -1;
        a.expression = t > 1060 && t < 2850 ? 2 : 0;
        a.raised = lift;
        if (t > 2320 && t < 2780) a.lid = 3;
    } else if (pose == pin) {
        // Retrieve the chip at the desk, align with the lapel, press home.
        int fetch = tween(0, 100, t, 400, 850) - tween(0, 100, t, 850, 1670);
        int press = tween(0, 100, t, 900, 1540) - tween(0, 100, t, 1880, 2240);
        a.leftX += fetch / 6 - press / 6;
        a.leftY -= fetch / 22 + press / 7;
        a.faceY += tween(0, 2, t, 190, 700) - tween(0, 4, t, 1820, 2090) + tween(0, 5, t, 2110, 2370) -
                   tween(0, 3, t, 2380, 2640);
        a.gaze = t < 1160 ? 1 : t < 2110 ? -1 : 0;
        a.look = t < 2050 ? 1 : 0;
        if (t >= 2100 && t < 2770) {
            a.lid = 3;
            a.expression = 2;
        }
    }
    return a;
}
inline void arm(int sx, int sy, int ex, int ey, int wx, int wy, int phase, bool far) {
    sleeve(sx, sy, ex, ey, phase, far);
    sleeve(ex, ey, wx, wy, phase, far);
    // Fold just above the elbow, on the inside of the moving sleeve.
    if (ey >= wy + 4) {
        line(ex - 4, ey - 1, ex + 1, ey - 4, palette[brick]);
        line(ex - 4, ey, ex + 2, ey - 3, palette[orange]);
    }
}
inline void lapel(int x, int y, bool charged) {
    cut(x - 6, y - 7, 13, 17, 2, palette[edge]);
    cut(x - 5, y - 6, 11, 15, 1, charged ? palette[neon] : palette[ivory]);
    box(x - 4, y - 4, 9, 10, palette[navy]);
    box(x - 2, y - 7, 5, 2, palette[steel]);
    box(x - 1, y - 7, 3, 1, palette[sky]);
    // Tiny portrait, name strip and contact light, just like the real pass.
    box(x - 2, y - 3, 5, 5, palette[edge]);
    box(x - 1, y - 2, 4, 3, palette[light]);
    box(x - 2, y + 1, 5, 2, palette[flame]);
    box(x - 3, y + 4, 7, 1, palette[ivory]);
    box(x - 2, y + 7, 5, 1, palette[steel]);
    if (charged) {
        box(x - 4, y - 4, 9, 10, palette[jade]);
        for (int dy : {0, 1}) {
            line(x - 3, y + dy, x - 1, y + dy + 2, palette[neon]);
            line(x - 1, y + dy + 2, x + 3, y + dy - 2, palette[neon]);
        }
    }
}
inline void drawCael(int x, int y, int ms, int pose, int t, int phase, bool closeup = false) {
    Blocking a = direct(ms, pose, t);
    int hx = x + a.faceX, hy = y + a.faceY;
    int rx = x + a.rightX, ry = y + a.rightY, lx = x + a.leftX, ly = y + a.leftY;
    int u = x + a.propX, v = y + a.propY;
    bool stretch = pose == 3, waving = pose == 2 || stretch;
    bool raised = (waving && a.raised > 25) || (pose == toss && t >= int(kThrowMs) && t < 1800);
    bool hold = pose >= 4 && pose <= 7;
    bool busy = pose == 1 || pose == 8;
    if (pose == 7) scarf(x, y, ms);
    int farX = x + 66 + (waving ? 16 * a.raised / 100 : 5 * a.raised / 100);
    int farY = y + 87 - (stretch ? 25 : 8) * a.raised / 100;
    arm(x + 54, y + 76, farX, farY, rx - 3, ry, phase, true);
    if (!hold || a.raised < 18) {
        cuff.put(rx - 7, ry - 7, phase);
        if (raised)
            palm.put(rx - 10, ry - 23, phase);
        else
            fingers.put(rx + 2, ry - 5, phase);
    }
    jacket.put(x, y, phase);
    if (stretch && a.reaching > 30) {
        arm(x + 22, y + 75, x + 7, y + 83 - a.reaching / 5, lx + 2, ly, phase, false);
        cuff.put(lx - 5, ly - 7, phase, true);
        palm.put(lx - 10, ly - 22, phase, true);
    }
    portrait.put(hx, hy, phase);
    if (busy) monitorLight(hx, hy, ms);
    features(hx, hy, a.gaze, a.look, a.lid, a.expression);
    fringe.put(hx, hy, phase);
    int cushion = busy && ms % 1600 < 230 ? 1 : 0;
    if (stretch) {
        // Slide the cup off the ear and let the band settle behind the collar.
        int lift = tween(0, 100, t, 120, 570) - tween(0, 100, t, 1400, 1880);
        if (lift < 45)
            phones.put(hx - lift / 4, hy - lift / 5, phase);
        else {
            int cy = hy + 40 + (lift - 45) / 2;
            line(hx + 11, cy - 5, hx + 31, cy + 4, palette[edge]);
            oval(hx + 15, cy, 10, 11, palette[edge]);
            oval(hx + 15, cy, 8, 9, palette[ivory]);
            oval(hx + 16, cy, 6, 7, palette[coal]);
            box(hx + 14, cy - 2, 2, 5, palette[orange]);
            box(hx + 17, cy - 1, 2, 3, palette[glow]);
        }
    } else if (pose == listen || pose == toss || (closeup && pose == 2)) {
        temple.put(hx, hy, phase);
        // The near cup slides behind the ear and rests on the collar.
        int drop = s.switching ? tween(0, 100, int(s.now - s.switched), 0, 340) : 100;
        if (drop < 40)
            phones.put(hx - drop / 6, hy, phase);
        else {
            int u = hx + 11, v = hy + 45 + (drop - 40) * 16 / 60;
            line(u - 4, v - 10, hx + 7, hy + 46, palette[edge]);
            liftedCup.put(u, v, phase);
        }
    } else
        phones.put(hx, hy + cushion, phase);
    if (busy) {
        // Damped cup movement and a working equalizer inside the driver.
        const int heights[3] = {5, 7, 5};
        for (int i = 0; i < 3; ++i) {
            int h = 2 + wave(ms + i * 103, 350 + i * 73, heights[i] - 2);
            box(hx + 15 + i * 2, hy + 41 + cushion, 1, 7, palette[coal]);
            box(hx + 15 + i * 2, hy + 48 + cushion - h, 1, h, palette[i == 1 ? glow : orange]);
            px(hx + 15 + i * 2, hy + 48 + cushion - h, palette[neon]);
        }
        line(hx + 65, hy + 29, hx + 69, hy + 33, 0x6ea4b8);
        line(hx + 70, hy + 27, hx + 73, hy + 33, 0xb8e4df);
        box(hx + 26, hy + 39 + cushion, 1, 6, 0xbcdfdc);
    }
    if (stretch && a.reaching > 30) {
        patch.put(x + 4, y + 66 - a.reaching / 20, phase);
        return;
    }
    if (hold && a.raised >= 18) {
        cuff.put(rx - 4, ry - 6, phase, true);
        if (pose != 5) grasp.put(rx - 9, ry - 10, phase, true);
        if (pose == 5) {
            passport(u, v);
            box(u + 10, v + 2, 5, 8, palette[mahogany]);
            box(u + 10, v + 3, 4, 6, palette[skin]);
            box(u + 10, v + 3, 3, 4, palette[light]);
        } else if (pose == 6) {
            cup.put(u, v, phase);
            steam(u, v, ms);
        } else if (pose == 7) {
            map.put(u - 19, v - 16, phase);
            box(u + 16, v - 3, 4, 8, palette[mahogany]);
            box(u + 15, v - 2, 5, 6, palette[skin]);
            box(u + 15, v - 2, 4, 2, palette[light]);
        } else if (t >= 900 && t < 2300)
            foldPaper(u, v, t, phase);
    }
    shoulder.put(x, y, phase);
    if (closeup) lapel(x + 40, y + 77, pose == pin && t >= int(kPinMs));
    sleeve(x + 18, y + 89, lx - 3, ly, phase, false);
    line(x + 14, y + 88, x + 21, y + 90, palette[brick]);
    line(x + 15, y + 90, x + 21, y + 91, palette[orange]);
    line(x + 24, y + 94, x + 30, y + 90, palette[scarlet]);
    line(x + 25, y + 95, x + 31, y + 91, palette[peach]);
    line(lx - 13, ly - 5, lx - 9, ly - 2, palette[scarlet]);
    line(lx - 11, ly + 4, lx - 8, ly + 1, palette[brick]);
    line(lx - 12, ly + 3, lx - 9, ly, palette[peach]);
    cuff.put(lx - 7, ly - 7, phase);
    patch.put(x + 15, y + 72, phase);
    if (pose == pin && t >= 590 && t < 2010) {
        grasp.put(lx - 2, ly - 9, phase);
    } else if (hold && a.reaching > 18) {
        if (pose == 5) {
            cut(lx - 1, ly - 5, 8, 12, 2, palette[mahogany]);
            cut(lx, ly - 4, 7, 10, 2, palette[skin]);
            box(lx + 1, ly - 3, 5, 3, palette[light]);
            box(lx + 1, ly + 1, 6, 1, palette[coral]);
            box(lx + 2, ly + 4, 4, 1, palette[coral]);
        } else
            grasp.put(lx - 2, ly - 10, phase);
    } else
        fingers.put(lx + 2, ly - 4, phase);
}

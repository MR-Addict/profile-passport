// Cloud-top mooring station. The left horizon lights the fabric, windows
// and upper flange of the gantry. All coordinates are local to the 240 x 220 bay.
static void skyport(int ms) {
    if (top >= 220) return;
    constexpr Color plum = 0x30243f, dusk = 0x54304d, copper = 0xc1654c, brass = 0xffbc6a;
    constexpr Color hull = 0x242640, iron = 0x42405b, steel = 0x76718b, ice = 0xb3e6e6;
    const bool quiet = rig::economy();
    const int end = std::min(bottom, 220);

    // The last clear band of sky under the high-altitude haze.
    for (int y = top; y < end; ++y) {
        if (y >= 153 && y < 210) continue; // Solid deck and girder fill these rows.
        Color c = y < 43    ? mix(0x273561, 0x98618c, y * 6)
                  : y < 90  ? mix(0x98618c, 0xff9a69, (y - 43) * 256 / 47)
                  : y < 157 ? mix(0xffae75, 0x88527a, (y - 90) * 256 / 67)
                            : mix(0x704770, 0x202541, (y - 157) * 4);
        box(0, y, 240, 1, c);
    }
    if (top < 100) {
        for (int i = 0; i < 21; ++i) {
            int x = (19 + i * 113) % 239, y = 5 + (i * i + 3 * i) % 37;
            if (!quiet && (i + ms / 350) % 13 == 0)
                sparkle(x, y, 1, cream);
            else
                px(x, y, 0xe7b9bc);
        }
        oval(35, 74, 23, 23, 0xffb373);
        oval(35, 74, 20, 20, 0xffdf8a);
        oval(35, 74, 18, 18, 0xfff4bd);
        for (int i = 0; i < 9; ++i) {
            int x = (i * 67 + ms / 112) % 315 - 55, y = 40 + (i * 19) % 44;
            box(x, y, 16 + i * 3, 1, 0xffbd90);
            box(x + 9, y - 2, 9 + i, 2, 0xffd7a8);
        }
        // A tiny outbound packet boat against the sun.
        int x = 72 + wave(ms + 2300, 18200, 22), y = 42 + wave(ms, 4900, 3);
        oval(x, y, 10, 4, 0x764b72);
        box(x - 6, y - 3, 10, 1, 0xffc992);
        box(x - 11, y - 3, 3, 6, 0x764b72);
        box(x - 3, y + 4, 6, 2, dusk);
        px(x + 2, y + 4, cream);
        box(x - 23, y + 2, 9, 1, 0xe09a9c);
    }

    // Three overlapping cloud decks, each with a sunlit edge and a flat
    // underside. Larger foreground billows drift faster than the horizon.
    for (int layer = 0; layer < 3; ++layer) {
        int y = 93 + layer * 29, w = 22 + 7 * layer;
        if (top >= 153 || top > y + 32 || bottom <= y - 34) continue;
        constexpr Color rim[] = {0xfff0bc, 0xffcd95, 0xf79881};
        constexpr Color lit[] = {0xffca91, 0xffa677, 0xc9707e};
        constexpr Color shade[] = {0xf48c72, 0xd87578, 0x915479};
        int drift = wave(ms + 1900, 12800, 4 + 8 * layer);
        // Paint each contour as a whole, so the highlights follow the
        // silhouette of the bank instead of outlining every single puff.
        for (int pass = 0; pass < 3; ++pass) {
            for (int i = -2; i * w < 240 + 2 * w; ++i) {
                unsigned seed = hash32(i + layer * 47 + 6);
                int x = i * w + drift + int(seed % 9) - 4;
                int h = 5 + int((seed >> 4) % 11) + layer * 3;
                int v = y + int((seed >> 13) % 7) - 3;
                int r = w / 2 + 3 + int((seed >> 8) % 10);
                int u = x + pass * (pass + 1), base = v + pass * 3;
                Color c = pass == 0 ? rim[layer] : pass == 1 ? lit[layer] : shade[layer];
                oval(u, base, r, h, c);
                if (!quiet && (seed & 2)) oval(u - r + 4, base - h / 2, 10, h / 2 + 3, c);
            }
        }
        if (!quiet) {
            for (int i = 0; i < 11; ++i) {
                int x = (i * 79 + layer * 31) % 274 - 20 + drift;
                int v = y + (i * 7) % 17 - 3;
                box(x, v, 6 + i * 2, 1, lit[layer]);
                if (i % 3 == 0) box(x - 8, v + 2, 12, 1, rim[layer]);
            }
        }
        if (layer == 0 && !quiet) {
            // Distant anchor pylons are slowly swallowed by the lower bank.
            for (int x : {3, 59, 140, 155, 231}) {
                int h = (x * 17) % 13;
                box(x, 88 - h, 2, 18 + h, 0xa5596b);
                cut(x - 3, 92 - h, 8, 5, 1, 0xad5367);
                box(x - 5, 96 - h, 12, 2, 0x924e6b);
                box(x - 2, 93 - h, 4, 1, brass);
                px(x, 87 - h, cream);
            }
        }
    }

    // Passenger airship. The envelope's ribs bow away from its high keel.
    if (top < 73) {
        int x = 135 - wave(ms + 1450, 11800, 18), y = 31 + wave(ms + 400, 4400, 3);
        for (int d : {-1, 1}) {
            for (int i = 0; i < 11; ++i) {
                box(x + 24 + i, y + d * (i + 5), 16 - i / 2, 1,
                    i == 10           ? plum
                    : i >= 6 && i < 9 ? cream
                    : i < 3           ? 0xa54345
                                      : coral);
            }
        }
        constexpr int half[] = {38, 38, 38, 38, 37, 37, 36, 35, 33, 31, 29, 26, 23, 19, 14, 9};
        constexpr Color silk[] = {0xffd482, 0xffdf9b, 0xffedb6, 0xfff3cb, 0xffe3a3,
                                  0xffbc72, 0xe8865c, 0xb1544e, 0x713652};
        for (int j = std::max(-15, top - y); j <= std::min(15, end - y - 1); ++j) {
            int r = half[mag(j)], k = (j + 15) / 4;
            int a = x - r - 4, b = x + r - 4;
            box(a, y + j, b - a + 1, 1, plum);
            if (mag(j) == 15) continue;
            Color panel = silk[k + (j > 7 ? 1 : 0)];
            box(a + 1, y + j, b - a - 1, 1, panel);
            int p = (38 - r);
            for (int u : {-29, -17, -4, 12, 24}) {
                int rib = x + u + (-u - 4) * p / 38;
                bool band = u == -17 || u == 12;
                int size = band ? std::min(7, r / 4) : 1;
                box(rib - size / 2, y + j, size, 1,
                    band ? (j < -8  ? 0xff9763
                            : j < 2 ? 0xe95336
                                    : 0xaa3940)
                         : mix(panel, copper, 87));
            }
            if (j == 2) box(a + 2, y + j, b - a - 4, 1, 0xae5843);
        }
        box(x - 34, y - 6, 11, 1, 0xffffe8);
        box(x - 31, y - 8, 6, 1, 0xffffe8);
        cut(x - 9, y - 6, 11, 11, 3, dusk);
        cut(x - 8, y - 5, 9, 9, 3, 0x245565);
        sparkle(x - 4, y - 1, 3, mint);
        for (int d : {-1, 1}) {
            line(x - 4 + d * 26, y + 10, x - 4 + d * 12, y + 21, plum);
            line(x - 4 + d * 10, y + 14, x - 4 + d * 8, y + 21, copper);
        }
        cut(x - 21, y + 18, 34, 9, 3, plum);
        box(x - 18, y + 19, 27, 1, brass);
        box(x - 18, y + 24, 28, 2, 0x9b504a);
        for (int i = 0; i < 7; ++i)
            box(x - 17 + i * 4, y + 21, 3, 2, i < 2 ? ice : i == ms / 260 % 7 ? cream : brass);
        cut(x + 11, y + 16, 11, 8, 2, hull);
        box(x + 12, y + 17, 7, 3, copper);
        box(x + 12, y + 17, 7, 1, brass);
        int spin = wave(ms, 410, 6);
        line(x + 23, y + 20 - spin, x + 25, y + 20 + spin, cream);
        box(x + 20, y + 19, 6, 2, hull);
        if (!quiet) {
            box(x + 30 + ms / 42 % 9, y + 18, 5, 1, 0xffd5b0);
            box(x + 34 + ms / 36 % 7, y + 22, 8, 1, 0xfebca0);
        }
    }

    // Floating watchtower. The suspended truss rises with the beacon, while
    // the tether below stays attached to the fixed end of the foreground pier.
    if (top < 159 && bottom > 36) {
        int y = 80 + wave(ms + 930, 5600, 2);
        line(214, y + 45, 236, 153, dusk);
        line(218, y + 45, 237, 153, copper);
        for (int j = 0; j < 17; ++j)
            box(187 + j, y + 22 + j, 43 - j * 2, 1, j < 5 ? hull : j % 4 == 0 ? iron : plum);
        cut(200, y + 36, 17, 8, 2, hull);
        box(202, y + 38, 13, 2, steel);
        box(203, y + 42, 11, 2, mint);
        for (int i = 0; i < 3; ++i)
            box(204 + i * 4, y + 44, 2, 6 + wave(ms + i * 175, 930, 3), 0x5cbfc5);
        box(196, y, 24, 23, 0x6d4257);
        box(196, y, 6, 23, copper);
        box(197, y, 2, 21, brass);
        box(209, y, 3, 22, hull);
        box(206, y - 34, 2, 26, plum);
        box(206, y - 34, 1, 26, brass);
        box(205, y - 36, 4, 3, ms / 460 % 2 ? cream : coral);
        line(208, y - 31, 213, y - 34, dusk);
        line(208, y - 31, 213, y - 26, dusk);
        for (int i = 0; i < 22; ++i) {
            int h = 4 - i / 7, n = y - 30 + i / 6 + wave(ms - i * 24, 820, 1 + i / 10);
            box(213 + i, n - h, 1, h * 2 + 1, i / 5 % 2 ? cream : coral);
            px(213 + i, n + h, copper);
        }
        cut(187, y - 9, 43, 18, 4, hull);
        box(190, y - 7, 37, 2, 0x985052);
        box(190, y - 8, 37, 1, brass);
        for (int i = 0; i < 5; ++i) {
            int a = 191 + i * 7;
            box(a, y - 4, 6, 8, 0x28516a);
            box(a, y - 4, 6, 3, 0x53959a);
            line(a, y + 2, a + 4, y - 3, ice);
            box(a, y + 5, 4, 1, i < 3 ? brass : coral);
        }
        for (int i = 0; i < 6; ++i)
            box(181 + i * 11, y + 12, 1, 9, plum);
        box(181, y + 12, 56, 1, hull);
        box(180, y + 19, 58, 4, hull);
        box(180, y + 19, 58, 1, brass);
        for (int i = 0; i < 7; ++i)
            box(184 + i * 7, y + 21, 3, 1, i == ms / 175 % 7 ? mint : copper);
    }

    // Mooring apron and its exposed box girder.
    if (bottom > 129) {
        for (int a : {0, 144, 216}) {
            int w = a == 0 ? 44 : a == 144 ? 21 : 24;
            for (int i = 0; i < w; i += 18)
                box(a + i, 134, 2, 20, hull);
            box(a, 134, w, 2, hull);
            box(a, 134, w, 1, brass);
            box(a, 144, w, 1, iron);
        }
        box(0, 153, 240, 27, 0x7b5363);
        box(0, 153, 240, 1, brass);
        for (int i = 0; i < 5; ++i)
            box(0, 156 + i * 4, 240, 1, i == 4 ? 0xc97963 : 0x643f55);
        for (int i = -3; i <= 3; ++i) {
            int x = 120 + i * 33;
            line(x, 154, x + i * 8, 177, iron);
            line(x + 1, 154, x + i * 8 + 1, 177, copper);
        }
        oval(94, 160, 42, 4, 0x4d3750);
        oval(184, 169, 22, 3, 0x4d3750);
        for (int j = 0; j < 18; ++j) {
            box(14 - j / 2, 157 + j, 6, 1, brass);
            box(218 + j / 2, 157 + j, 6, 1, brass);
        }
        box(0, 177, 240, 33, hull);
        box(0, 177, 240, 2, brass);
        box(0, 179, 240, 3, copper);
        box(0, 183, 240, 1, steel);
        box(0, 206, 240, 2, iron);
        for (int i = 0; i < 8; ++i) {
            int x = i * 30;
            box(x + 3, 186, 26, 18, 0x503451);
            for (int j = 0; j < 4; ++j) {
                line(x + 3, 186 + j, x + 26, 201 + j, j == 0 ? copper : iron);
                line(x + 3, 201 + j, x + 26, 186 + j, j == 0 ? steel : iron);
            }
            cut(x - 3, 183, 8, 23, 2, iron);
            box(x - 2, 184, 1, 21, steel);
            for (int y : {187, 201}) {
                box(x, y, 3, 3, hull);
                px(x + 1, y, brass);
            }
            int light = (ms / 140 + 8 - i) % 8;
            box(x + 8, 179, 12, 2, light == 0 ? cream : light == 1 ? mint : plum);
            box(x + 2, 210, 13, 4, hull);
            box(x + 4, 210, 9, 1, 0x427285);
            if (!quiet) {
                line(x + 8, 214, x + 15, 218, plum);
                line(x + 15, 218, x + 30, 210, plum);
            }
        }
        // Amber warning plates with recessed fasteners on both end bays.
        for (int x : {4, 214}) {
            cut(x, 186, 24, 18, 2, hull);
            cut(x + 1, 187, 22, 16, 2, 0x965043);
            box(x + 2, 188, 20, 1, brass);
            box(x + 1, 191, 22, 8, 0x492e47);
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 7; ++j)
                    box(x + 5 + i * 7 - j / 2, 191 + j, 3, 1, brass);
            box(x + 2, 200, 20, 1, copper);
            for (int j : {2, 19}) {
                box(x + j, 200, 2, 2, hull);
                px(x + j, 200, ice);
            }
        }
    }
}

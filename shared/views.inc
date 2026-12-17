static void clockText(char *p) {
    int t = secondsToday();
    if (s.epoch)
        snprintf(p, 8, "%02d:%02d", t / 3600, t / 60 % 60);
    else
        strcpy(p, "--:--");
}
static void battery(int x, int y, Color c) {
    cut(x, y, 21, 11, 1, c);
    box(x + 2, y + 2, 17, 7, ink);
    box(x + 21, y + 3, 2, 5, c);
    if (s.power < 0)
        box(x + 8, y + 5, 5, 1, c);
    else
        box(x + 3, y + 3, 15 * s.power / 100, 5, s.power < 20 ? coral : mint);
}
static void bluetooth(int x, int y) {
    Color c = s.online ? mint : 0x789aac;
    line(x, y, x, y + 12, c);
    line(x, y, x + 4, y + 3, c);
    line(x + 4, y + 3, x - 4, y + 9, c);
    line(x - 4, y + 3, x + 4, y + 9, c);
    line(x + 4, y + 9, x, y + 12, c);
    if (!s.online) box(x - 5, y + 6, 11, 2, coral);
}
static void basePanel(const char *title) {
    box(0, 0, 240, 320, ink);
    for (int i = 6; i < 240; i += 9)
        for (int j = 0; j < 320; j += 9)
            px(i, j, 0x132733);
    box(17, 19, 5, 14, coral);
    label(30, 19, title, cream, 2);
    bluetooth(180, 18);
    battery(193, 20, cream);
    box(16, 43, 208, 1, 0x365060);
}
static void windowView(int y, const Window &q, bool large) {
    char txt[36];
    bool ok = fresh(q);
    Color bar = ok ? (q.left < 20 ? coral : mint) : pale;
    if (q.mins == 10080)
        strcpy(txt, "WEEKLY");
    else if (q.mins % 1440 == 0)
        snprintf(txt, sizeof txt, "%d DAYS", q.mins / 1440);
    else if (q.mins % 60 == 0)
        snprintf(txt, sizeof txt, "%d HRS", q.mins / 60);
    else
        snprintf(txt, sizeof txt, "%d MIN", q.mins);
    label(18, y, txt, bar, 2);
    if (!ok) label(170, y + 3, "STALE", coral, 1);
    if (q.left >= 0)
        snprintf(txt, sizeof txt, "%d%%", q.left);
    else
        strcpy(txt, "--");
    label(large ? 17 : 220 - labelW(txt, 3), large ? y + 25 : y - 4, txt, ok ? cream : pale, large ? 6 : 3);
    int by = y + (large ? 80 : 26);
    int loaded = actor::tween(0, 34, int(s.now - s.held), 520, 850);
    for (int i = 0; i < 34; i++)
        box(18 + 6 * i, by, 5, large ? 14 : 8, i < loaded && 100 * i < q.left * 34 ? bar : 0x273d48);
    int ty = by + (large ? 26 : 16);
    if (q.reset > epoch() && ok) {
        unsigned d = q.reset - epoch();
        if (d >= 86400)
            snprintf(txt, sizeof txt, "RESET  %uD %02uH %02uM", d / 86400, d / 3600 % 24, d / 60 % 60);
        else
            snprintf(txt, sizeof txt, "RESET    %02u:%02u:%02u", d / 3600, d / 60 % 60, d % 60);
        label(18, ty, txt, pale, 2);
    } else
        han(18, ty, ok ? "重置时间未知" : "等候最新额度", pale);
}
static void dashboard() {
    basePanel("CODEX");
    char txt[36];
    clockText(txt);
    label(17, 57, txt, cream, 3);
    if (s.power >= 0)
        snprintf(txt, sizeof txt, "%d%%", s.power);
    else
        strcpy(txt, "--");
    label(222 - labelW(txt, 2), 62, txt, pale, 2);
    int n = (s.quota[0].mins > 0) + (s.quota[1].mins > 0);
    if (!n) {
        center(122, "--", pale, 6);
        han(66, 193, "暂无额度数据", pale);
    } else if (n == 1)
        windowView(102, s.quota[0].mins ? s.quota[0] : s.quota[1], true);
    else {
        windowView(103, s.quota[0], false);
        windowView(182, s.quota[1], false);
    }
    box(17, 247, 206, 1, 0x385869);
    label(18, 262, s.online ? "LIVE" : "OFFLINE", s.online ? mint : coral, 2);
    if (s.epoch) {
        unsigned a = (s.receivedEpoch + s.zone * 60) % 86400;
        snprintf(txt, sizeof txt, "SYNC %02u:%02u", a / 3600, a / 60 % 60);
        label(103, 262, txt, pale, 2);
    }
    han(65, 289, "松开退出查看", cream);
}
static void pairing() {
    basePanel("PAIR");
    han(65, 75, "在电脑上输入", mint);
    char code[12];
    snprintf(code, sizeof code, "%06d", s.code);
    center(127, code, cream, 5);
    center(194, "CAEL STATION", coral, 2);
    han(49, 264, "仅连接你的电脑", pale, 20);
}
namespace controls {
constexpr Color ground = 0x0c1926, selected = 0xffefcb, quiet = 0x9eb8c4, bright = 0xffb86d;
enum class Icon { Sun, Moon, Speaker, Radio, Cancel, Remove };
static void triangle(int x, int y, bool down, Color c) {
    for (int i = 0; i < 5; ++i)
        box(x - i, y + (down ? 2 - i : i - 2), 2 * i + 1, 1, c);
}
static void radioMark(int x, int y, Color c) {
    box(x - 1, y - 9, 2, 19, c);
    for (int j : {-1, 1}) {
        for (int i = 0; i < 2; ++i) {
            line(x, y + j * (9 - i), x + 6, y + j * (5 - i), c);
            line(x + 6, y + j * (5 - i), x - 6, y - j * (5 + i), c);
        }
    }
}
static void icon(Icon symbol, int y, bool focus) {
    const int x = 34;
    Color fg = focus ? 0x25384b : mint, bg = focus ? selected : ground;
    switch (symbol) {
    case Icon::Sun:
        for (int a : {-1, 1}) {
            box(x - 1, y + a * 9 - 1, 3, 3, fg);
            box(x + a * 9 - 1, y - 1, 3, 3, fg);
            for (int b : {-1, 1})
                box(x + a * 6 - 1, y + b * 6 - 1, 3, 3, fg);
        }
        oval(x, y, 5, 5, focus ? 0xec6031 : bright);
        box(x - 2, y - 3, 3, 2, cream);
        break;
    case Icon::Moon:
        oval(x - 1, y + 1, 8, 8, fg);
        oval(x + 3, y - 2, 7, 7, bg);
        sparkle(x + 4, y - 4, 3, focus ? coral : bright);
        px(x + 8, y, fg);
        break;
    case Icon::Speaker:
        box(x - 9, y - 3, 6, 7, fg);
        for (int i = 0; i < 6; ++i)
            box(x - 6 + i, y - 3 - i, 1, 7 + i * 2, fg);
        if (s.audio) {
            for (int k : {3, 7}) {
                box(x + k, y + 2 - k, 2, k * 2 - 3, fg);
                for (int a : {-1, 1})
                    box(x + k - 2, y + a * (k - 1) - 1, 2, 3, fg);
            }
        } else {
            for (int k = 0; k <= 1; ++k) {
                line(x + 3, y - 3 + k, x + 9, y + 3 + k, fg);
                line(x + 3, y + 3 + k, x + 9, y - 3 + k, fg);
            }
        }
        break;
    case Icon::Radio:
        radioMark(x, y, fg);
        break;
    case Icon::Cancel:
        box(x - 8, y, 15, 2, fg);
        box(x + 6, y - 6, 2, 7, fg);
        for (int j : {-1, 1})
            for (int k = 0; k <= 1; ++k)
                line(x - 8, y + k, x - 3, y + k + j * 5, fg);
        break;
    case Icon::Remove:
        for (int k = -1; k <= 1; ++k) {
            line(x - 6, y - 6 + k, x + 6, y + 6 + k, coral);
            line(x - 6, y + 6 + k, x + 6, y - 6 + k, coral);
        }
        break;
    }
}
static void row(int index, int y, Icon symbol, const char *title) {
    if (top > y + 23 || bottom < y - 23) return;
    bool focus = index == s.page;
    Color text = focus ? ink : cream, muted = focus ? 0x344857 : quiet;
    if (focus) {
        cut(12, y - 21, 216, 45, 5, 0xbc5639);
        cut(12, y - 22, 216, 43, 5, selected);
        box(12, y - 15, 4, 30, coral);
        if (s.key >= 0 && !s.consumed) box(19, y + 18, 202, 3, 0x169e85);
    } else {
        box(25, y + 23, 190, 1, 0x1d3445);
    }
    icon(symbol, y, focus);
    han(54, y - 8, title, symbol == Icon::Remove && !focus ? 0xff8869 : text, 18);
    if (symbol == Icon::Sun) {
        const char *levels[] = {"10%", "22%", "42%", "68%", "100%"};
        label(214 - labelW(levels[s.light], 2), y - 7, levels[s.light], text, 2);
        for (int k = 0; k < 5; ++k) {
            Color c = k <= s.light ? (focus ? 0xe75f37 : bright) : (focus ? 0xc9b99f : 0x34495a);
            box(112 + 8 * k, y + 6 - k * 3, 6, 3 + k * 3, c);
        }
    } else if (symbol == Icon::Radio && s.menu == Menu::Settings) {
        han(149, y - 8, !s.radio ? "已关闭" : s.online ? "已连接" : "未连接", muted, 17);
        for (int i = 0; i < 2; ++i) {
            line(208 + i, y - 5, 213 + i, y, text);
            line(208 + i, y + 5, 213 + i, y, text);
        }
    } else if ((symbol == Icon::Radio && s.menu == Menu::Bluetooth) ||
               symbol == Icon::Moon || symbol == Icon::Speaker) {
        bool on = symbol == Icon::Radio ? s.radio : symbol == Icon::Moon ? screen.automatic : s.audio;
        han(142, y - 8, on ? "开启" : "关闭", muted, 17);
        cut(183, y - 8, 32, 17, 6, on ? (focus ? 0x167665 : mint) : 0x475769);
        cut(on ? 200 : 185, y - 6, 13, 13, 4, !focus && on ? ink : cream);
    } else if (focus) {
        label(190, y - 7, "OK", text, 2);
    }
}
// A micro illustration shows the link ending at the paired computer. The
// confirmation screen breaks the dotted line instead of reusing a toggle.
static void linkArt(bool remove) {
    Color c = remove ? coral : s.online ? mint : quiet;
    cut(46, 64, 29, 39, 5, quiet);
    cut(48, 66, 25, 35, 4, ground);
    radioMark(61, 83, c);
    box(57, 98, 8, 1, quiet);
    for (int i = 0; i < 11; ++i) {
        if (remove && i >= 4 && i <= 6) continue;
        box(82 + i * 6, 82, 3, 2, c);
    }
    if (remove)
        for (int i = -1; i <= 1; ++i) {
            line(108, 78 + i, 118, 88 + i, coral);
            line(108, 88 + i, 118, 78 + i, coral);
        }
    else
        sparkle(113, 83, 4, bright);
    cut(151, 66, 43, 30, 3, quiet);
    box(153, 68, 39, 25, ground);
    box(170, 96, 5, 4, quiet);
    box(162, 100, 21, 2, quiet);
    label(161, 77, "CAEL", c);
}
static void footer() {
    if (bottom <= 253) return;
    triangle(31, 269, false, bright);
    triangle(44, 269, true, bright);
    han(55, 261, "选择", quiet, 17);
    cut(130, 260, 25, 17, 3, 0x365365);
    label(137, 265, "OK", cream);
    const char *action = "确认";
    if (s.menu == Menu::Settings) action = s.page == 3 ? "进入" : s.page == 0 ? "调整" : "切换";
    if (s.menu == Menu::Bluetooth) action = s.page ? "进入" : "切换";
    if (s.menu == Menu::Ota) action = s.page ? "升级" : "取消";
    han(162, 261, action, quiet, 17);
    han(74, 286, "长按", quiet, 17);
    triangle(118, 294, true, bright);
    han(130, 286, "返回", quiet, 17);
}
} // namespace controls
static void settings() {
    using namespace controls;
    bool main = s.menu == Menu::Settings;
    bool remove = s.menu == Menu::Unpair;
    bool ota = s.menu == Menu::Ota;
    box(0, 0, 240, 320, ground);
    // Recessed panel, indexed side rails and four captive screws.
    for (int d : {-1, 1}) {
        int x = 120 + d * 112;
        box(x, 49, 1, 201, 0x2b4451);
        for (int j = 0; j < 33; ++j)
            box(x - (d < 0 ? 2 : 0), 53 + j * 6, j % 4 ? 1 : 3, 1, 0x4c6470);
        for (int y : {44, 253}) {
            cut(x - 2, y - 2, 5, 5, 1, 0x677d88);
            line(x - 1, y + 1, x + 1, y - 1, ink);
        }
    }
    box(17, 19, 5, 16, coral);
    han(30, 19, main ? "设置" : remove ? "解除配对" : ota ? "系统升级" : "蓝牙", cream, 18);
    label(remove ? 112 : ota ? 104 : 79, 24, main ? "SETTINGS" : remove ? "UNPAIR" : ota ? "OTA" : "BLUETOOTH", pale);
    bluetooth(181, 20);
    battery(195, 21, cream);
    box(16, 46, 208, 1, 0x365060);
    if (main) {
        row(0, 76, Icon::Sun, "亮度");
        row(1, 125, Icon::Moon, "自动待机");
        row(2, 174, Icon::Speaker, "提示音");
        row(3, 223, Icon::Radio, "蓝牙");
    } else if (ota) {
        linkArt(false);
        han(64, 116, "Wi-Fi 固件更新", pale);
        han(82, 141, "Cael-OTA", quiet, 16);
        row(0, 171, Icon::Cancel, "取消");
        row(1, 222, Icon::Radio, "开始升级");
    } else {
        linkArt(remove);
        if (remove)
            han(49, 116, "解除后需重新配对", cream);
        else
            han(s.radio && !s.online ? 67 : 76, 116,
                !s.radio   ? "蓝牙已关闭"
                : s.online ? "已连接电脑"
                           : "等待电脑连接",
                pale);
        row(0, 171, remove ? Icon::Cancel : Icon::Radio, remove ? "取消" : "蓝牙开关");
        row(1, 222, Icon::Remove, remove ? "确认解除" : "解除配对");
    }
    footer();
}
static constexpr Color moodInk[] = {mint, 0xff9554, 0x9cdbff, 0xffcc71};
static void wordmark() {
    if (bottom <= 219 || top >= 311) return;
    // Each glyph has a staggered chassis, bevel and hot orange shadow.
    static const char *const mark[4][10] = {
        {"0011111110", "0111111111", "1110000111", "1110000000", "1110000000", "1110000000", "1110000000",
         "1110000111", "0111111111", "0011111110"},
        {"0011111100", "0111111110", "1110000111", "1110000111", "1110000111", "1111111111", "1111111111",
         "1110000111", "1110000111", "1110000111"},
        {"1111111111", "1111111111", "1110000000", "1110000000", "1111111100", "1111111100", "1110000000",
         "1110000000", "1111111111", "1111111111"},
        {"1110000000", "1110000000", "1110000000", "1110000000", "1110000000", "1110000000", "1110000000",
         "1110000000", "1111111111", "1111111111"}};
    int sweep = s.act == Act::open ? int(s.now - s.start) * 270 / 1100 - 32 : -80;
    bool awarded = s.act == Act::award && s.now - s.start >= kPinMs;
    if (awarded) sweep = actor::tween(-40, 250, int(s.now - s.start), 1920, 2700);
    static constexpr Color enamel[] = {0xfffceb, 0xfff8df, 0xfff3d3, cream,    0xffedc9,
                                       0xffe2b3, 0xffebc0, 0xffe9c2, 0xffe4b9, 0xffd79d};
    for (int pass = 0; pass < 3; pass++)
        for (int g = 0; g < 4; g++)
            for (int r = 0; r < 10; r++)
                for (int j = 0; j < 10; j++)
                    if (mark[g][r][j] == '1' && top <= 234 + r * 5 && bottom > 225 + r * 5) {
                        int x = 23 + g * 50 + j * 4 + (9 - r) / 2, y = 225 + r * 5;
                        if (!pass)
                            box(x - 1, y + 3, 6, 7, 0x802f29);
                        else if (pass == 1)
                            box(x, y + 3, 4, 5, coral);
                        else {
                            bool gleam = mag(x - sweep + r * 2) < 9;
                            Color surface = awarded && mag(x - sweep + r * 2) < 42 ? mint : enamel[r];
                            box(x, y, 4, 5, gleam ? 0xffffff : surface);
                            if (r == 0 || mark[g][r - 1][j] == '0') box(x, y, 4, 1, 0xfffdec);
                        }
                    }
    Color status = moodInk[s.mood];
    sparkle(200, 251, 7, status);
    cut(197, 248, 7, 7, 2, status);
    box(199, 250, 3, 3, cream);
    static const char *const moods[] = {"来聊聊", "专注中", "暂时离开", "休息一下"};
    const int x = s.mood >= 2 ? 81 : 91;
    int shift = s.switching ? actor::tween(12, 0, int(s.now - s.switched), 0, 320) : 0;
    cut(44, 285, 152, 26, 8, status);
    han(x + shift, 290, moods[s.mood], ink, 20, true);
    for (int d : {-1, 1}) {
        int cx = 120 + d * (58 - shift);
        box(cx - 3, 297, 7, 2, ink);
        box(cx - 1, 295, 3, 6, ink);
    }
}

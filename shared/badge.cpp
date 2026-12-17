// Cael / Digital Self. A platform-neutral state machine and strip renderer.
#include "badge.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cstdint>
namespace {
#include "raster.inc"
struct Window {
    int mins = 0, left = -1;
    uint32_t reset = 0;
};
enum class Act { none, wave, stretch, letter, award, portal, breeze, restore, fold, open, alert, celebrate };
enum class Menu { Settings, Bluetooth, Unpair, Ota };
// Shared with the visitor simulator. All cues use elapsed time, never frame counts.
constexpr uint32_t kThrowMs = 1100, kPinMs = 1800, kFlipMs = 360;
constexpr uint32_t kHoldMs = 520, kPortalMs = 8600;
constexpr int kFirstStop = 1950, kStopMs = 1900, kReturn = kFirstStop + 3 * kStopMs;
static int portalStage(uint32_t elapsed) {
    return elapsed < kFirstStop ? 0 : elapsed >= kReturn ? 4 : 1 + int(elapsed - kFirstStop) / kStopMs;
}
struct Slide {
    uint32_t at = 0;
    int from = 0, target = 0;
    int position(uint32_t now) const {
        int u = int(std::min<uint32_t>(now - at, 600u)) / 6;
        return from + (target - from) * u * u * (300 - 2 * u) / 1000000;
    }
    void set(uint32_t now, int end) {
        if (target == end) return;
        from = position(now);
        at = now;
        target = end;
    }
};
struct State {
    uint32_t frame = 0, now = 0, start = 0, held = 0, last = 0, lastTouch = 0, epoch = 0, sync = 0,
             sample = 0, receivedEpoch = 0;
    int zone = 0, idle = 0, active = 0, count = 0, power = -1, tiltX = 0, tiltY = 0, wind = 0, level = 0;
    int mood = 0, light = 2, key = -1, page = -1, code = -1, sound = 0, weather = 0;
    uint16_t revision = 0, command = 0;
    uint8_t ack = 0;
    bool audio = false, radio = true, online = false, secure = false, redraw = true;
    bool reveal = false, consumed = false, unbind = false, otaRequested = false;
    int otaReturn = 0;
    Slide table, auxiliary;
    uint32_t switched = 0, flipped = 0, tapped = 0, windAt = 0;
    int pressure = 0, taps = 0, previousMood = 0, energy = 0, cue = 0, greeting = 0;
    int portalFooter = -1;
    bool card = false, flipping = false, switching = false, sendAfterAward = false;
    bool pressedInPortal = false;
    Menu menu = Menu::Settings;
    Act act = Act::none;
    Window quota[2];
} s;

// P2 and C2 are unsigned decimal tuples. Keep the parsed prefix so a C2 with
// a valid command ID can still be acknowledged when a later field is invalid.
template <size_t N> static bool unsignedTuple(const char *p, unsigned (&values)[N]) {
    for (size_t i = 0; i < N; ++i) {
        const char *first = p;
        unsigned value = 0;
        while (*p >= '0' && *p <= '9') {
            if (p - first >= 5) return false;
            value = value * 10 + *p++ - '0';
        }
        if (first == p || value > UINT16_MAX || *p != (i + 1 == N ? '\0' : ',')) return false;
        values[i] = value;
        if (i + 1 < N) ++p;
    }
    return true;
}
#include "power.inc"
static constexpr uint32_t prefsTag = 0xcae10000U;
static constexpr int lightLevels[] = {10, 22, 42, 68, 100};
static constexpr int lightCount = sizeof(lightLevels) / sizeof(lightLevels[0]);
static uint32_t epoch() {
    return s.epoch ? s.epoch + (s.now - s.sync) / 1000 : 0;
}
static int secondsToday() {
    return s.epoch ? (int)((epoch() + s.zone * 60) % 86400) : 64800;
}
struct CivilDate {
    int year, month, day;
};
// Pure-integer civil date from days since 1970-01-01 (Howard Hinnant's algorithm).
static CivilDate civilFromDays(int64_t days) {
    days += 719468;
    const int64_t era = (days >= 0 ? days : days - 146096) / 146097;
    const unsigned doe = unsigned(days - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int64_t y = int64_t(yoe) + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    const unsigned d = doy - (153 * mp + 2) / 5 + 1;
    const unsigned m = mp < 10 ? mp + 3 : mp - 9;
    y += (m <= 2);
    return {int(y), int(m), int(d)};
}
static int64_t floorDiv(int64_t a, int64_t b) {
    int64_t q = a / b, r = a % b;
    return r < 0 ? q - 1 : q;
}
static CivilDate localCivilDate() {
    const int64_t local = int64_t(epoch()) + int64_t(s.zone) * 60;
    return civilFromDays(floorDiv(local, 86400));
}
// 0 none, 1 New Year, 2 Winter Solstice, 3 Meteor Night.
static int specialDay() {
    if (!s.epoch) return 0;
    const CivilDate d = localCivilDate();
    if ((d.month == 12 && d.day == 31) || (d.month == 1 && d.day == 1)) return 1;
    if (d.month == 12 && (d.day == 21 || d.day == 22)) return 2;
    if (d.month == 8 && (d.day == 12 || d.day == 13)) return 3;
    return 0;
}
static int season() {
    int h = secondsToday() / 3600;
    return h < 5 || h >= 20 ? 3 : h < 8 ? 0 : h < 17 ? 1 : 2;
}
static bool fresh(const Window &w) {
    return s.online && s.sample && epoch() >= s.sample && epoch() - s.sample <= 180 && w.left >= 0 &&
           (!w.reset || w.reset > epoch());
}
[[maybe_unused]] static int fuel() {
    int level = -1;
    for (auto &q : s.quota)
        if (fresh(q) && (level < 0 || q.left < level)) level = q.left;
    return level;
}
static int dur(Act a) {
    switch (a) {
    case Act::wave:
        return 1800;
    case Act::stretch:
        return 2000;
    case Act::letter:
    case Act::award:
        return 3200;
    case Act::portal:
        return kPortalMs;
    case Act::breeze:
        return 3000;
    case Act::restore:
        return 3000;
    case Act::open:
    case Act::fold:
        return 1150;
    case Act::alert:
        return 2800;
    case Act::celebrate:
        return 3200;
    default:
        return 0;
    }
}
static void perform(Act a) {
    s.act = a;
    s.start = s.now;
    s.redraw = true;
    s.cue = s.taps = 0;
    s.card = s.flipping = s.sendAfterAward = false;
    if (a == Act::wave) s.greeting = int(hash32(s.now) % 3);
    if (a == Act::letter) s.energy = 100;
    if (a == Act::breeze) {
        s.pressure = s.energy = s.wind = s.sound = 0;
        s.windAt = s.now;
    }
    if (s.audio && a != Act::none && a != Act::breeze) s.sound = a == Act::letter ? 3 : 2;
}
static void turnCard(bool backFace) {
    perform(Act::none);
    s.card = backFace;
    s.flipped = s.now;
    s.flipping = true;
}
static bool canDeliver() {
    return !screen.dark() && !screen.changing() && !screen.requestsSleep() && s.page < 0 && !s.reveal &&
           s.code < 0 && s.act != Act::breeze;
}
static void ambient(Act a) {
    // Connection and task churn must not turn a visitor's card over or
    // interrupt a greeting, a pinning ceremony or the hidden journey.
    if (s.card || s.flipping || s.act == Act::portal || s.act == Act::award || s.act == Act::letter ||
        s.act == Act::wave)
        return;
    if (canDeliver()) perform(a);
}
static void offline() {
    if (s.online) {
        ambient(Act::fold);
        screen.lostLink();
    }
    s.online = false;
    s.active = 0;
    s.weather = 0;
    s.table.set(s.now, 0);
    s.auxiliary.set(s.now, 0);
    s.idle = 0;
    s.redraw = true;
}
static void selectMenu(Menu menu, int row) {
    s.menu = menu;
    s.page = row;
    s.redraw = true;
}
static void back() {
    if (s.menu == Menu::Unpair)
        selectMenu(Menu::Bluetooth, 1);
    else if (s.menu == Menu::Bluetooth)
        selectMenu(Menu::Settings, 3);
    else if (s.menu == Menu::Ota)
        selectMenu(Menu::Settings, s.otaReturn);
    else
        selectMenu(Menu::Settings, -1);
}
// Revision is per boot. Navigation, power intent, and no-op commands
// never invalidate the central's settings snapshot.
static void settingsChanged(uint32_t before) {
    if (badge_prefs() == before) return;
    if ((before & 3) != (unsigned)s.mood) {
        s.previousMood = before & 3;
        s.switched = s.now;
        s.switching = true;
    }
    ++s.revision;
    if (!s.audio) s.sound = 0;
    s.redraw = true;
}
static int applyCommand(const char *p) {
    unsigned v[4] = {};
    bool valid = unsignedTuple(p, v);
    // ID zero is reserved for the no-ack state. A missing or malformed ID
    // cannot be correlated to a command, so keep the previous reply intact.
    if (!v[0]) return 0;
    s.command = uint16_t(v[0]);
    s.ack = 3;
    if (!valid || v[2] == 0 || v[2] > 5) return 0;
    const unsigned field = v[2], value = v[3];
    static constexpr unsigned maxima[] = {0, 3, lightCount - 1, 1, 1, 30};
    if (value > maxima[field]) return 0;
    int index = 0;
    if (field == 5) {
        while (index < awayCount && awayMinutes[index] != int(value))
            ++index;
        if (index == awayCount) return 0;
    }
    // A physical gesture in progress wins, including its release and any
    // revision bump it may trigger. Never apply a command to a stale snapshot.
    if (v[1] != s.revision || s.key >= 0) {
        s.ack = 2;
        return 0;
    }
    const uint32_t before = badge_prefs();
    switch (field) {
    case 1:
        s.mood = value;
        break;
    case 2:
        s.light = value;
        break;
    case 3:
        s.audio = value != 0;
        break;
    case 4:
        screen.automatic = value != 0;
        break;
    case 5:
        screen.offlineIndex = index;
        break;
    }
    settingsChanged(before);
    s.ack = 1;
    return 1;
}
static void choose() {
    if (s.audio) s.sound = 1;
    const uint32_t before = badge_prefs();
    switch (s.menu) {
    case Menu::Settings:
        switch (s.page) {
        case 0:
            s.light = (s.light + 1) % lightCount;
            break;
        case 1:
            screen.automatic = !screen.automatic;
            break;
        case 2:
            s.audio = !s.audio;
            s.sound = s.audio ? 2 : 0;
            break;
        case 3:
            selectMenu(Menu::Bluetooth, 0);
            break;
        }
        break;
    case Menu::Bluetooth:
        if (s.page == 0) {
            s.radio = !s.radio;
            if (!s.radio) badge_link(s.now, 0);
        } else {
            selectMenu(Menu::Unpair, 0); // Cancel is always selected on entry.
        }
        break;
    case Menu::Unpair:
        if (s.page == 0) {
            back();
        } else {
            s.unbind = true;
            s.radio = true;
            badge_link(s.now, 0);
            s.quota[0] = s.quota[1] = {};
            s.count = 0;
            s.receivedEpoch = s.sample = 0;
            selectMenu(Menu::Settings, -1);
        }
        break;
    case Menu::Ota:
        if (s.page == 0) {
            back();
        } else {
            s.otaRequested = true;
            selectMenu(Menu::Settings, -1);
        }
        break;
    }
    settingsChanged(before);
}
static void handleHold() {
    if (s.consumed || s.key < 0 || s.now - s.held < kHoldMs || s.code >= 0) return;
    s.consumed = true;
    s.redraw = true;
    if (s.page >= 0) {
        if (s.key == 1)
            back();
        else if (s.key == 0 && s.menu == Menu::Settings) {
            s.otaReturn = s.page;
            selectMenu(Menu::Ota, 0);
        }
        return;
    }
    if (s.key == 0) {
        s.wind = 0;
        perform(Act::breeze);
    }
    if (s.key == 1) {
        selectMenu(Menu::Settings, 0);
        perform(Act::none);
    }
    if (s.key == 2) {
        s.reveal = true;
        perform(Act::none);
    }
}
static void mask(uint16_t *buf, int a, int n) {
    for (int i = 0; i < n; i++) {
        int dy = std::max(29 - (i + a), i + a - 290);
        if (dy <= 0) continue;
        int k = 0;
        while ((30 - k) * (30 - k) + dy * dy > 900)
            ++k;
        std::fill_n(buf + i * 240, k, 0);
        std::fill_n(buf + i * 240 + 240 - k, k, 0);
    }
}

#include "actors.inc"
#include "views.inc"
#include "workshop.inc"
} // namespace
extern "C" {
void badge_init(uint32_t now, uint32_t prefs) {
    s = State{};
    screen = Display{};
    screen.offlineAt = now;
    s.lastTouch = s.now = s.frame = now;
    // Reject the whole record on a bad tag, nonzero reserved bits or invalid index.
    const int light = (prefs >> 4) & 7;
    if ((prefs & 0xffffe00cU) != prefsTag || light >= lightCount) return;
    if (!screen.restore(prefs)) return;
    s.mood = prefs & 3;
    s.light = light;
    s.audio = prefs & 128;
    s.radio = !(prefs & 256);
}
uint32_t badge_prefs() {
    return prefsTag | s.mood | (s.light << 4) | (s.audio ? 128 : 0) | (s.radio ? 0 : 256) | screen.prefs();
}
void badge_link(uint32_t now, int on) {
    s.now = now;
    bool connected = s.secure;
    s.secure = on && s.radio;
    if (!s.secure) {
        s.command = s.ack = 0;
        s.code = -1;
        // Do not inherit a P2 that arrived immediately before a dropped
        // connection's first snapshot. An established hold retains its timer.
        if (connected && !s.online) screen.request = screen.reason = 0;
        offline();
    }
}
void badge_sensors(int battery, int x, int y, int mic) {
    int b = cap(battery, -1, 100);
    if (b != s.power) s.redraw = true;
    s.power = b;
    s.tiltX = cap(x, -100, 100);
    s.tiltY = cap(y, -100, 100);
    s.level = cap(mic, 0, 100);
}
void badge_passkey(int code) {
    if (code == s.code) return;
    s.code = code >= 0 && code <= 999999 ? code : -1;
    s.redraw = true;
    if (s.code >= 0) {
        s.reveal = false;
        s.consumed = true;
        selectMenu(Menu::Settings, -1);
        perform(Act::none);
    }
}
void badge_key(uint32_t now, int key, int down) {
    if (key < 0 || key > 2) return;
    s.now = now;
    s.lastTouch = now;
    screen.offlineAt = now;
    s.redraw = true;
    if (down) {
        if (s.key >= 0) return;
        s.key = key;
        s.held = now;
        s.pressedInPortal = s.act == Act::portal;
        s.consumed = s.code >= 0 || screen.keyDown();
        if (s.consumed) return;
        if (s.act == Act::breeze) {
            s.wind = s.energy = 100;
            s.consumed = true;
        }
        return;
    }
    if (s.key != key) return;
    handleHold();
    s.key = -1;
    s.reveal = false;
    if (s.code >= 0 || s.consumed) return;
    if (s.page >= 0) {
        if (key == 2)
            choose();
        else {
            int rows = s.menu == Menu::Settings ? 4 : 2;
            s.page = (s.page + (key ? 1 : rows - 1)) % rows;
        }
        return;
    }
    if (s.audio) s.sound = 1;
    if (key == 0) {
        if (s.card)
            turnCard(false);
        else if (s.act == Act::portal)
            perform(Act::none);
        const uint32_t before = badge_prefs();
        s.mood = (s.mood + 1) % 4;
        settingsChanged(before);
    }
    if (key == 1) {
        if (s.pressedInPortal) {
            if (s.act == Act::portal) perform(Act::none);
        } else
            turnCard(!s.card);
    }
    if (key == 2) {
        if (!s.card)
            perform(Act::wave);
        else {
            if (now - s.tapped > 800) s.taps = 0;
            s.tapped = now;
            if (++s.taps == 3) perform(Act::portal);
        }
    }
}
int badge_receive(uint32_t now, const char *p) {
    if (!s.secure || !s.radio || !p) return 0;
    s.now = now;
    if (!strncmp(p, "C2,", 3)) return applyCommand(p + 3);
    if (!strncmp(p, "P2,", 3)) return screen.read(p + 3);
    if (!strncmp(p, "E2,", 3) && p[3] >= '1' && p[3] <= '7' && !p[4]) {
        if (!s.online) return 0;
        if ((p[3] == '1' || p[3] == '3') && canDeliver()) {
            const bool awarding = s.act == Act::award && now - s.start < uint32_t(dur(s.act));
            if (p[3] == '1') {
                if (!awarding) perform(Act::award);
            } else if (awarding) {
                s.sendAfterAward = true;
            } else if (s.act != Act::letter || now - s.start >= uint32_t(dur(s.act))) {
                perform(Act::letter);
            }
        }
        if (p[3] == '2' || p[3] == '7') ambient(Act::stretch);
        if (p[3] == '5') ambient(Act::alert);
        if (p[3] == '6') ambient(Act::celebrate);
        if (p[3] == '4' && s.act != Act::letter) ambient(Act::none);
        return 1;
    }
    if (strncmp(p, "S2,", 3)) return 0;
    p += 3;
    int64_t v[12] = {};
    for (int i = 0; i < 12; i++) {
        bool neg = *p == '-';
        if (neg) ++p;
        const char *first = p;
        while (*p >= '0' && *p <= '9') {
            if (p - first >= 10) return 0;
            v[i] = v[i] * 10 + (*p++ - '0');
        }
        if (p == first || v[i] > UINT32_MAX) return 0;
        if (neg) v[i] = -v[i];
        if (i < 11) {
            if (*p++ != ',') return 0;
        } else if (*p != '\0' && *p != ',')
            return 0;
    }
    uint64_t weather = 0;
    if (*p == ',') {
        ++p;
        const char *first = p;
        while (*p >= '0' && *p <= '9') {
            if (p - first >= 10) return 0;
            weather = weather * 10 + uint64_t(*p++ - '0');
        }
        if (p == first || *p || weather > 5) return 0;
    }
    if (v[0] < 1577836800 || v[1] < -840 || v[1] > 840 || v[2] < 0 || v[2] > 2 || v[3] < 0 || v[3] > 99999 ||
        v[4] < 0 || v[4] > 99999 || v[5] < 0 || v[5] > v[0] + 10)
        return 0;
    Window next[2];
    for (int i = 0; i < 2; i++) {
        const int k = 6 + 3 * i;
        if (v[k] < 0 || v[k] > 525600 || v[k + 1] < -1 || v[k + 1] > 100 || v[k + 2] < 0 ||
            (!v[k] && v[k + 1] != -1))
            return 0;
        next[i] = {(int)v[k], (int)v[k + 1], (uint32_t)v[k + 2]};
    }
    bool reconnect = !s.online, restored = false;
    const uint32_t prev = s.sample;
    s.online = true;
    screen.stayDark = false;
    s.last = s.sync = now;
    s.receivedEpoch = s.epoch = (uint32_t)v[0];
    s.zone = (int)v[1];
    s.idle = (int)v[2];
    s.active = (int)v[3];
    s.weather = (int)weather;
    s.table.set(now, s.active && !s.idle ? 100 : 0);
    s.auxiliary.set(now, s.active > 1 && !s.idle ? 100 : 0);
    // Only S2 owns today's total. Neither public animation modifies it.
    s.count = (int)v[4];
    s.sample = (uint32_t)v[5];
    for (int i = 0; i < 2; i++) {
        const Window w = s.quota[i], n = next[i];
        if (prev && s.sample > prev && w.mins == n.mins && w.left >= 0 && w.left < n.left && fresh(n) &&
            ((w.reset && s.sample >= w.reset) || (w.left < 20 && n.left >= 20)))
            restored = true;
        s.quota[i] = n;
    }
    if (reconnect)
        ambient(Act::open);
    else if (restored)
        ambient(Act::restore);
    s.redraw = true;
    return 1;
}
int badge_tick(uint32_t now, int *y0, int *y1) {
    s.now = now;
    if (s.epoch && now - s.sync >= 1000) {
        uint32_t delta = (now - s.sync) / 1000;
        if (secondsToday() < (int)delta) s.count = 0;
        s.epoch += delta;
        s.sync += delta * 1000;
    }
    if (s.online && now - s.last > 35000) offline();
    if (s.page >= 0 && now - s.lastTouch > 30000) {
        selectMenu(Menu::Settings, -1);
        s.consumed = true;
    }
    screen.update();
    if (screen.phase == Sleeping) return 0;
    handleHold();
    if (s.reveal && now - s.held > 15000) {
        s.reveal = false;
        s.redraw = true;
    }
    uint32_t elapsed = now - s.start;
    if (s.act == Act::breeze) {
        uint32_t dt = std::min<uint32_t>(now - s.windAt, 100u);
        s.windAt = now;
        s.pressure = std::min(70000, s.pressure + int(dt) * std::max(0, s.level - 8));
        s.energy = std::max(s.energy, s.pressure / 700);
    }
    if (s.act != Act::none && elapsed >= (uint32_t)dur(s.act)) {
        if (s.act == Act::breeze) {
            const int energy = s.energy;
            perform(Act::letter);
            s.energy = energy;
        } else
            perform(s.sendAfterAward ? Act::letter : Act::none);
        elapsed = 0;
    }
    if (s.act == Act::letter || s.act == Act::award) {
        int cue = s.act == Act::letter ? (elapsed >= 2230       ? 6
                                          : elapsed >= kThrowMs ? 5
                                                                : 0)
                                       : (elapsed >= 2290     ? 6
                                          : elapsed >= kPinMs ? 4
                                                              : 0);
        if (cue > s.cue && s.audio) s.sound = cue;
        s.cue = cue;
    }
    if (s.act == Act::portal) {
        int stage = portalStage(elapsed);
        if (s.audio && stage > s.cue) s.sound = stage == 4 ? 1 : 6 + stage;
        s.cue = stage;
    }
    if (s.flipping && now - s.flipped >= kFlipMs) {
        s.flipping = false;
        s.redraw = true;
    }
    if (s.taps && now - s.tapped > 800) {
        s.taps = 0;
        s.redraw = true;
    }
    if (s.switching && now - s.switched >= 360) {
        s.switching = false;
        s.redraw = true;
    }
    bool press = s.key >= 0 && !s.consumed;
    bool moving = s.flipping || s.act != Act::none || s.weather != 0 || specialDay() != 0 ||
                  (!s.card && (s.mood == 1 || (s.active && !s.idle))) ||
                  s.switching || press || (s.table.from != s.table.target && now - s.table.at < 650) ||
                  (s.auxiliary.from != s.auxiliary.target && now - s.auxiliary.at < 650);
    int delay = s.reveal                     ? (now - s.held < 900 ? 50 : 250)
                : s.page >= 0 || s.code >= 0 ? 250
                : moving                     ? 50
                                             : 125;
    if (s.power >= 0 && s.power <= 12) {
        bool interacting = press || s.flipping || s.switching || s.act != Act::none;
        delay = std::max(delay, interacting ? 100 : 250);
    }
    if (screen.phase == Dim) delay = std::max(delay, 250);
    if (screen.changing()) delay = s.power >= 0 && s.power <= 12 ? 100 : 50;
    if (!s.redraw && now - s.frame < (uint32_t)delay) return 0;
    if (s.act == Act::breeze) s.wind = std::max(s.wind - 5, s.level);
    // Sky, badge portrait and gestures fit in 11 strips. A pin lights the name below.
    // During a stop the caption is static until the camera reaches it. Keep
    // the last actually rendered stop, so a skipped transition invalidates it.
    int footer = -1;
    if (s.act == Act::portal) {
        int stage = portalStage(elapsed);
        if (stage < 4 && kFirstStop + stage * kStopMs - int(elapsed) >= 650) footer = stage;
    }
    bool portalFull = s.act == Act::portal && (footer < 0 || footer != s.portalFooter);
    s.portalFooter = footer;
    bool full = screen.changing() || s.redraw || s.reveal || s.page >= 0 || s.code >= 0 || s.flipping ||
                s.switching || (s.act == Act::award && elapsed >= kPinMs) || portalFull ||
                s.act == Act::open || s.act == Act::restore;
    // Keep a fixed cadence through variable SPI and BLE work. Do not chase
    // missed frames after a long stall or when a user input preempts a frame.
    if (s.redraw || now - s.frame >= 2u * delay)
        s.frame = now;
    else
        s.frame += delay;
    s.redraw = false;
    *y0 = 0;
    *y1 = full ? 320 : 220;
    return 1;
}
void badge_render(uint16_t *dst, int y, int rows) {
    if (!dst || y < 0 || y >= 320 || rows <= 0 || rows > 320 - y) return;
    bool flip = s.reveal && s.code < 0;
    pixels = dst;
    top = flip ? 320 - y - rows : y;
    bottom = top + rows;
    if (s.code >= 0)
        pairing();
    else if (screen.changing())
        restScene(screen.progress(), screen.phase == Rising);
    else if (flip)
        dashboard();
    else if (s.page >= 0)
        settings();
    else
        workshop();
    if (flip) std::reverse(dst, dst + rows * 240);
    mask(dst, y, rows);
}
int badge_sleeping() {
    return screen.phase == Sleeping;
}
int badge_power_phase() {
    return screen.phase;
}
int badge_brightness() {
    if (badge_sleeping()) return 0;
    int val = lightLevels[s.light];
    if (s.power >= 0 && s.power <= 12) val = std::min(val, 15);
    if (screen.phase == Dim) val = std::min(val, 15);
    if (screen.changing()) {
        int darken = cap(screen.progress() - 620, 0, 380);
        val = std::max(1, (val * (380 - darken) + 189) / 380);
    }
    return val;
}
void badge_report(uint8_t *out) {
    if (!out) return;
    out[0] = 0x52;
    out[1] = 2;
    out[2] = uint8_t(s.revision);
    out[3] = uint8_t(s.revision >> 8);
    out[4] = uint8_t(s.command);
    out[5] = uint8_t(s.command >> 8);
    out[6] = s.ack;
    out[7] = s.power < 0 ? 255 : uint8_t(s.power);
    out[8] = uint8_t(s.light);
    out[9] = uint8_t(badge_brightness());
    out[10] = uint8_t(s.mood);
    out[11] = (screen.automatic ? 1 : 0) | (s.audio ? 2 : 0) | (screen.peek ? 4 : 0);
    out[12] = uint8_t(screen.phase);
    out[13] = uint8_t(awayMinutes[screen.offlineIndex]);
    out[14] = uint8_t(screen.peekSeconds());
    out[15] = uint8_t(screen.holdMs ? 6 : screen.reason);
}
int badge_mic() {
    return s.act == Act::breeze && s.now - s.start < 3000;
}
int badge_bluetooth() {
    return s.radio;
}
int badge_sound() {
    int n = screen.dark() ? 0 : s.sound;
    s.sound = 0;
    return n;
}
int badge_unpair() {
    bool u = s.unbind;
    s.unbind = false;
    return u;
}
int badge_ota() {
    bool o = s.otaRequested;
    s.otaRequested = false;
    return o;
}
} // extern C

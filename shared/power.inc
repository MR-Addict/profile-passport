// Display policy uses unsigned elapsed milliseconds across the 32-bit timer wrap.
// Resting is independent of authentication, the public mood and the activity pose.
enum Phase { Lit, Fading, Sleeping, Rising, Dim };
// The first value is the default. This order also defines the persisted index.
static constexpr int awayMinutes[] = {10, 0, 1, 5, 30};
static constexpr int awayCount = sizeof(awayMinutes) / sizeof(awayMinutes[0]);
struct Display {
    Phase phase = Lit;
    int request = 0, reason = 0, offlineIndex = 0;
    uint32_t changed = 0, offlineAt = 0, holdAt = 0, holdMs = 0;
    bool automatic = true, stayDark = false, peek = false;

    bool changing() const { return phase == Fading || phase == Rising; }
    bool dark() const { return phase == Sleeping || phase == Fading; }
    bool requestsSleep() const { return request == 2 && (automatic || reason == 5); }
    int peekSeconds() const {
        uint32_t elapsed = s.now - s.lastTouch;
        return peek && elapsed < 60000 ? 60 - int(elapsed / 1000) : 0;
    }
    int progress() const {
        if (phase == Fading) return int(std::min<uint32_t>(3000u, s.now - changed)) / 3;
        if (phase == Rising) return 1000 - int(std::min<uint32_t>(1500u, s.now - changed)) * 2 / 3;
        return phase == Sleeping ? 1000 : 0;
    }
    void change(Phase target) {
        if (target == phase) return;
        int old = progress();
        changed = s.now;
        if (target == Rising) changed -= (1000 - old) * 3 / 2;
        if (target == Fading) changed -= old * 3;
        phase = target;
        s.redraw = true;
    }
    void lostLink() {
        offlineAt = s.now;
        stayDark = dark() || (requestsSleep() && !peek);
        request = reason = 0;
    }
    bool keyDown() {
        offlineAt = s.now;
        stayDark = false;
        if (dark() || requestsSleep()) {
            peek = true;
            if (dark()) {
                change(Rising);
                return true; // consume down, hold and up as a single wake gesture
            }
        }
        if (phase == Rising) change(Lit);
        return false;
    }
    void update() {
        const uint32_t now = s.now;
        if (holdMs && now - holdAt >= holdMs) {
            holdMs = 0;
            if (reason == 6) reason = 0;
        }
        if (peek && now - s.lastTouch >= 60000) peek = false;
        const uint32_t away = awayMinutes[offlineIndex] * 60000u;
        bool due = s.online ? requestsSleep() : stayDark || (automatic && away && now - offlineAt >= away);
        due = due && !holdMs && !peek;
        if (s.code >= 0) {
            change(Lit);
            return;
        }
        if (due) {
            if (!dark()) {
                bool privateScreen = s.reveal || s.page >= 0;
                s.reveal = false;
                s.page = -1;
                s.menu = Menu::Settings;
                s.consumed = true;
                s.sound = s.wind = 0;
                s.act = Act::none;
                s.taps = 0;
                s.card = s.flipping = s.sendAfterAward = false;
                change(privateScreen ? Sleeping : Fading);
            }
            if (phase == Fading && now - changed >= 3000) change(Sleeping);
            // Keep the screen off even if the offline timer wraps weeks later.
            if (!s.online) stayDark = true;
            return;
        }
        if (dark()) change(Rising);
        if (phase == Rising && now - changed < 1500) return;
        bool dim = s.online && automatic && request == 1 && !holdMs && !peek;
        change(dim ? Dim : Lit);
    }
    // Power intent never changes persistent settings. The local switch and
    // authenticated C2 writes edit the same device-owned value.
    bool read(const char *p) {
        unsigned v[3] = {};
        if (!unsignedTuple(p, v) || v[0] > 2 || v[1] > 6 || v[2] > 3600) return false;
        if ((v[0] == 0 && v[1] != 0 && v[1] != 6) || (v[0] == 1 && v[1] != 1) ||
            (v[0] == 2 && (v[1] < 1 || v[1] > 5)) || (v[2] > 0) != (v[1] == 6))
            return false;
        if (v[0] != 2 || request != 2) peek = false;
        request = v[0];
        reason = v[1];
        holdAt = s.now;
        holdMs = v[2] * 1000u;
        return true;
    }
    uint32_t prefs() const { return (automatic ? 0 : 512) | (offlineIndex << 10); }
    bool restore(uint32_t value) {
        const int index = (value >> 10) & 7;
        if (index >= awayCount) return false;
        automatic = !(value & 512);
        offlineIndex = index;
        return true;
    }
} screen;

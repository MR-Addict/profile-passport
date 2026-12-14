#include "mock.hpp"
int main(int argc, char **argv) {
    Demo d;
    if (argc > 1) d.hour = atoi(argv[1]);
    if (argc > 2) d.pc = atoi(argv[2]);
    if (argc > 3) d.jobs = atoi(argv[3]);
    d.init();
    d.run(1200);
    const char *action = argc > 4 ? argv[4] : "";
    if (!strcmp(action, "off")) {
        d.online = false;
        d.update(1250);
    }
    if (!strcmp(action, "wave")) d.key(1300, 2);
    if (!strcmp(action, "award")) {
        ++d.completed;
        d.update(1300);
        if (!badge_receive(1300, "E2,1")) return 1;
    }
    if (!strcmp(action, "letter") && !badge_receive(1300, "E2,3")) return 1;
    if (!strcmp(action, "card")) d.key(1300, 1);
    if (!strcmp(action, "peek") || !strcmp(action, "dual")) {
        d.dual = !strcmp(action, "dual");
        d.update(1300);
        badge_key(1300, 2, 1);
    }
    if (!strcmp(action, "pair")) badge_passkey(123456);
    const uint32_t target = 1300 + (argc > 5 ? atoi(argv[5]) : 1440);
    if (!strcmp(action, "wind")) {
        badge_key(1300, 0, 1);
        badge_sensors(78, 0, 0, 99);
        for (uint32_t t = 1820; t < target; t += 50) d.run(t);
    }
    if (!strcmp(action, "menu")) badge_key(1300, 1, 1);
    if (!strcmp(action, "coffee")) {
        d.idle = 1;
        d.update(1300);
    }
    d.run(target, 1);
    d.write();
    return std::ferror(stdout) ? 1 : 0;
}

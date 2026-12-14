// Record the actual public transition. The black hold represents zero backlight.
#include "mock.hpp"
int main() {
    Demo d;
    d.hour = 17;
    d.jobs = 1;
    d.completed = 7;
    d.init();
    d.run(1200);
    for (uint32_t t = 0; t < 9000; t += 50) {
        uint32_t m = t + 1250;
        if (t == 1500) {
            d.idle = 1;
            d.update(m);
            if (!badge_receive(m, "P2,2,2,0")) return 1;
        }
        if (t == 5500) {
            d.idle = 0;
            d.hour = 6;
            d.jobs = 0;
            if (!badge_receive(m, "P2,0,0,0")) return 1;
            d.update(m);
        }
        if (t == 7250) d.key(m, 2);
        d.run(m);
        if (badge_sleeping()) std::fill_n(d.frame, 240 * 320, 0);
        d.write();
    }
}

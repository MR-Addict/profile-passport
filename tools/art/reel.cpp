// Director for an uncut 20 Hz capture of the device renderer. No external frame images.
#include "mock.hpp"
int main() {
    Demo d;
    d.hour = 6;
    d.jobs = 0;
    d.boats = 2;
    d.init();
    for (uint32_t m = 0; m < 36000; m += 50) {
        switch (m) {
        case 1800:
            d.key(m, 2);
            break;
        case 4000:
            d.hour = 14;
            d.jobs = 1;
            d.update(m);
            badge_receive(m, "E2,4");
            break;
        case 6200:
            d.jobs = 2;
            d.update(m);
            break;
        case 7600:
            d.jobs = 0;
            ++d.boats;
            d.update(m);
            badge_receive(m, "E2,1");
            break;
        case 10900:
            d.hour = 17;
            d.pc = 12;
            d.update(m);
            d.key(m, 0);
            break;
        case 12500:
            d.pc = 100;
            d.update(m);
            break;
        case 15600:
            d.key(m, 1);
            break;
        case 21300:
            d.hour = 22;
            d.boats = 11;
            d.update(m);
            break;
        case 21800:
            badge_key(m, 0, 1);
            break;
        case 22500:
            badge_key(m, 0, 0);
            break;
        case 25600:
            d.online = false;
            d.update(m);
            break;
        case 28800:
            d.online = true;
            d.idle = 1;
            d.update(m);
            break;
        case 32000:
            d.jobs = 1;
            d.idle = 0;
            d.update(m);
            break;
        case 32500:
            d.key(m, 0);
            break;
        case 32800:
            d.key(m, 0);
            break;
        case 33100:
            d.key(m, 0);
            break;
        case 33400:
            badge_receive(m, "E2,3");
            break;
        }
        badge_sensors(d.battery, 0, 0, m > 22500 && m < 24900 ? int(m % 500) / 10 + 49 : 0);
        d.run(m);
        d.write();
    }
}

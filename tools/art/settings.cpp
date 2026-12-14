// Exercise actual badge gestures through the public API. Each frame comes
// from the same 20-row RGB565 renderer as the physical device.
#include "mock.hpp"
int main() {
    Demo demo;
    demo.init();
    uint32_t now = 1200;
    demo.run(now);
    auto press = [&](int k) { demo.key(now += 90, k); };
    auto capture = [&] {
        demo.run(now += 60, 1);
        demo.write();
    };
    badge_key(now, 1, 1);
    badge_key(now += 630, 1, 0);
    press(2); // Cycle 42% -> 68% -> 100% to exercise the longest readout.
    press(2);
    capture();
    press(1);
    press(2); // Automatic standby off
    capture();
    press(1);
    press(2); // Sound on
    capture();
    press(1);
    capture(); // Bluetooth entry
    press(2);
    capture(); // Connected
    press(2);
    press(1);
    capture(); // Bluetooth off
    press(2);
    capture(); // Default action is Cancel
    press(1);
    capture(); // Selection only, no unpair
    return std::ferror(stdout) ? 1 : 0;
}

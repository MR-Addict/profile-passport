// Personal pass / stage actors. Pure functions of the current shot and time.
// Pixel layers are constexpr: no live heap, animation buffers or sprite decoder.
static void boat(int x, int y, int scale, bool dark); // shared at release with sea.inc
namespace actor {
#include "art/pixels.inc"
#include "art/portrait.inc"
#include "art/jacket.inc"
#include "art/props.inc"
#include "art/acting.inc"
#include "art/sprout.inc"
#include "art/slumber.inc"
} // namespace actor
static void cael(int cx, int base, uint32_t ms, int pose, int t, int phase) {
    if (base + 7 <= top || base - 106 >= bottom) return;
    actor::drawCael(cx - 45, base - 98, int(ms % 100000000u), pose, t, phase & 3);
}
static void yaya(int cx, int base, uint32_t ms, int pose, int t, int wind) {
    if (base + 6 <= top || base - 60 >= bottom) return;
    actor::drawYaya(cx, base, int(ms % 100000000u), pose, t, wind);
}

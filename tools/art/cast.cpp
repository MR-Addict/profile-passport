// Character reference sheet. Render the layers at native resolution without
// the workbench so the expression, hand positions and seed are visible.
#include "../../shared/badge.cpp"
#include <array>
namespace {
constexpr int W = 648, H = 548;
std::array<uint16_t, W * H> page;
std::array<uint16_t, 240 * 160> tile;
constexpr Color slate = 0x162737;
struct Study {
    int pose, ms, t;
    const char *name;
};
constexpr Study poses[] = {{0, 512, 0, "IDLE"},     {1, 1500, 0, "TYPING"},      {8, 645, 0, "PARALLEL"},
                           {2, 1640, 710, "HELLO"}, {3, 2050, 950, "STRETCH"},   {6, 3200, 0, "COFFEE"},
                           {4, 1840, 1300, "FOLD"}, {5, 1110, 1140, "INFINITY"}, {7, 4680, 1000, "AT SEA"}};
void move(int x, int y, int w, int h) {
    for (int j = 0; j < h; j++)
        std::copy_n(tile.data() + j * 240, w, page.data() + x + (y + j) * W);
}
void clear(Color bg) {
    tile.fill(rgb(bg));
}
void study(int i) {
    clear(slate);
    auto a = poses[i];
    for (int y = 11; y < 140; y += 8)
        for (int x = 10; x < 196; x += 8)
            px(x, y, 0x294458);
    for (int x : {10, 194}) {
        int k = x == 10 ? 1 : -1;
        for (int y : {11, 131}) {
            line(x, y, x + 4 * k, y, 0x78959f);
            box(x, y == 11 ? y : y - 4, 1, 5, 0x78959f);
        }
    }
    box(22, 121, 161, 1, 0x3c5664);
    oval(83, 122, 49, 3, ink);
    oval(154, 122, 21, 2, ink);
    cael(77, 120, a.ms, a.pose, a.t, i == 8 ? 3 : 1);
    yaya(156, 122, a.ms, a.pose, a.t, i == 8 ? 95 : 0);
    if (a.pose == 4) airplane(161, 45, -1);
    if (a.pose == 2) sparkle(153, 48, 4, cream);
    if (a.pose == 5) {
        std::array<uint16_t, 240 * 160> miniature{};
        pixels = miniature.data();
        innerSpace(2, 0, 1);
        pixels = tile.data();
        for (int row = 0; row < 24; row++)
            std::copy_n(miniature.data() + (117 + row) * 240 + 99, 18, pixels + (78 + row) * 240 + 82);
        sparkle(145, 50, 2, mint);
        sparkle(158, 39, 4, cream);
    }
    if (a.pose == 7) {
        boat(123, 124, 9, true);
        box(127, 65, 30, 1, pale);
        box(143, 60, 9, 1, pale);
    }
    if (a.pose == 1 || a.pose == 8) {
        cut(53, 120, 73, 7, 1, ink);
        for (int y = 0; y < 2; y++)
            for (int x = 0; x < 13; x++)
                box(56 + 5 * x, 121 + y * 3, 4, 2, (x + y == 8) ? coral : 0xa2bee5);
    }
    char num[3] = {'0', char('1' + i), 0};
    label(12, 139, num, coral);
    label(34, 139, a.name, cream);
    for (int n = 0; n < 9; n++)
        box(143 + n * 5, 141, 3, n == i ? 5 : 2, n == i ? mint : 0x365063);
    move(11 + (i % 3) * 211, 54 + (i / 3) * 160, 204, 154);
}
} // namespace
int main() {
    pixels = tile.data();
    top = 0;
    bottom = 160;
    page.fill(rgb(ink));
    clear(ink);
    label(1, 7, "CAEL", cream, 4);
    sparkle(105, 20, 4, coral);
    label(117, 13, "YAYA", mint, 2);
    move(16, 7, 187, 42);
    clear(ink);
    label(0, 11, "FOLDAWAY STUDIO", cream);
    label(0, 25, "CHARACTER STUDIES  /  01", pale);
    move(243, 7, 196, 42);
    clear(ink);
    const Color palette[] = {0x1b3142, 0x4a354a, 0xf19f75, coral, cream, mint, 0x4bb6ad};
    for (int k = 0; k < 7; k++)
        box(18 * k, 16, 15, 14, palette[k]);
    move(504, 7, 128, 42);
    for (int i = 0; i < 9; i++)
        study(i);
    return fwrite(page.data(), sizeof(uint16_t), page.size(), stdout) == page.size() ? 0 : 1;
}

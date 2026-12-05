/* minimap_test.c (2026-12-04): the mini-map's picture (src\minimap.h) checked on the processor, work\PLAN-minimap.md
   pass marks (b) and (c). No game files, no window, no GPU.
     clang %CLANG_FLAGS% -O1 -I src -o build\tmp\minimap_test.exe tests\minimap_test.c && build\tmp\minimap_test.exe
   (b) a tile not seen is never drawn: on synthetic seen-maps (random codes, every code 0..255 somewhere, doors,
       water, lava), for many player places (the edges and corners too), every pixel of an unseen tile's cell, and of
       a cell off the map, is exactly the background; every seen tile's cell is not all background. The
       tile-selection function says shown for types 1..9 alone.
   (c) the arrow: the 8 compass headings (and every bucket's middle) give the right direction, and the drawn arrow's
       farthest pixel from the middle lies that way. Prints PASS / FAIL lines; exit 0 when all pass. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "minimap.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf(" FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const MmColours K = {
    .bg = 0xC0405878u, .floor = 0xE0344860u, .water = 0xE0844444u, .lava = 0xE0288090u, .edge_dark = 0xFF203044u,
    .edge_light = 0xE0506888u, .door = 0xFF042848u, .mark = 0xE03C3C54u, .frame = 0xFF1C2838u,
    .arrow = 0xFFC8ECF8u, .arrow_edge = 0xFF0E1620u,
};

static unsigned rng = 12345;
static unsigned rnd(void) { rng = rng * 1103515245u + 12345u; return rng >> 8; }

/* (b) on one map, one place: every cell checked */
static void check_cells(const unsigned char *pm, int tx, int ty, int c, int f)
{
    int side = mm_side(c, f);
    unsigned *img = malloc((size_t)side * side * sizeof *img);
    mm_tiles(img, c, f, pm, tx, ty, &K);
    for (int j = 0; j < MM_TILES; j++)
        for (int i = 0; i < MM_TILES; i++) {
            int mx = tx - MM_HALF + i, my = ty + MM_HALF - j;
            int in = mx >= 0 && my >= 0 && mx < 64 && my < 64;
            int seen = in && mm_tile_shown(pm[my * 64 + mx]);
            int bgall = 1;
            for (int v = 0; v < c; v++)
                for (int u = 0; u < c; u++)
                    if (img[(size_t)(f + j * c + v) * side + f + i * c + u] != K.bg) bgall = 0;
            if (!seen) CHECK(bgall, "unseen cell drawn: tile (%d, %d) code 0x%02X, player (%d, %d), c %d", mx, my,
                             in ? pm[my * 64 + mx] : 0, tx, ty, c);
            else CHECK(!bgall, "seen cell left blank: tile (%d, %d) code 0x%02X", mx, my, pm[my * 64 + mx]);
        }
    /* the frame: f pixels all round */
    for (int y = 0; y < side; y++)
        for (int x = 0; x < side; x++)
            if (x < f || y < f || x >= side - f || y >= side - f) CHECK(img[(size_t)y * side + x] == K.frame, "frame pixel %d,%d", x, y);
    free(img);
}

int main(void)
{
    static unsigned char pm[64 * 64];
    /* the selection function alone: every code */
    for (int code = 0; code < 256; code++) {
        int t = code & 0xF;
        CHECK(mm_tile_shown((unsigned char)code) == (t >= 1 && t <= 9), "mm_tile_shown(0x%02X)", code);
    }
    /* (b) maps: 1. every code 0..255 laid over the map in turn; 2. random maps, half unseen (0 or 10..15) */
    for (int i = 0; i < 64 * 64; i++) pm[i] = (unsigned char)(i * 7 + 3);
    for (int c = 3; c <= 16; c += 13)
        for (int ty = 0; ty < 64; ty += 9)
            for (int tx = 0; tx < 64; tx += 9) check_cells(pm, tx, ty, c, c > 8 ? 2 : 1);
    for (int map = 0; map < 40; map++) {
        for (int i = 0; i < 64 * 64; i++) {
            unsigned r = rnd();
            if (r % 2) pm[i] = (r >> 4) % 7 == 0 ? 0 : (unsigned char)(10 + (r >> 8) % 6) | (unsigned char)((r >> 12) & 0xF0);
            else pm[i] = (unsigned char)(1 + (r >> 4) % 9) | (unsigned char)(((r >> 8) % 3) << 4) | (unsigned char)(((r >> 12) % 4) << 6);
        }
        check_cells(pm, (int)(rnd() % 64), (int)(rnd() % 64), 4 + map % 12, 1 + map % 3);
        check_cells(pm, 0, 0, 14, 2), check_cells(pm, 63, 63, 14, 2), check_cells(pm, 0, 63, 5, 1), check_cells(pm, 63, 0, 5, 1);
    }
    /* an all-unseen map: nothing but the background inside the frame, whatever the arrow */
    memset(pm, 0, sizeof pm);
    check_cells(pm, 32, 32, 14, 2);
    for (int i = 0; i < 64 * 64; i++) pm[i] = (unsigned char)(10 + i % 6);
    check_cells(pm, 32, 32, 14, 2);
    printf("(b) unseen tiles never drawn: %s (%d checks)\n", fails ? "FAIL" : "PASS", checks);

    /* (c) the arrow */
    int fails_b = fails;
    static const struct { const char *name; int facing; float dx, dy; } dirs[8] = {
        {"N", 0x0000, 0, -1}, {"NE", 0x2000, 1, -1}, {"E", 0x4000, 1, 0}, {"SE", 0x6000, 1, 1},
        {"S", 0x8000, 0, 1}, {"SW", 0xA000, -1, 1}, {"W", 0xC000, -1, 0}, {"NW", 0xE000, -1, -1},
    };
    for (int k = 0; k < 8; k++) {
        for (int wob = -0x07FF; wob <= 0x07FF; wob += 0x07FF) {   /* (within half a bucket: the same arrow) */
            int fc = (dirs[k].facing + wob) & 0xFFFF;
            CHECK(mm_bucket(fc) == k * 2, "%s facing 0x%04X: bucket %d, not %d", dirs[k].name, fc, mm_bucket(fc), k * 2);
        }
        float dx, dy, l = sqrtf(dirs[k].dx * dirs[k].dx + dirs[k].dy * dirs[k].dy);
        mm_arrow_dir(mm_bucket(dirs[k].facing), &dx, &dy);
        CHECK(fabsf(dx - dirs[k].dx / l) < 1e-4f && fabsf(dy - dirs[k].dy / l) < 1e-4f, "%s: arrow (%.3f, %.3f)", dirs[k].name, dx, dy);
        /* drawn: the arrow's pixel farthest from the middle lies that way (within 30 degrees) */
        int c = 14, f = 2, side = mm_side(c, f);
        unsigned *img = malloc((size_t)side * side * sizeof *img);
        memset(pm, 0, sizeof pm);
        mm_build(img, c, f, pm, 32, 32, dirs[k].facing, &K);
        float cx = f + MM_HALF * c + c * 0.5f, cy = cx, best = -1, bx = 0, by = 0;
        for (int y = 0; y < side; y++)
            for (int x = 0; x < side; x++)
                if (img[(size_t)y * side + x] == K.arrow) {
                    float ex = x + 0.5f - cx, ey = y + 0.5f - cy, d = ex * ex + ey * ey;
                    if (d > best) best = d, bx = ex, by = ey;
                }
        float cosang = best > 0 ? (bx * dirs[k].dx + by * dirs[k].dy) / (sqrtf(best) * l) : -1;
        CHECK(cosang > 0.866f, "%s: the drawn arrow's tip at (%.1f, %.1f) from the middle", dirs[k].name, bx, by);
        free(img);
    }
    for (int b = 0; b < MM_BUCKETS; b++) CHECK(mm_bucket(b * 0x1000) == b, "bucket of 0x%04X", b * 0x1000);
    printf("(c) the arrow's 8 directions: %s\n", fails > fails_b ? "FAIL" : "PASS");
    printf("%s: %d checks, %d failed\n", fails ? "FAIL" : "PASS", checks, fails);
    return fails != 0;
}

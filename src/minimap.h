/* minimap.h (2026-12-04): the mini-map's picture, the Esc menu's Display row "Mini-map" (work\PLAN-minimap.md).
   Pure: no state, no I/O, so tests\minimap_test.c checks it on the processor. uwview.c's uwv_minimap keeps the
   picture and lays it over the HUD layer.

   The map is the one the full map draws (uwconv.c draw_map: PlayersMap's codes, AUTOMAP.C, merged with
   seenmap.c's): a byte a tile, [y][x], y north. Bits 0..3 the tile type: 1..9 a tile the player saw (1 open, 2..5
   the diagonals, 6..9 the slopes), 0 nothing, 10..15 passed but not seen (only its neighbour's side tells of it).
   Bits 4..5 the floor's terrain (1 water, 2 lava), 6..7 a door (0x40) or a mark (0x80, 0xC0).

   The picture: MM_TILES tiles a side, north up, the player's tile in the middle; c pixels a tile, a frame of f
   pixels round it. A tile is drawn only when it was seen (mm_tile_shown), and only inside its own cell (its sides
   too, unlike the full map's, which spill a pixel into the neighbour): an unseen tile's cell keeps the background.
   Pixels as the HUD layer has them: 0xAABBGGRR. */
#ifndef MINIMAP_H
#define MINIMAP_H
#include <math.h>
#include <stddef.h>

#define MM_TILES 15                 /* tiles a side (odd: the player's in the middle) */
#define MM_HALF (MM_TILES / 2)
#define MM_BUCKETS 16               /* the arrow's headings (a picture made again only when it changes bucket) */

typedef struct {
    unsigned bg;                    /* the parchment: not seen (a little transparent) */
    unsigned floor, water, lava;    /* a seen tile's floor by its terrain */
    unsigned edge_dark, edge_light; /* a side to rock or the unknown; a side where the way goes on (code 11) */
    unsigned door, mark;            /* a door's mark; the 0x80 / 0xC0 marks */
    unsigned frame, arrow, arrow_edge;
} MmColours;

/* a tile the player saw: drawn. Anything else (0, 10..15) never is */
static inline int mm_tile_shown(unsigned char code)
{
    int t = code & 0xF;
    return t >= 1 && t <= 9;
}

/* the heading's bucket: PlayerFacing (a full turn 0x10000, 0 north, 0x4000 east: the game moves by (sin, cos) of
   it, MOTION.C space_to_motion), rounded to the nearest of MM_BUCKETS */
static inline int mm_bucket(int facing)
{
    return (((unsigned)facing & 0xFFFFu) + (0x10000u / MM_BUCKETS / 2)) / (0x10000u / MM_BUCKETS) % MM_BUCKETS;
}

/* the arrow's direction on the picture for a bucket: x right, y DOWN (north is up) */
static inline void mm_arrow_dir(int bucket, float *dx, float *dy)
{
    float a = (float)bucket * (6.28318531f / MM_BUCKETS);
    *dx = sinf(a), *dy = -cosf(a);
}

/* the picture's side in pixels */
static inline int mm_side(int c, int f) { return MM_TILES * c + 2 * f; }

/* the tiles (no arrow): img is mm_side(c, f) squared. pm the map, (tx, ty) the player's tile */
static inline void mm_tiles(unsigned *img, int c, int f, const unsigned char *pm, int tx, int ty, const MmColours *k)
{
    int side = mm_side(c, f), ew = c >= 6 ? c / 6 : 1;   /* (a side's width) */
    for (int y = 0; y < side; y++)
        for (int x = 0; x < side; x++)
            img[(size_t)y * side + x] = x < f || y < f || x >= side - f || y >= side - f ? k->frame : k->bg;
    for (int j = 0; j < MM_TILES; j++)
        for (int i = 0; i < MM_TILES; i++) {
            int mx = tx - MM_HALF + i, my = ty + MM_HALF - j;   /* (row 0 the northmost) */
            if (mx < 0 || my < 0 || mx > 63 || my > 63) continue;
            unsigned char code = pm[my * 64 + mx];
            if (!mm_tile_shown(code)) continue;
            int t = code & 0xF, shade = code >> 4 & 3, kind = code & 0xC0, tt = t >= 6 ? 1 : t;
            unsigned fl = shade == 1 ? k->water : shade == 2 ? k->lava : k->floor;
            if (kind == 0x80 || kind == 0xC0) fl = k->mark;
            /* the sides drawn: every side, or a diagonal's two (uwconv_draw.c's diag_side, as the full map) */
            int want[4] = {1, 1, 1, 1}, edge[4] = {0, 0, 0, 0};
            if (t >= 2 && t <= 5) {
                static const signed char diag_side[4] = {1, 2, 0, 3};
                int d = diag_side[t - 2];
                for (int s = 0; s < 4; s++) want[s] = s == d || s == ((d + 1) & 3);
            }
            for (int s = 0; s < 4; s++) {   /* 0 north (y + 1), 1 east, 2 south, 3 west */
                int nx = mx + (s == 1) - (s == 3), ny = my + (s == 0) - (s == 2);
                int nt = nx >= 0 && nx < 64 && ny >= 0 && ny < 64 ? pm[ny * 64 + nx] & 0xF : 0;
                if (want[s] && !(nt >= 1 && nt <= 9)) edge[s] = nt == 11 ? 2 : 1;
            }
            int x0 = f + i * c, y0 = f + j * c;
            for (int v = 0; v < c; v++)
                for (int u = 0; u < c; u++) {
                    /* the diagonals' halves as the full map's map_tile: a across, b up, 0..3 */
                    float a = (u + 0.5f) * 3.0f / c, b = 3.0f - (v + 0.5f) * 3.0f / c, d = a - b, e = a + b - 3.0f;
                    const float band = 0.5f;
                    int p = 1;
                    switch (tt) {
                    case 2: p = d > -band && d < band ? 2 : d > 0 ? 1 : 0; break;
                    case 3: p = e > -band && e < band ? 2 : e < 0 ? 1 : 0; break;
                    case 4: p = e > -band && e < band ? 2 : e > 0 ? 1 : 0; break;
                    case 5: p = d > -band && d < band ? 2 : d < 0 ? 1 : 0; break;
                    }
                    unsigned px = p == 1 ? fl : p == 2 ? k->edge_dark : k->bg;
                    int on = -1;   /* the side this pixel is on, if any */
                    if (v < ew && edge[0]) on = 0;
                    else if (u >= c - ew && edge[1]) on = 1;
                    else if (v >= c - ew && edge[2]) on = 2;
                    else if (u < ew && edge[3]) on = 3;
                    if (on >= 0 && p) px = edge[on] == 2 ? k->edge_light : k->edge_dark;
                    /* a door: a dark mark in the middle third */
                    if (kind == 0x40 && u >= c / 3 && u < c - c / 3 && v >= c / 3 && v < c - c / 3) px = k->door;
                    img[(size_t)(y0 + v) * side + x0 + u] = px;
                }
        }
}

/* the point (px, py) inside the triangle (a, b, c) (either winding) */
static inline int mm_in_tri(float px, float py, float ax, float ay, float bx, float by, float cx, float cy)
{
    float d1 = (px - bx) * (ay - by) - (ax - bx) * (py - by);
    float d2 = (px - cx) * (by - cy) - (bx - cx) * (py - cy);
    float d3 = (px - ax) * (cy - ay) - (cx - ax) * (py - ay);
    int neg = d1 < 0 || d2 < 0 || d3 < 0, pos = d1 > 0 || d2 > 0 || d3 > 0;
    return !(neg && pos);
}
/* the arrow's shape at scale r (pixels from the middle to its tip), turned to (dx, dy): a notched head */
static inline int mm_in_arrow(float px, float py, float cx, float cy, float dx, float dy, float r)
{
    float qx = -dy, qy = dx;   /* across */
    float tx = cx + dx * r, ty = cy + dy * r;
    float lx = cx - dx * r * 0.5f + qx * r * 0.6f, ly = cy - dy * r * 0.5f + qy * r * 0.6f;
    float rx = cx - dx * r * 0.5f - qx * r * 0.6f, ry = cy - dy * r * 0.5f - qy * r * 0.6f;
    float nx = cx - dx * r * 0.15f, ny = cy - dy * r * 0.15f;
    return mm_in_tri(px, py, tx, ty, lx, ly, nx, ny) || mm_in_tri(px, py, tx, ty, nx, ny, rx, ry);
}
/* the player's arrow over the middle tile, a dark edge round it */
static inline void mm_arrow(unsigned *img, int c, int f, int bucket, const MmColours *k)
{
    int side = mm_side(c, f);
    float dx, dy, cx = f + MM_HALF * c + c * 0.5f, cy = cx, r = c * 0.75f, edge = c >= 8 ? c / 8.0f : 1.0f;
    mm_arrow_dir(bucket, &dx, &dy);
    int x0 = (int)(cx - r - edge - 2), x1 = (int)(cx + r + edge + 2);
    for (int y = x0; y <= x1; y++)
        for (int x = x0; x <= x1; x++) {
            if (x < f || y < f || x >= side - f || y >= side - f) continue;
            float px = x + 0.5f, py = y + 0.5f;
            if (mm_in_arrow(px, py, cx, cy, dx, dy, r)) img[(size_t)y * side + x] = k->arrow;
            else if (mm_in_arrow(px, py, cx, cy, dx, dy, r + edge * 1.6f)) img[(size_t)y * side + x] = k->arrow_edge;
        }
}

/* the whole picture: the tiles, then the arrow */
static inline void mm_build(unsigned *img, int c, int f, const unsigned char *pm, int tx, int ty, int facing,
                            const MmColours *k)
{
    mm_tiles(img, c, f, pm, tx, ty, k);
    mm_arrow(img, c, f, mm_bucket(facing), k);
}
#endif

/* uwacoustic.c: casts our sound rays over the level's tile grid (see uwacoustic.h): a ray's first hit, the room's
   size and reverb time from a ball of rays, what stands between a sound and the listener (doors, things), and the
   way round rock a person would walk. Presentation only, never read by the rules. The shapes follow src\level.c: a
   diagonal tile's open half (open_at), a slope's floor (level_floor_y: one step up toward the side it is named
   after), the ceiling at 16 steps. */
#include <math.h>
#include <string.h>
#include <stdio.h>    /* (UWPORT_TAUT_LOG, taut_pull) */
#include <stdlib.h>
#include "uwacoustic.h"

#define N 64
#define STEP 0.25f
#define CEIL 4.0f            /* CEIL_STEPS * STEP */
#define EPS 1e-4f
#define MAXDOORS 128
/* the dials, set by uwac_tune from settings.txt (through uwaudio.c): the room probe's rays, the legs each is followed
   for, how far a leg may go (tiles), and how far the way round a corner may be (tiles). Defaults: 64, 12, 16, 12. */
static int room_rays = 64, room_legs = 12;
static float room_max = 16.0f, way_max = 12.0f;

static UwaTile tiles[N * N];
static int have_grid, ceil_mat_, ndoors;
static float tile_m_ = 2.4f;
static UwaDoor doors[MAXDOORS];
static short door_at[N * N];   /* 1 + the first shut door of a tile, 0 none */
/* A door's frame: without it an open door would be a hole a whole tile wide and as high as the room, and two rooms
   joined by a door would ring as one. The original's frame is a slab across the middle of the tile with an opening
   half a tile wide and 13/16 high (src\world.c): the slab is always there for a ray, the leaf in its opening when
   the door is shut. frame_at: 1 + the first door of a tile, shut or open. */
static short frame_at[N * N];
static int door_frames = 1;
#define DOOR_LEFT 0.25f
#define DOOR_RIGHT 0.75f
#define DOOR_HIGH 0.8125f
static unsigned level_gen;     /* moves whenever the tiles or the doors are given again (the way round's cache) */
/* (2026-11-30) the doors' kinds: a shut plank door's and a shut portcullis's muffling in dB down (0: as a solid door,
   as before), uwac_door_kinds. door_block: door_at without a portcullis while bars_db is on (the way round may pass
   it: open bars) */
static float plank_db = 11.0f, bars_db = 3.0f;
/* (2026-11-30, the user: "We should be using rays to tell the game how much of the sound is actually getting there
   not a blanket db reduction") the Esc menu's "How sound gets through": 1 Rays (as it comes), 0 Set levels (the
   numbers above, as before). With the rays every ray is multiplied by what each face it crosses lets through (the
   material's "through", uwacmat.h: a rock tile two faces, a door's leaf one), a portcullis is its bars (a ray
   between them passes), an open doorway is air round its frame, and the way round a corner is diffraction from the
   geometry (uwac_path_round). No number of a door kind or a doorway is laid on. */
static int rays_on = 1;
static short door_block[N * N];
static int door_blocks;   /* (step 4) how many tiles door_block holds: none, no way through a door to look for */
static void door_block_make(void)
{
    door_blocks = 0;
    for (int i = 0; i < N * N; i++) {
        door_block[i] = door_at[i] && !((rays_on || bars_db > 0) && doors[door_at[i] - 1].bars) ? door_at[i] : 0;
        if (door_block[i]) door_blocks++;
    }
}
void uwac_rays(int on)
{
    if ((on != 0) == rays_on) return;
    rays_on = on != 0, level_gen++;
    door_block_make();
}
int uwac_rays_on(void) { return rays_on; }
/* A portcullis's bars, in its opening (tiles; the door's own across, up from the floor): upright bars 0.02 thick
   (about 5 cm) every 0.0625 (15 cm), the middle of the opening (u 0.5) between two of them; three crossbars at 0.12,
   0.36 and 0.72 up (not at a probe's 0.6); BARS_DEEP thick through the door's plane, so a ray on a slant meets more
   of them. 1 when the stretch of the ray from (ua, upa) to (ub, upb) (its crossings of the bars' front and back)
   touches a bar. */
#define BAR_PITCH 0.0625f
#define BAR_FIRST 0.28125f
#define BAR_W 0.02f
#define BARS_DEEP 0.02f
static const float CROSSBAR[3] = {0.12f, 0.36f, 0.72f};
static int bars_hit(float ua, float ub, float upa, float upb)
{
    float lo = ua < ub ? ua : ub, hi = ua < ub ? ub : ua;
    float k = floorf((lo - BAR_FIRST) / BAR_PITCH);           /* the bar at or left of lo */
    for (int i = 0; i < 3; i++) {
        float c = BAR_FIRST + (k + (float)i) * BAR_PITCH;
        if (c + BAR_W * 0.5f >= lo && c - BAR_W * 0.5f <= hi) return 1;
        if (c - BAR_W * 0.5f > hi) break;
    }
    lo = upa < upb ? upa : upb, hi = upa < upb ? upb : upa;
    for (int i = 0; i < 3; i++)
        if (CROSSBAR[i] + BAR_W * 0.5f >= lo && CROSSBAR[i] - BAR_W * 0.5f <= hi) return 1;
    return 0;
}
int uwac_bars_hit(float ua, float ub, float upa, float upb) { return bars_hit(ua, ub, upa, upb); }
/* the bars in an opening from u0 to u1 (tiles across): their middles across (at most max), the crossbars' heights
   (3), a bar's width and depth; the count of upright bars */
int uwac_bar_layout(float u0, float u1, float *upright, int max, float cross[3], float *width, float *deep)
{
    int n = 0;
    float k = ceilf((u0 + BAR_W * 0.5f - BAR_FIRST) / BAR_PITCH);
    for (float c = BAR_FIRST + k * BAR_PITCH; c + BAR_W * 0.5f <= u1 && n < max; c += BAR_PITCH) upright[n++] = c;
    for (int i = 0; i < 3; i++) cross[i] = CROSSBAR[i];
    *width = BAR_W, *deep = BARS_DEEP;
    return n;
}
/* 1: a plank door (its preset "planks", the doors' own since 2026-11-30; "wood" in a player's older table) */
static int door_plank(const UwaDoor *d)
{
    const UwaMaterial *m = uwacmat_get(d->mat);
    return m && (!strcmp(m->name, "planks") || !strcmp(m->name, "wood"));
}
int uwac_door_ours(const UwaDoor *d)
{
    if (rays_on) return 0;
    return d && !d->bars ? plank_db > 0 && door_plank(d) : d && bars_db > 0;
}
/* turns the door frames on or off */
void uwac_frames(int on) { if ((on != 0) != door_frames) door_frames = on != 0, level_gen++; }

/* sets the tile size in metres (the review of step 4: a change moves level_gen, as the door way's kept answers are in
   metres); uwac_materials: the materials table was read again (the leaves' through in those answers) */
void uwac_tile_m(float tile_m)
{
    float t = tile_m > 0.1f ? tile_m : 2.4f;
    if (t != tile_m_) tile_m_ = t, level_gen++;
}
void uwac_materials(void) { level_gen++; }
/* sets the dials above, kept inside sane limits */
void uwac_tune(int rays, int legs, float reach, float way)
{
    room_rays = rays < 8 ? 8 : rays > 1024 ? 1024 : rays;
    room_legs = legs < 3 ? 3 : legs > 64 ? 64 : legs;       /* (three at least: the first two are not counted) */
    room_max = reach < 2.0f ? 2.0f : reach > 64.0f ? 64.0f : reach;
    way = way < 2.0f ? 2.0f : way > 64.0f ? 64.0f : way;
    if (way != way_max) way_max = way, level_gen++;         /* (the way round's field made again) */
}
/* gives the level's tile grid and its ceiling material, and sets the tile size in metres */
void uwac_grid(const UwaTile t[N * N], int ceil_mat, float tile_m)
{
    memcpy(tiles, t, sizeof tiles);
    ceil_mat_ = ceil_mat, have_grid = 1, level_gen++;
    uwac_tile_m(tile_m);
}
/* gives the level's doors, shut or open */
void uwac_doors(const UwaDoor *d, int n)
{
    memset(door_at, 0, sizeof door_at), memset(frame_at, 0, sizeof frame_at);
    ndoors = 0, level_gen++;
    for (int i = 0; d && i < n && ndoors < MAXDOORS; i++) {
        if (d[i].tx < 0 || d[i].tx >= N || d[i].tz < 0 || d[i].tz >= N) continue;
        doors[ndoors] = d[i];
        if (d[i].shut && !door_at[d[i].tz * N + d[i].tx]) door_at[d[i].tz * N + d[i].tx] = (short)(ndoors + 1);
        if (!frame_at[d[i].tz * N + d[i].tx]) frame_at[d[i].tz * N + d[i].tx] = (short)(ndoors + 1);
        ndoors++;
    }
    door_block_make();
}

/* The things standing in the level, so that sounds change with what is in the room: boxes round the original's 3D
   models, each of a material. box_hit: where a ray first enters one (BIG none; a ray that starts inside one passes
   out of it). */
#define MAXBOXES 256
static UwaBox boxes[MAXBOXES];
static int nboxes, boxes_on = 1;
/* gives the boxes of the things standing in the level */
void uwac_things(const UwaBox *b, int n)
{
    nboxes = 0;
    for (int i = 0; b && i < n && nboxes < MAXBOXES; i++) boxes[nboxes++] = b[i];
    level_gen++;
}
/* turns the boxes on or off */
void uwac_things_on(int on) { if ((on != 0) != boxes_on) boxes_on = on != 0, level_gen++; }
static float box_hit(const float o[3], const float d[3], int *mat, int *axis)
{
    float best = 1e30f;
    for (int i = 0; boxes_on && i < nboxes; i++) {
        float t0 = 0, t1 = 1e30f;
        int ax = -1, ok = 1;
        for (int k = 0; k < 3 && ok; k++) {
            if (fabsf(d[k]) < 1e-9f) { ok = o[k] >= boxes[i].lo[k] && o[k] <= boxes[i].hi[k]; continue; }
            float a = (boxes[i].lo[k] - o[k]) / d[k], b = (boxes[i].hi[k] - o[k]) / d[k];
            if (a > b) { float w = a; a = b, b = w; }
            if (a > t0) t0 = a, ax = k;
            if (b < t1) t1 = b;
            ok = t0 <= t1;
        }
        if (ok && ax >= 0 && t0 > 1e-4f && t0 < best) best = t0, *mat = boxes[i].mat, *axis = ax;
    }
    return best;
}
static const UwaTile *tile_at(int x, int z) { return x < 0 || x >= N || z < 0 || z >= N ? NULL : &tiles[z * N + x]; }

/* a diagonal tile's wall as a line: > 0 in its open half, < 0 in its rock half (lx, lz the place in the tile);
   1 everywhere for the other types (level.c's open_at) */
static float diag_side(const UwaTile *t, float lx, float lz)
{
    switch (t->type) {
    case UWAT_DIAG_SE: return lx - lz;
    case UWAT_DIAG_SW: return 1.0f - lx - lz;
    case UWAT_DIAG_NE: return lx + lz - 1.0f;
    case UWAT_DIAG_NW: return lz - lx;
    default: return 1.0f;
    }
}
/* the floor's y in a tile at a place in it (level.c's level_floor_y) */
static float floor_y(const UwaTile *t, float lx, float lz)
{
    float h = t->height;
    switch (t->type) {
    case UWAT_SLOPE_N: h += lz; break;
    case UWAT_SLOPE_S: h += 1.0f - lz; break;
    case UWAT_SLOPE_E: h += lx; break;
    case UWAT_SLOPE_W: h += 1.0f - lx; break;
    default: break;
    }
    return h * STEP;
}
/* whether the point is in open air of the grid (not rock, under the floor or over the ceiling) */
static int open_air(const float p[3])
{
    int tx = (int)floorf(p[0]), tz = (int)floorf(p[2]);
    const UwaTile *t = tile_at(tx, tz);
    if (!have_grid || !t || t->type == UWAT_SOLID) return 0;
    float lx = p[0] - (float)tx, lz = p[2] - (float)tz;
    return diag_side(t, lx, lz) >= -EPS && p[1] >= floor_y(t, lx, lz) - 1e-3f && p[1] <= CEIL + 1e-3f;
}

/* sets the hit's normal to (x, y, z) made unit length */
static void set_n(UwaHit *h, float x, float y, float z)
{
    float l = sqrtf(x * x + y * y + z * z);
    h->n[0] = x / l, h->n[1] = y / l, h->n[2] = z / l;
}
/* the floor's normal in a tile (a slope rises one step across it toward the side it is named after) */
static void floor_n(const UwaTile *t, UwaHit *h)
{
    float gx = t->type == UWAT_SLOPE_E ? STEP : t->type == UWAT_SLOPE_W ? -STEP : 0;
    float gz = t->type == UWAT_SLOPE_N ? STEP : t->type == UWAT_SLOPE_S ? -STEP : 0;
    set_n(h, -gx, 1, -gz);
}
/* a diagonal wall's normal: diag_side's gradient, toward the open half */
static void diag_n(const UwaTile *t, UwaHit *h)
{
    switch (t->type) {
    case UWAT_DIAG_SE: set_n(h, 1, 0, -1); break;
    case UWAT_DIAG_SW: set_n(h, -1, 0, -1); break;
    case UWAT_DIAG_NE: set_n(h, 1, 0, 1); break;
    default: set_n(h, -1, 0, 1); break;
    }
}

/* the open doors a ray went through on its way (through the opening of a door's frame): their tiles, 4 at most */
typedef struct { int n, tile[4]; } OpenCross;

/* walks one ray tile by tile from o along dir for up to max: 1 hit (filled in), 0 nothing within max, -1 o is not in
   open air; oc (may be NULL): the open doors' openings it passed before that */
static int ray_walk(const float o[3], const float dir[3], float max, UwaHit *hit, OpenCross *oc)
{
    if (oc) oc->n = 0;
    float len = sqrtf(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
    if (!open_air(o)) return -1;
    if (len < 1e-9f || max <= 0) return 0;
    const float dx = dir[0] / len, dy = dir[1] / len, dz = dir[2] / len;
    int tx = (int)floorf(o[0]), tz = (int)floorf(o[2]);
    const int sx = dx > 0 ? 1 : -1, sz = dz > 0 ? 1 : -1;
    const float BIG = 1e30f;
    float nx = fabsf(dx) > 1e-9f ? ((float)(tx + (dx > 0)) - o[0]) / dx : BIG, ax = fabsf(dx) > 1e-9f ? fabsf(1.0f / dx) : BIG;
    float nz = fabsf(dz) > 1e-9f ? ((float)(tz + (dz > 0)) - o[2]) / dz : BIG, az = fabsf(dz) > 1e-9f ? fabsf(1.0f / dz) : BIG;
    float t = 0;
    const float dn[3] = {dx, dy, dz};
    int box_mat = 0, box_axis = 0;
    const float t_box = box_hit(o, dn, &box_mat, &box_axis);   /* the first thing standing in the ray's way */
    for (int guard = 0; guard < 4 * N; guard++) {
        const UwaTile *T = tile_at(tx, tz);   /* never NULL here: the walk stops on leaving the grid */
        float t_out = nx < nz ? nx : nz, t1 = t_out < max ? t_out : max;
        float best = BIG;
        int kind = -1, mat = 0, door_plane = 0, door_no = 0;   /* door_no: 1 + the door hit; door_plane: the hit is on a door's slab (1: its plane is z, 2: x) */
#define LX(s) (o[0] + dx * (s) - (float)tx)
#define LZ(s) (o[2] + dz * (s) - (float)tz)
#define Y(s) (o[1] + dy * (s))
        /* the floor (a plane in the tile, so its height along the ray is a line) */
        float g0 = Y(t) - floor_y(T, LX(t), LZ(t)), g1 = Y(t1) - floor_y(T, LX(t1), LZ(t1));
        if (g1 < 0) {
            float s = g0 <= 0 ? t : t + (t1 - t) * g0 / (g0 - g1);
            if (s < best) best = s, kind = UWA_FLOOR, mat = T->floor_mat;
        }
        /* the ceiling */
        if (dy > 0 && Y(t1) > CEIL) {
            float s = (CEIL - o[1]) / dy;
            if (s < t) s = t;
            if (s < best) best = s, kind = UWA_CEILING, mat = ceil_mat_;
        }
        /* a diagonal tile's wall */
        if (T->type >= UWAT_DIAG_SE && T->type <= UWAT_DIAG_NW) {
            float f0 = diag_side(T, LX(t), LZ(t)), f1 = diag_side(T, LX(t1), LZ(t1));
            if (f1 < 0) {
                float s = f0 <= 0 ? t : t + (t1 - t) * f0 / (f0 - f1);
                if (s < best) best = s, kind = UWA_WALL, mat = T->wall_mat;
            }
        }
        /* a shut door across the middle of the tile */
        if (door_frames ? frame_at[tz * N + tx] : door_at[tz * N + tx]) {
            const UwaDoor *d = &doors[(door_frames ? frame_at[tz * N + tx] : door_at[tz * N + tx]) - 1];
            int span_x = (d->heading & 2) == 0;   /* heading 0 / 4: the door spans x, so its plane is z = tz + 0.5 */
            float den = span_x ? dz : dx, s = BIG;
            if (fabsf(den) > 1e-9f) s = span_x ? ((float)tz + 0.5f - o[2]) / dz : ((float)tx + 0.5f - o[0]) / dx;
            if (s > t + EPS && s <= t1 && s < best) {
                /* with frames: the slab round the opening is the wall's stone; the opening holds the leaf when shut */
                float u = span_x ? LX(s) : LZ(s), up = Y(s) - (float)T->height * STEP;
                int opening = !door_frames || (u >= DOOR_LEFT && u <= DOOR_RIGHT && up <= DOOR_HIGH);
                if (!opening) best = s, kind = UWA_WALL, mat = T->wall_mat, door_plane = span_x ? 1 : 2;
                else if (d->shut && rays_on && d->bars) {   /* (the rays: between the bars, or on one) */
                    float den2 = span_x ? dz : dx, sa = s - BARS_DEEP * 0.5f / fabsf(den2), sb = s + BARS_DEEP * 0.5f / fabsf(den2);
                    float h0 = (float)T->height * STEP;
                    if (bars_hit(span_x ? LX(sa) : LZ(sa), span_x ? LX(sb) : LZ(sb), Y(sa) - h0, Y(sb) - h0))
                        best = s, kind = UWA_DOOR, mat = d->mat, door_plane = span_x ? 1 : 2, door_no = (int)(d - doors) + 1;
                }
                else if (d->shut) best = s, kind = UWA_DOOR, mat = d->mat, door_plane = span_x ? 1 : 2, door_no = (int)(d - doors) + 1;
                else if (oc && door_frames && oc->n < 4) oc->tile[oc->n++] = tz * N + tx;   /* (an open door's opening: noted) */
            }
        }
        if (t_box <= t1 && t_box < best) {   /* a thing in this tile's stretch, before anything of the tile's own */
            if (hit) {
                hit->dist = t_box, hit->kind = UWA_WALL, hit->mat = box_mat, hit->door = 0;
                set_n(hit, box_axis == 0 ? (dx > 0 ? -1.0f : 1.0f) : 0, box_axis == 1 ? (dy > 0 ? -1.0f : 1.0f) : 0, box_axis == 2 ? (dz > 0 ? -1.0f : 1.0f) : 0);
            }
            return 1;
        }
        if (kind >= 0) {
            if (hit) {
                hit->dist = best, hit->kind = kind, hit->mat = mat, hit->door = kind == UWA_DOOR ? door_no : 0;
                if (door_plane == 1) set_n(hit, 0, 0, dz > 0 ? -1.0f : 1.0f);
                else if (door_plane == 2) set_n(hit, dx > 0 ? -1.0f : 1.0f, 0, 0);
                else if (kind == UWA_FLOOR) floor_n(T, hit);
                else if (kind == UWA_CEILING) set_n(hit, 0, -1, 0);
                else diag_n(T, hit);
            }
            return 1;
        }
        if (t_out >= max) return 0;
        /* into the next tile: rock, the map's edge, a diagonal's rock half or a floor above the ray are a wall there */
        int wall_mat = T->wall_mat, stepx = nx < nz;
        if (stepx) tx += sx, nx += ax; else tz += sz, nz += az;
        t = t_out;
        const UwaTile *M = tile_at(tx, tz);
        int stop = !M || M->type == UWAT_SOLID;
        if (!stop) {
            float lx = LX(t), lz = LZ(t);
            lx = lx < 0 ? 0 : lx > 1 ? 1 : lx, lz = lz < 0 ? 0 : lz > 1 ? 1 : lz;
            wall_mat = M->wall_mat;
            stop = diag_side(M, lx, lz) < -EPS || Y(t) < floor_y(M, lx, lz) - EPS;
        } else if (M) wall_mat = M->wall_mat;
        if (stop) {
            if (hit) {
                hit->dist = t, hit->kind = UWA_WALL, hit->mat = wall_mat, hit->door = 0;
                if (stepx) set_n(hit, (float)-sx, 0, 0); else set_n(hit, 0, 0, (float)-sz);
            }
            return 1;
        }
#undef LX
#undef LZ
#undef Y
    }
    return 0;
}
int uwac_ray(const float o[3], const float dir[3], float max, UwaHit *hit) { return ray_walk(o, dir, max, hit, NULL); }

#define ROOM_SKIP 2       /* legs not counted in the mean free path: those still near where the rays began */

/* a number in (0, 1) from two integers and a salt (lowbias32's mixing) */
static float hash01(unsigned a, unsigned b, unsigned salt)
{
    unsigned x = a * 0x9e3779b9u ^ (b + salt) * 0x85ebca6bu ^ salt;
    x ^= x >> 16, x *= 0x7feb352du, x ^= x >> 15, x *= 0x846ca68bu, x ^= x >> 16;
    return ((float)(x >> 8) + 0.5f) / 16777216.0f;
}
/* a direction off a surface of normal n by the cosine law (a rough wall's scattering), from u1, u2 in [0, 1) */
static void scatter(const float n[3], float u1, float u2, float d[3])
{
    float t[3], b[3], r = sqrtf(u1), phi = 6.28318531f * u2, c = sqrtf(1.0f - u1);
    float a[3] = {fabsf(n[0]) < 0.9f ? 1.0f : 0.0f, fabsf(n[0]) < 0.9f ? 0.0f : 1.0f, 0};
    t[0] = a[1] * n[2] - a[2] * n[1], t[1] = a[2] * n[0] - a[0] * n[2], t[2] = a[0] * n[1] - a[1] * n[0];
    float l = sqrtf(t[0] * t[0] + t[1] * t[1] + t[2] * t[2]);
    t[0] /= l, t[1] /= l, t[2] /= l;
    b[0] = n[1] * t[2] - n[2] * t[1], b[1] = n[2] * t[0] - n[0] * t[2], b[2] = n[0] * t[1] - n[1] * t[0];
    for (int i = 0; i < 3; i++) d[i] = t[i] * r * cosf(phi) + b[i] * r * sinf(phi) + n[i] * c;
}

/* probes the room round a point with a ball of rays: the mean first-hit and free-path distances (metres) and a reverb
   time per band; 0 when the point is not in open air */
int uwac_room(const float at[3], UwaRoom *out)
{
    if (!open_air(at)) return 0;
    double first = 0, legs = 0, ab[3] = {0, 0, 0};
    int hits = 0, nlegs = 0, nsurf = 0, fmat[UWAC_ROOM_MATS] = {0}, ffloor[UWAC_ROOM_MATS] = {0};
    double bin[8] = {0}, up = 0, down = 0;   /* (the shape: the level first legs by compass bin, the up and down ones) */
    int nbin[8] = {0}, nup = 0, ndown = 0;
    for (int i = 0; i < room_rays; i++) {
        /* a Fibonacci sphere: the same directions every time */
        float y = 1.0f - 2.0f * ((float)i + 0.5f) / (float)room_rays, r = sqrtf(1.0f - y * y), phi = (float)i * 2.39996323f;
        float d[3] = {cosf(phi) * r, y, sinf(phi) * r}, o[3] = {at[0], at[1], at[2]};
        for (int k = 0; k < room_legs; k++) {
            UwaHit h;
            const UwaMaterial *m = NULL;
            int got = uwac_ray(o, d, room_max, &h);
            if (got < 0) break;                       /* (a bounce that ended in a corner's crack: the ray stops there) */
            if (got == 1) m = uwacmat_get(h.mat);
            else h.dist = room_max;                   /* nothing within the reach (16 tiles): the sound left */
            if (k == 0) first += h.dist, hits += got;
            if (k == 0) {   /* (the shape: d is still the ray's own direction on its first leg) */
                if (fabsf(y) < 0.4f) {
                    int b = ((int)floorf(atan2f(d[2], d[0]) / 0.785398163f + 0.5f) % 8 + 8) % 8;
                    bin[b] += h.dist, nbin[b]++;
                } else if (y > 0.8f) up += h.dist, nup++;
                else if (y < -0.8f) down += h.dist, ndown++;
            }
            if (k == 0 && got == 1 && h.mat >= 0 && h.mat < UWAC_ROOM_MATS) {   /* what the room is made of */
                fmat[h.mat]++;
                if (h.kind == UWA_FLOOR) ffloor[h.mat]++;
            }
            if (k >= ROOM_SKIP) legs += h.dist, nlegs++;
            for (int b = 0; b < 3; b++) ab[b] += m ? m->absorb[b] : 1.0;
            nsurf++;
            if (got != 1) break;
            /* on from just off the surface, scattered by a hash of the ray and the leg (the same every time). A plain
               sequence over i * 12 + k gives neighbouring rays nearly the same scatter leg by leg, and the mean free
               path comes out 16 % short in a closed box */
            float u1 = hash01((unsigned)i, (unsigned)k, 0x68e31da4u), u2 = hash01((unsigned)i, (unsigned)k, 0xb5297a4du);
            for (int c = 0; c < 3; c++) o[c] += d[c] * h.dist + h.n[c] * 2e-3f;
            scatter(h.n, u1, u2, d);
        }
    }
    if (out) {
        for (int m = 0; m < UWAC_ROOM_MATS; m++) out->first_mat[m] = fmat[m], out->first_floor[m] = ffloor[m];
        out->hits = hits, out->first_m = (float)(first / room_rays) * tile_m_;
        out->mfp_m = nlegs ? (float)(legs / nlegs) * tile_m_ : out->first_m;
        out->long_m = out->wide_m = 0;
        for (int b = 0; b < 4; b++) {   /* a way across: a bin and its opposite */
            if (!nbin[b] || !nbin[b + 4]) continue;
            float c = (float)(bin[b] / nbin[b] + bin[b + 4] / nbin[b + 4]) * tile_m_;
            if (c > out->long_m) out->long_m = c;
            if (out->wide_m <= 0 || c < out->wide_m) out->wide_m = c;
        }
        out->up_m = nup && ndown ? (float)(up / nup + down / ndown) * tile_m_ : 0;
        out->open = room_rays > 0 ? 1.0f - (float)hits / (float)room_rays : 0;
        for (int b = 0; b < 3; b++) {
            double a = nsurf ? ab[b] / nsurf : 1.0, t = a > 1e-6 ? 0.161 * (out->mfp_m / 4.0) / a : 10.0;
            out->rt60[b] = (float)(t < 0.1 ? 0.1 : t > 10.0 ? 10.0 : t);
        }
    }
    return 1;
}

/* --- what stands between a sound and the listener --- */
#define PATH_NEAR 0.1f
#define PATH_SPREAD 0.3f
/* the least a sound was ever heard at with rock on every ray (round a corner a sound is muffled, not gone): the
   Esc menu's "Solid walls block sound" Off. On (as it comes, 2026-11-29): rock with no way round is silent, as a
   metre of real rock is 70 dB and more down (work\steps\RESEARCH-occlusion.md); the way round (uwac_path_round) is
   then the only way a sound gets past it */
static const float PATH_FLOOR[3] = {0.15f, 0.10f, 0.03f};
/* (2026-11-30) the rays' ball: RAYS_BALL points spread evenly through a ball of radius PATH_SPREAD round the source
   (a golden-angle spiral, the radius by the cube root so the ball is filled evenly): with the centre's, 33 rays, so
   a portcullis's bars or a doorway's edge take their share of them */
#define RAYS_BALL 32
static void ball_point(const float c[3], int k, float p[3])
{
    float t = ((float)k + 0.5f) / (float)RAYS_BALL, y = 1.0f - 2.0f * t, rr = sqrtf(1.0f - y * y);
    float a = 2.39996323f * (float)k, rad = PATH_SPREAD * cbrtf(((float)k + 0.5f) / (float)RAYS_BALL);
    p[0] = c[0] + rad * rr * cosf(a), p[1] = c[1] + rad * y, p[2] = c[2] + rad * rr * sinf(a);
}
static int solid_block = 1;
void uwac_solid(int on) { solid_block = on != 0; }
/* What a door lets through, by band (2026-11-29, the user's targets, work\steps\RESEARCH-occlusion.md):
   - shut: a wooden door 0.006 / 0.002 / 0.0005 of the sound's level (-44 / -54 / -66 dB, a footstep about -46 dB:
     a dull thud, no click). A door of another material by its transmit against wood's (iron and stone about 6 dB
     less), so the table's materials still differ. Before: the square root of the material's transmit (wood
     0.26 / 0.12 / 0.07, heard clearly through the leaf).
   - open: a ray through the opening of an open door's frame 0.50 / 0.32 / 0.18 (-6 / -10 / -15 dB, about -8 dB,
     gently duller: the sound bends round the frame's edges). Before: nothing, an open door was clear air.
   The Esc menu's "Shut door muffling" and "Open door muffling" set each in dB down for the whole (46 and 8 as it
   comes; 0 none); the bands keep their shape, each a power of its own number (SHUT_WOOD ^ (dB / 46)). */
static const float SHUT_WOOD[3] = {0.006f, 0.002f, 0.0005f}, WOOD_TRANSMIT[3] = {0.070f, 0.014f, 0.005f};
static const float OPEN_DOOR[3] = {0.50f, 0.32f, 0.18f};
static float shut_db = 46.0f, open_g[3] = {0.50f, 0.32f, 0.18f};
static int open_none;   /* "Open door muffling" None: the way round a corner as before too (uwac_path_round) */
void uwac_door_muffle(float shut_down_db, float open_down_db)
{
    shut_db = shut_down_db < 0 ? 0 : shut_down_db > 120.0f ? 120.0f : shut_down_db;
    open_down_db = open_down_db < 0 ? 0 : open_down_db > 60.0f ? 60.0f : open_down_db;
    for (int b = 0; b < 3; b++) open_g[b] = powf(OPEN_DOOR[b], open_down_db / 8.0f);
    open_none = open_down_db <= 0;
}
/* (2026-11-30) a shut plank door and a shut portcullis, each by its own row (uwac_door_kinds), the bands keeping
   their shape as above, each a power of its own number:
   - plank 0.355 / 0.266 / 0.20 at 11 dB (-9 / -11.5 / -14 dB): its gaps let the highs by, so it dulls a sound far
     less than a solid door; 40% of what the portcullis lets by (the user: plank doors muffle "more than porticles by
     probably 60%");
   - portcullis 0.79 / 0.71 / 0.60 at 3 dB (-2 / -3 / -4.4 dB): open bars, the highs a little shaded. */
static const float PLANK[3] = {0.355f, 0.266f, 0.20f}, BARS[3] = {0.79f, 0.71f, 0.60f};
void uwac_door_kinds(float plank_down_db, float bars_down_db)
{
    float p = plank_down_db < 0 ? 0 : plank_down_db > 80.0f ? 80.0f : plank_down_db;
    float r = bars_down_db < 0 ? 0 : bars_down_db > 40.0f ? 40.0f : bars_down_db;
    if (p == plank_db && r == bars_db) return;
    plank_db = p, bars_db = r, level_gen++;
    door_block_make();
}
/* a shut door d of material m: its gain on the sound in band b */
static float door_gain(const UwaMaterial *m, const UwaDoor *d, int b)
{
    float t = m->transmit[b] > 0 ? m->transmit[b] : 0, g;
    if (d && d->bars && bars_db > 0) return powf(BARS[b], bars_db / 3.0f);
    if (d && !d->bars && plank_db > 0 && door_plank(d)) return powf(PLANK[b], plank_db / 11.0f);
    if (shut_db <= 0) return sqrtf(t);   /* (None: the door as before, the square root of its transmit) */
    g = SHUT_WOOD[b] * sqrtf(t / WOOD_TRANSMIT[b]);
    g = g > 0 ? powf(g, shut_db / 46.0f) : 0;
    return g > 1.0f ? 1.0f : g;
}

/* one ray from `to` to p: its gain by band. A shut door in the source's own tile (stx, stz) does not count: a door's
   own creak, or a knock on it, is made on the door's plane and would be behind it from one side only. A shut door
   gives door_gain; with open_too, an open door's opening the ray goes through gives open_g (not one in the source's
   tile or the listener's: a sound made in a doorway, or heard standing in one, does not bend round its frame). */
static void path_ray(const float to[3], const float p[3], int stx, int stz, float g[3], int open_too)
{
    float d[3] = {p[0] - to[0], p[1] - to[1], p[2] - to[2]}, o[3] = {to[0], to[1], to[2]};
    float left = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) - 2e-3f;   /* (short of p: a point against a wall is not behind it) */
    int ltile = (int)floorf(to[2]) * N + (int)floorf(to[0]), stile = stz * N + stx;
    g[0] = g[1] = g[2] = 1.0f;
    for (int k = 0; k < 16 && left > 0; k++) {
        UwaHit h;
        OpenCross oc;
        int r = ray_walk(o, d, left, &h, open_too ? &oc : NULL);
        for (int i = 0; open_too && !rays_on && i < oc.n; i++)
            if (oc.tile[i] != ltile && oc.tile[i] != stile) for (int b = 0; b < 3; b++) g[b] *= open_g[b];
        if (r == 0) return;
        const UwaMaterial *m = r == 1 && h.kind == UWA_DOOR ? uwacmat_get(h.mat) : NULL;
        float adv = h.dist + 2e-3f, len = left + 2e-3f;        /* on from just past the door */
        float hx = o[0] + d[0] / len * h.dist, hz = o[2] + d[2] / len * h.dist;
        int own = (int)floorf(hx) == stx && (int)floorf(hz) == stz;
        /* (the frame of the source's own door: the slab's stone round the opening is that door's plane
           too; a hit on the middle plane of the source's tile, where a door stands, is passed like its leaf) */
        int own_frame = r == 1 && h.kind == UWA_WALL && own && door_frames && stx >= 0 && stx < N && stz >= 0 && stz < N && frame_at[stz * N + stx] &&
                        (fabsf(hx - (float)stx - 0.5f) < 2e-3f || fabsf(hz - (float)stz - 0.5f) < 2e-3f);
        if (own_frame) {
            for (int i = 0; i < 3; i++) o[i] += d[i] / len * adv;
            d[0] = p[0] - o[0], d[1] = p[1] - o[1], d[2] = p[2] - o[2];
            left -= adv;
            continue;
        }
        if (rays_on && r == 1 && h.kind != UWA_DOOR) {        /* (the rays: a wall, floor or thing, its two faces) */
            const UwaMaterial *w = uwacmat_get(h.mat);
            for (int b = 0; b < 3; b++) g[b] *= w ? w->through[b] * w->through[b] : 0;
            return;
        }
        if (!m) { g[0] = g[1] = g[2] = 0; return; }           /* rock, a floor, the ceiling (or a door of no material) */
        for (int b = 0; b < 3 && !own; b++) g[b] *= rays_on ? m->through[b] : door_gain(m, h.door ? &doors[h.door - 1] : NULL, b);
        for (int i = 0; i < 3; i++) o[i] += d[i] / len * adv;
        d[0] = p[0] - o[0], d[1] = p[1] - o[1], d[2] = p[2] - o[2];
        left -= adv;
    }
}

/* the gain per band of the sound from `from` heard at `to`, averaged over rays to a small cube round the source;
   the gain is 1 when there is no grid, the points are not in open air, or the two are closer than PATH_NEAR. Always returns 1 */
int uwac_path(const float from[3], const float to[3], float gain[3])
{
    float c[3] = {from[0], from[1], from[2]}, sum[3] = {0, 0, 0}, g[3];
    float dx = from[0] - to[0], dy = from[1] - to[1], dz = from[2] - to[2];
    int n = 0, tx = (int)floorf(c[0]), tz = (int)floorf(c[2]);
    const UwaTile *t = tile_at(tx, tz);
    gain[0] = gain[1] = gain[2] = 1.0f;
    if (!have_grid || !t || dx * dx + dy * dy + dz * dz < PATH_NEAR * PATH_NEAR) return 1;
    /* the source lifted off the floor it stands on (a thing's place is its foot: a ray to the floor itself would
       graze it), and kept under the ceiling */
    if (t->type != UWAT_SOLID) {
        float f = floor_y(t, c[0] - (float)tx, c[2] - (float)tz);
        if (c[1] < f + 0.3f) c[1] = f + 0.3f;
        if (c[1] > CEIL - 0.1f) c[1] = CEIL - 0.1f;
    }
    if (!open_air(c) || !open_air(to)) return 1;
    path_ray(to, c, tx, tz, g, 1);
    for (int b = 0; b < 3; b++) sum[b] += g[b];
    n++;
    for (int k = 0; k < (rays_on ? RAYS_BALL : 8); k++) {
        float p[3] = {c[0] + (k & 1 ? PATH_SPREAD : -PATH_SPREAD), c[1] + (k & 2 ? PATH_SPREAD : -PATH_SPREAD), c[2] + (k & 4 ? PATH_SPREAD : -PATH_SPREAD)};
        if (rays_on) ball_point(c, k, p);
        if (!open_air(p)) continue;                            /* a corner of the cube in rock or under the floor: not a ray */
        path_ray(to, p, tx, tz, g, 1);
        for (int b = 0; b < 3; b++) sum[b] += g[b];
        n++;
    }
    for (int b = 0; b < 3; b++) {
        gain[b] = sum[b] / (float)n;
        if (!rays_on && !solid_block && gain[b] < PATH_FLOOR[b]) gain[b] = PATH_FLOOR[b];
    }
    return 1;
}

/* a thing's place is its foot: lifted off the floor there and kept under the ceiling, as uwac_path does for its rays
   (a ray to the floor's own plane would graze it) */
void uwac_lift(float p[3]) { uwac_lift_by(p, 0.3f); }
/* (2026-12-03, "Sound heights") the same, lifted at least `above` tiles: a creature's step sits at its feet, a tenth
   of a tile up (as the player's own steps: open air for Steam Audio's rays, uwaudio.c own_place) */
void uwac_lift_by(float p[3], float above)
{
    int tx = (int)floorf(p[0]), tz = (int)floorf(p[2]);
    const UwaTile *t = tile_at(tx, tz);
    if (!have_grid || !t || t->type == UWAT_SOLID) return;
    float f = floor_y(t, p[0] - (float)tx, p[2] - (float)tz);
    if (p[1] < f + above) p[1] = f + above;
    if (p[1] > CEIL - 0.1f) p[1] = CEIL - 0.1f;
}

/* --- the way round (a sound that rock hides from the listener, heard along the way a person would walk) --- */
#define WAY_STEP_UP 4          /* height steps: a floor this much above the one the sound comes from is a wall to it */
/* (2026-11-30 night, step 4 of work\steps\PLAN-rays-paths.md) two fields: [0] the way round as before (a shut door
   reached, not passed), [1] "Ways through doors": a shut door passed too (uwac_door_hear, its leaf's loss counted
   apart). way_cost and way_from point at the one in use (way_use); every caller but uwac_door_hear keeps [0] */
static float way_cost_f[2][N * N];  /* the walked tiles from the listener's tile to each (WAY_NONE: not reached) */
static short way_from_f[2][N * N];  /* the tile before it on the way from the listener (-1: the listener's own) */
static int way_tile_f[2] = {-1, -1};   /* the listener's tile each field is for */
static unsigned way_gen_f[2];          /* ... and the level's generation */
static int way_sel;
static float *way_cost = way_cost_f[0];
static short *way_from = way_from_f[0];
static void way_use(int sel) { way_sel = sel, way_cost = way_cost_f[sel], way_from = way_from_f[sel]; }
#define WAY_NONE 1e9f

/* may the sound pass from tile b into tile a (the listener's side)? Both open; not up a high step. */
static int way_open(int a, int b)
{
    return tiles[a].type != UWAT_SOLID && tiles[b].type != UWAT_SOLID && (int)tiles[a].height - (int)tiles[b].height <= WAY_STEP_UP;
}
/* the walked distance from the listener's tile to every tile within WAY_MAX (Dijkstra over a small heap), kept
   until the listener changes tile or the level changes. A shut door's tile is reached (a sound made in it leaves
   it) but not walked through; in field [1] walked through as well. */
static void way_field(int ltx, int ltz)
{
    static int heap[N * N * 8];
    static float hkey[N * N * 8];
    int nh = 0, start = ltz * N + ltx;
    if (way_tile_f[way_sel] == start && way_gen_f[way_sel] == level_gen) return;
    way_tile_f[way_sel] = start, way_gen_f[way_sel] = level_gen;
    for (int i = 0; i < N * N; i++) way_cost[i] = WAY_NONE, way_from[i] = -1;
    way_cost[start] = 0;
    heap[nh] = start, hkey[nh++] = 0;
    while (nh) {
        /* the nearest tile out of the heap */
        int t = heap[0];
        float c = hkey[0];
        nh--;
        for (int i = 0, last = heap[nh]; ; ) {
            float lk = hkey[nh];
            int k = 2 * i + 1;
            if (k < nh && k + 1 < nh && hkey[k + 1] < hkey[k]) k++;
            if (k >= nh || hkey[k] >= lk) { heap[i] = last, hkey[i] = lk; break; }
            heap[i] = heap[k], hkey[i] = hkey[k], i = k;
        }
        if (c > way_cost[t]) continue;                       /* an older entry of a tile since reached sooner */
        if (door_block[t] && t != start && !way_sel) continue;   /* a shut door: reached, not passed (a portcullis: passed) */
        int x = t % N, z = t / N;
        for (int dz = -1; dz <= 1; dz++)
            for (int dx = -1; dx <= 1; dx++) {
                int nx = x + dx, nz = z + dz;
                if ((!dx && !dz) || nx < 0 || nx >= N || nz < 0 || nz >= N) continue;
                int n = nz * N + nx;
                if (!way_open(t, n)) continue;
                if (dx && dz) {                              /* a diagonal step: both tiles beside it open and free of a shut door */
                    int s1 = z * N + nx, s2 = nz * N + x;
                    if (tiles[s1].type == UWAT_SOLID || tiles[s2].type == UWAT_SOLID || door_block[s1] || door_block[s2]) continue;
                }
                float nc = c + (dx && dz ? 1.41421356f : 1.0f);
                if (nc > way_max || nc >= way_cost[n]) continue;
                way_cost[n] = nc, way_from[n] = (short)t;
                int i = nh++;
                for (; i > 0 && hkey[(i - 1) / 2] > nc; i = (i - 1) / 2) heap[i] = heap[(i - 1) / 2], hkey[i] = hkey[(i - 1) / 2];
                heap[i] = n, hkey[i] = nc;
            }
    }
}
/* the two ends' tiles, the field made for the listener's: 1 when both are open tiles of the map */
static int way_ends(const float from[3], const float to[3], int *st, int *lt)
{
    int sx = (int)floorf(from[0]), sz = (int)floorf(from[2]), lx = (int)floorf(to[0]), lz = (int)floorf(to[2]);
    const UwaTile *a = tile_at(sx, sz), *b = tile_at(lx, lz);
    if (!have_grid || !a || !b || a->type == UWAT_SOLID || b->type == UWAT_SOLID) return 0;
    *st = sz * N + sx, *lt = lz * N + lx;
    way_field(lx, lz);
    return 1;
}

/* how much longer the walked way from `from` to `to` is than the straight line (tiles); -1 when none within reach */
float uwac_detour(const float from[3], const float to[3])
{
    int st, lt;
    if (!way_ends(from, to, &st, &lt) || way_cost[st] >= WAY_NONE) return -1.0f;
    float dx = (float)(st % N - lt % N), dz = (float)(st / N - lt / N), d = way_cost[st] - sqrtf(dx * dx + dz * dz);
    return d < 0 ? 0 : d;
}

/* the first point on the walked way, from the source toward the listener, that the listener can hear directly;
   0 when there is no way */
int uwac_waypoint(const float from[3], const float to[3], float out[3])
{
    int st, lt;
    if (!way_ends(from, to, &st, &lt) || way_cost[st] >= WAY_NONE || !open_air(to)) return 0;
    /* from the source back toward the listener: the first tile whose middle the listener sees */
    for (int t = st, guard = 0; t >= 0 && guard < N * N; t = way_from[t], guard++) {
        float p[3] = {(float)(t % N) + 0.5f, to[1], (float)(t / N) + 0.5f}, g[3];
        float f = floor_y(&tiles[t], 0.5f, 0.5f);
        if (p[1] < f + 0.3f) p[1] = f + 0.3f;
        if (p[1] > CEIL - 0.1f) p[1] = CEIL - 0.1f;
        if (t == lt) { out[0] = p[0], out[1] = p[1], out[2] = p[2]; return 1; }
        path_ray(to, p, st % N, st / N, g, 0);   /* (seen in a straight line, an open doorway on it or not) */
        if (g[1] > 0.99f) { out[0] = p[0], out[1] = p[1], out[2] = p[2]; return 1; }
    }
    return 0;
}

/* the path gain with the way round added where rock blocks the direct sound; 1 when the way round raised it. A short
   way round a corner is heard as through an open door (open_g, 0.50 / 0.32 / 0.18 as it comes: the sound bends round
   one edge), less the longer the way is than the straight line, gone at ROUND_REACH tiles more (2026-11-29; before:
   1.0 / 0.8 / 0.5, round a corner nearly as clear as in plain sight). (A way no better than the straight line by a
   thousandth does not count as raised: through an open doorway the two are the same.) */
#define ROUND_REACH 4.0f
/* (2026-11-30 evening) taut: how much longer the way round is than the straight line (tiles) when the walked way is
   pulled tight, as sound goes: grazing the corners' edges, not through the tiles' middles. The walked way's tiles
   (8 ways over the grid, way_field) zigzag through tile middles, so Maekawa had the sound bend round far more than
   it does. The chain from the source along the way to the listener is cut short wherever a point sees a later one
   (seen: a straight ray crossing no wall, path_ray's middle band whole), then each bend slid toward the line between
   its neighbours as far as both still see it (halving, 10 times; two rounds): the edge. -1 when it cannot be done. */
#define TAUT_PTS 48
/* (step 4) a's straight line to b crosses nothing but shut doors' leaves (stopping short of b, as path_ray) */
static int seen_past_leaves(const float a[3], const float b[3])
{
    float d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, o[3] = {a[0], a[1], a[2]};
    float left = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) - 2e-3f;
    for (int k = 0; k < 16 && left > 0; k++) {
        UwaHit h;
        int r = ray_walk(o, d, left, &h, NULL);
        if (r == 0) return 1;
        if (r < 0 || h.kind != UWA_DOOR) return 0;
        float adv = h.dist + 2e-3f, len = left + 2e-3f;
        for (int i = 0; i < 3; i++) o[i] += d[i] / len * adv;
        d[0] = b[0] - o[0], d[1] = b[1] - o[1], d[2] = b[2] - o[2];
        left -= adv;
    }
    return 0;
}
static int seen_leaves;   /* (step 4) 1 while the way through shut doors is pulled: a leaf hides nothing then */
#define TAUT_REST 1e-4f   /* (tiles) a pulled point that moves less in a round is at rest (taut_pull, way_tighten) */
static float dist3(const float a[3], const float b[3]);
static int seen_from(const float a[3], const float b[3], int stx, int stz)
{
    float g[3];
    if (seen_leaves) return seen_past_leaves(a, b);
    path_ray(a, b, stx, stz, g, 0);
    return g[1] > 0.99f;
}
/* (2026-11-30, uwac_paths) pts: the pulled way's *npts points, the source's first and the listener's last (none when
   it cannot be done); NULL: not wanted */
static float taut_pull(const float from[3], const float to[3], int st, int lt, float (*pts)[3], int *npts)
{
    float p[TAUT_PTS][3], q[TAUT_PTS][3];
    int n = 0, m = 0, sx = st % N, sz = st / N;
    if (npts) *npts = 0;
    memcpy(p[n++], from, sizeof p[0]);
    for (int t = way_from[st], guard = 0; t >= 0 && t != lt && guard < N * N; t = way_from[t], guard++) {
        if (n >= TAUT_PTS - 1) return -1.0f;
        float f = floor_y(&tiles[t], 0.5f, 0.5f), y = to[1];
        if (y < f + 0.3f) y = f + 0.3f;
        if (y > CEIL - 0.1f) y = CEIL - 0.1f;
        p[n][0] = (float)(t % N) + 0.5f, p[n][1] = y, p[n][2] = (float)(t / N) + 0.5f, n++;
    }
    memcpy(p[n++], to, sizeof p[0]);
    /* cut short (fewer points to pull): from each kept point the farthest later one it sees, with the chain's point
       halfway along each cut kept too, so a bend round two edges (a wall a tile thick) keeps a point for each */
    memcpy(q[m++], p[0], sizeof q[0]);
    for (int i = 0; i < n - 1; ) {
        int j = n - 1;
        while (j > i + 1 && !seen_from(q[m - 1], p[j], sx, sz)) j--;
        if (j > i + 1 && m < TAUT_PTS - 2) memcpy(q[m++], p[(i + j) / 2], sizeof q[0]);
        memcpy(q[m++], p[j], sizeof q[0]);
        i = j;
    }
    /* pulled tight: each point moved toward its neighbours' middle, as far as both still see it (halving 8 times),
       16 rounds: the points come to rest on the edges the way bends round. (2026-12-01, rule 9 of the harness: the
       CPU) a round that moved no point more than TAUT_REST is the last: the points are at rest, and the rounds left
       would move them less (each round 2 rays x 8 halvings a point; 16 sources round a corner spent 0.29 ms a tick
       here) */
    for (int round = 0, moved = 1; round < 16 && moved; round++) {
        moved = 0;
        for (int k = 1; k < m - 1; k++) {
            const float *a = q[k - 1], *b = q[k + 1];
            float tgt[3] = {0.5f * (a[0] + b[0]), 0.5f * (a[1] + b[1]), 0.5f * (a[2] + b[2])}, lo = 0, hi = 1, best[3];
            memcpy(best, q[k], sizeof best);
            for (int it = 0; it < 8; it++) {
                float s = 0.5f * (lo + hi), v[3];
                for (int c = 0; c < 3; c++) v[c] = q[k][c] + (tgt[c] - q[k][c]) * s;
                if (seen_from(a, v, sx, sz) && seen_from(v, b, sx, sz)) lo = s, memcpy(best, v, sizeof best);
                else hi = s;
            }
            if (dist3(q[k], best) > TAUT_REST) moved = 1;
            memcpy(q[k], best, sizeof best);
        }
    }
    float len = 0, dx = to[0] - from[0], dy = to[1] - from[1], dz = to[2] - from[2];
    for (int k = 1; k < m; k++) {
        float d[3] = {q[k][0] - q[k - 1][0], q[k][1] - q[k - 1][1], q[k][2] - q[k - 1][2]};
        len += sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    }
    float extra = len - sqrtf(dx * dx + dy * dy + dz * dz);
    {   /* UWPORT_TAUT_LOG=1 (the checks): the pulled way, a line each time it is worked out */
        static int tl = -1;
        if (tl < 0) { const char *e = getenv("UWPORT_TAUT_LOG"); tl = e && *e == '1'; }
        if (tl) {
            fprintf(stderr, "taut: %d of %d points, extra %.3f:", m, n, extra);
            for (int k = 0; k < m; k++) fprintf(stderr, " (%.2f %.2f %.2f)", q[k][0], q[k][1], q[k][2]);
            fprintf(stderr, "\n");
        }
    }
    if (pts && npts) memcpy(pts, q, sizeof q[0] * (size_t)m), *npts = m;
    return extra < 0 ? 0 : extra;
}
/* taut_pull's answers kept (a few hundred rays each): by the two ends to an eighth of a tile, the level's generation
   (tiles and doors) and the listener's tile's way field; with the pulled way's points (uwac_paths) */
#define TAUT_CACHE 128
/* (step 4) sel: the way field it was pulled on (way_use); bn, bq: the pulled way with the points that bend nothing
   left out (taut_bends; bn -1 until asked) */
static struct {
    int key[6]; unsigned gen, fill; float extra; int n; float pts[TAUT_PTS][3]; int sel, bn; float bq[TAUT_PTS][3];
    float tex;   /* (step 5) the way made exact's extra length (tiles; -1 not yet: taut_exact) */
} taut_cache[TAUT_CACHE];
static unsigned taut_fills;   /* (each slot's filling numbered; nothing reads it since edge_memo is kept by tiles) */
static int taut_slot(const float from[3], const float to[3], int st, int lt)
{
    int key[6] = {(int)floorf(from[0] * 8), (int)floorf(from[1] * 8), (int)floorf(from[2] * 8),
                  (int)floorf(to[0] * 8), (int)floorf(to[1] * 8), (int)floorf(to[2] * 8)};
    unsigned h = 2166136261u;
    for (int i = 0; i < 6; i++) h = (h ^ (unsigned)key[i]) * 16777619u;
    h ^= (unsigned)st * 31u + (unsigned)lt;
    if (way_sel) h ^= 0x9e3779b9u;   /* (the way through doors: a slot of its own) */
    int slot = (int)(h % TAUT_CACHE);
    if (taut_cache[slot].gen == level_gen + 1 && taut_cache[slot].sel == way_sel && !memcmp(taut_cache[slot].key, key, sizeof key)) return slot;
    seen_leaves = way_sel;
    float e = taut_pull(from, to, st, lt, taut_cache[slot].pts, &taut_cache[slot].n);
    seen_leaves = 0;
    memcpy(taut_cache[slot].key, key, sizeof key), taut_cache[slot].gen = level_gen + 1, taut_cache[slot].extra = e;
    taut_cache[slot].fill = ++taut_fills, taut_cache[slot].sel = way_sel, taut_cache[slot].bn = -1, taut_cache[slot].tex = -1.0f;
    return slot;
}
static int taut_on = 1;   /* (acoustics_corner_taut: 0 the walked way's length, as before) */
void uwac_corner_taut(int on) { taut_on = on != 0; }
/* the bands' middles, 300 Hz, 2.5 kHz and 12 kHz: their wavelengths in metres */
static const float LAMBDA_M[3] = {343.0f / 300.0f, 343.0f / 2500.0f, 343.0f / 12000.0f};
/* (2026-11-30 night, step 4 of work\steps\PLAN-rays-paths.md, "Each bend counts", acoustics_bend_each) the user: "the
   way that rays get to the player should dictate the way the sound sounds"; a way round two corners came out louder
   than a shorter one round one corner, as Maekawa took the whole way's extra length at once. Now each bend on the
   pulled way is a barrier of its own, with its own extra length (its two legs against the straight line between its
   neighbours), the losses in dB added, the spread over the longer way counted once (straight / way). Bends within a
   tile and a half of a barrier's first bend are that barrier (a wall's thickness, a door's frame: two edges of one
   opening, and the pulled way's points round one corner, which ISO
   9613-2's two-edge term holds near one edge with their whole extra length, far below two edges' sum). Each barrier
   4 dB less than Maekawa's thin screen, as a right-angle stone corner diffracts about 4.3 dB less than a thin screen
   (GTD against Maekawa, work\steps\research\rays\01-physics.md section 1), and 5 dB at least (Kurze-Anderson at the
   shadow line). Never louder than the whole way's one barrier, as before; a way of one barrier as before exactly. */
static int bend_each;
void uwac_bend_each(int on) { bend_each = on != 0; }
/* (2026-12-01, step 4.D(a) of work\steps\PLAN-rays-paths.md, "Soft shadow edge", acoustics_soft_edge: door_way's
   jamb test, below) */
static int soft_edge = 1;
void uwac_soft_edge(int on) { soft_edge = on != 0; }
/* a barrier's loss in dB for a way delta_m metres longer than the straight line, band b: Maekawa's 10 * log10(3 +
   20 N), N = 2 delta / the wavelength. (4.D(a) tried 10 * log10(1 + 20 N), 0 at the shadow line: it made sounds by
   an edge up to 1.3 dB louder than step 4 and moved every corner; the jamb test alone took the doorway's steps from
   5.2 / 7.2 / 8.6 to 3.2 / 5.9 / 7.8 dB an eighth of a square, never louder: work\steps\measure results2-s4da_*) */
static float barrier_db(float delta_m, int b)
{
    float n = 2.0f * (delta_m > 0 ? delta_m : 0) / LAMBDA_M[b];
    return 10.0f * log10f(3.0f + 20.0f * n);
}
/* the merge distance (tiles): bends within this of a barrier's first bend are that one barrier. 1.5 tiles (3.6 m) is
   more than a wall's thickness: it also takes in the pulled way's stray points round one corner, and a one-square jog
   (two real corners) counts as one barrier here, by Maekawa's C2 = 40 term with no ISO two-edge C3 (the review of
   step 4, findings 2 and 5: left for the user's ear test, or step 6) */
#define BEND_APART 1.5f
#define WEDGE_DB 4.0f
static float dist3(const float a[3], const float b[3]);
#define EDGE_PTS 32
static int edge_points(const float p[3], float e[EDGE_PTS][3]);
static int bends_loss(const float (*q)[3], int m, float g[3], float *len);
/* the points of a way (m of them) whose neighbours see each other left out (they bend nothing), but `fixed` (-1:
   none; its new index through *fixed); the count left */
static int way_drop(float (*q)[3], int m, int *fixed, int stx, int stz)
{
    for (int k = 1; k < m - 1; )
        if (k != *fixed && seen_from(q[k - 1], q[k + 1], stx, stz)) {
            memmove(q[k], q[k + 1], sizeof q[0] * (size_t)(m - k - 1)), m--;
            if (*fixed > k) (*fixed)--;
        } else k++;
    return m;
}
/* (step 4) a pulled way made exact where taut_pull's 16 rounds left it short (a bend 0.1 tile off its corner, a point
   left on a straight leg, so one corner read as two barriers), as uwac_paths' clean-up for step 3: up to 3 rounds of
   the points that bend nothing dropped; each other point put on the rock corner or jamb near it (edge_points, at the
   height of the line between its neighbours: the corner is upright) that both neighbours see, when the way is no more
   than 0.15 tile longer the first time and shorter after; then pulled toward its neighbours' middle as far as both
   see it (4 x 8 halvings). `fixed` stays where it is. The count left */
static int way_tighten(float (*q)[3], int m, int *fixed, int stx, int stz)
{
    unsigned char snapped[TAUT_PTS + 2] = {0};
    for (int round = 0; round < 3 && m >= 3; round++) {
        int was = m;
        m = way_drop(q, m, fixed, stx, stz);
        if (m != was) memset(snapped, 0, sizeof snapped);   /* (the indices moved: each may move again) */
        for (int k = 1; k < m - 1; k++) {
            float e[EDGE_PTS][3], now = dist3(q[k - 1], q[k]) + dist3(q[k], q[k + 1]), bl = snapped[k] ? now - 1e-4f : now + 0.15f;
            if (k == *fixed) continue;
            int ne = edge_points(q[k], e), bi = -1;
            for (int i = 0; i < ne; i++) {
                float ha = sqrtf((e[i][0] - q[k - 1][0]) * (e[i][0] - q[k - 1][0]) + (e[i][2] - q[k - 1][2]) * (e[i][2] - q[k - 1][2]));
                float hb = sqrtf((e[i][0] - q[k + 1][0]) * (e[i][0] - q[k + 1][0]) + (e[i][2] - q[k + 1][2]) * (e[i][2] - q[k + 1][2]));
                if (ha + hb > 1e-6f) e[i][1] = q[k - 1][1] + (q[k + 1][1] - q[k - 1][1]) * ha / (ha + hb);
                float l = dist3(q[k - 1], e[i]) + dist3(e[i], q[k + 1]);
                if (l < bl && open_air(e[i]) && seen_from(q[k - 1], e[i], stx, stz) && seen_from(e[i], q[k + 1], stx, stz)) bl = l, bi = i;
            }
            if (bi >= 0) memcpy(q[k], e[bi], sizeof q[0]), snapped[k] = 1;
        }
        for (int r = 0, moved = 1; r < 4 && moved; r++) {   /* (as taut_pull: at rest, the last round) */
            moved = 0;
            for (int k = 1; k < m - 1; k++) {
                if (k == *fixed || snapped[k]) continue;
                const float *a = q[k - 1], *b = q[k + 1];
                float tgt[3] = {0.5f * (a[0] + b[0]), 0.5f * (a[1] + b[1]), 0.5f * (a[2] + b[2])}, lo = 0, hi = 1, best[3];
                memcpy(best, q[k], sizeof best);
                for (int it = 0; it < 8; it++) {
                    float s = 0.5f * (lo + hi), v[3];
                    for (int i = 0; i < 3; i++) v[i] = q[k][i] + (tgt[i] - q[k][i]) * s;
                    if (open_air(v) && seen_from(a, v, stx, stz) && seen_from(v, b, stx, stz)) lo = s, memcpy(best, v, sizeof best);
                    else hi = s;
                }
                if (dist3(q[k], best) > TAUT_REST) moved = 1;
                memcpy(q[k], best, sizeof best);
            }
        }
    }
    return way_drop(q, m, fixed, stx, stz);
}
/* the pulled way of a cache slot with the points whose neighbours see each other left out (they bend nothing), made
   exact (way_tighten) when it still shows two barriers or more: kept in the slot; its count */
static int taut_bends(int slot, int stx, int stz)
{
    if (taut_cache[slot].bn >= 0) return taut_cache[slot].bn;
    int m = taut_cache[slot].n, none = -1;
    float (*q)[3] = taut_cache[slot].bq, g[3], len;
    memcpy(q, taut_cache[slot].pts, sizeof q[0] * (size_t)m);
    seen_leaves = taut_cache[slot].sel;
    m = way_drop(q, m, &none, stx, stz);
    if (bends_loss((const float (*)[3])q, m, g, &len) >= 2) m = way_tighten(q, m, &none, stx, stz);
    seen_leaves = 0;
    return taut_cache[slot].bn = m;
}
/* (2026-12-01, step 5) the extra length (tiles) of a cache slot's way made exact: taut_pull's 16 rounds leave its
   bends up to 0.1 tile off their corners (the harness's L-corner: 1.04 tiles extra, the corner's own 0.86: 1.4 ms
   too late), so for the delay the way is put on its rock corners (way_drop, way_tighten, as taut_bends) once a slot */
static float taut_exact(int slot, int stx, int stz)
{
    if (taut_cache[slot].tex >= 0) return taut_cache[slot].tex;
    int m = taut_cache[slot].n, none = -1;
    float q[TAUT_PTS + 2][3], len = 0;
    memcpy(q, taut_cache[slot].pts, sizeof q[0] * (size_t)m);
    seen_leaves = taut_cache[slot].sel;
    m = way_drop(q, m, &none, stx, stz);
    if (m >= 3) m = way_tighten(q, m, &none, stx, stz);
    seen_leaves = 0;
    /* (MCP, 2026-12-01) the length through the true corners: each bend moved onto the quarter-grid point it rests by
       (a rock corner, a door frame's jamb in its plane) when within 0.08 tile, as door_way's side test does; the way
       for the levels and the direction keeps its points 0.05 into the open (edge_points) */
    for (int k = 1; k < m - 1; k++) {
        float gx = floorf(q[k][0] * 4.0f + 0.5f) * 0.25f, gz = floorf(q[k][2] * 4.0f + 0.5f) * 0.25f;
        if (fabsf(q[k][0] - gx) < 0.08f && fabsf(q[k][2] - gz) < 0.08f) q[k][0] = gx, q[k][2] = gz;
    }
    for (int k = 1; k < m; k++) len += dist3(q[k - 1], q[k]);
    float ex = m >= 2 ? len - dist3(q[0], q[m - 1]) : 0;
    if (ex < 0) ex = 0;
    if (ex > taut_cache[slot].extra) ex = taut_cache[slot].extra;   /* (never longer than the pulled way) */
    return taut_cache[slot].tex = ex;
}
static int way_exact;   /* (step 5) 1: uwac_heard_extra_m by the way made exact (the delay row on) */
void uwac_way_exact(int on) { way_exact = on != 0; }
/* (2026-12-01, Distance fall at Physics, MCP) 1: round a corner the LEVEL by the way made exact too (its bends on the
   rock corners: taut_pull leaves them up to 0.1 tile off, the way up to 0.4 tile long at the harness's doorside, 2.5-3.5
   dB too quiet against the formula); 0: the pulled way's, as before */
static int level_exact;
void uwac_level_exact(int on) { level_exact = on != 0; }
/* the gain by band of a way of m points (tiles) bending round its barriers one after another, as above, without the
   spread (*len: the way's length, tiles); the number of barriers */
static int bends_loss(const float (*q)[3], int m, float g[3], float *len)
{
    float a[3] = {0, 0, 0};
    int nb = 0;
    *len = 0;
    for (int k = 1; k < m; k++) *len += dist3(q[k - 1], q[k]);
    for (int i = 1; i < m - 1; ) {
        int j = i;
        while (j + 1 < m - 1 && dist3(q[i], q[j + 1]) <= BEND_APART) j++;   /* (within reach of the barrier's first bend: the pulled way's points on one corner) */
        float legs = 0;
        for (int t = i - 1; t <= j; t++) legs += dist3(q[t], q[t + 1]);
        float delta = (legs - dist3(q[i - 1], q[j + 1])) * tile_m_;
        if (delta < 0) delta = 0;
        for (int b = 0; b < 3; b++) {
            float db = barrier_db(delta, b) - WEDGE_DB;
            a[b] += db < 5.0f ? 5.0f : db;
        }
        nb++, i = j + 1;
    }
    for (int b = 0; b < 3; b++) g[b] = powf(10.0f, -a[b] / 20.0f);
    return nb;
}
/* (2026-12-01, step 5 of work\steps\PLAN-rays-paths.md, "Sound takes its time") the extra metres of the way last
   handed out: uwac_path_round's (pr_), door_way's (dw_), and the one uwac_round_from / uwac_door_hear gave the caller
   (heard_: 0 for the straight line, through a door's leaf too) */
static float pr_extra_m, dw_extra_m, heard_extra_m;
float uwac_heard_extra_m(void) { return heard_extra_m; }
int uwac_path_round(const float from[3], const float to[3], float gain[3])
{
    pr_extra_m = 0;
    int raised = 0;
    uwac_path(from, to, gain);
    if (gain[1] >= 0.5f) return 0;
    float d = uwac_detour(from, to);
    if (d < 0 || (!rays_on && d >= ROUND_REACH)) return 0;
    if (rays_on) {
        /* (2026-11-30) the rays: the sound bent round the edges on its way (Maekawa's barrier: N = 2 * the way's extra
           length / the wavelength, 10 * log10(3 + 20 N) dB down: about 5 dB grazing an edge, more the longer the way
           and the higher the sound; the bands' middles 300 Hz, 2.5 kHz and 12 kHz), and spread over the longer way
           (straight / way). No reach of its own: as far as the way finder walks. */
        int st, lt, slot = -1;
        if (taut_on) {   /* (the way pulled tight: the edges' extra length, never longer than the walked way's) */
            slot = way_ends(from, to, &st, &lt) ? taut_slot(from, to, st, lt) : -1;
            float t = slot >= 0 ? taut_cache[slot].extra : -1.0f;
            if (t >= 0 && level_exact) t = taut_exact(slot, st % N, st / N);   /* (Physics: the way made exact) */
            if (t >= 0 && t < d) d = t;
        }
        float sx = from[0] - to[0], sy = from[1] - to[1], sz = from[2] - to[2];
        float straight = sqrtf(sx * sx + sy * sy + sz * sz) * tile_m_, extra = d * tile_m_, each[3], wl;
        /* (step 4) each bend its own barrier, on the pulled way: with two barriers or more */
        /* (the pulled way as it is shows one barrier: no rays spent cleaning it, and none it can lose) */
        int nb = bend_each && slot >= 0 && taut_cache[slot].extra >= 0 && bends_loss((const float (*)[3])taut_cache[slot].pts, taut_cache[slot].n, each, &wl) >= 2 ?
                 bends_loss((const float (*)[3])taut_cache[slot].bq, taut_bends(slot, st % N, st / N), each, &wl) : 0;
        for (int b = 0; b < 3; b++) {
            float k = powf(10.0f, -barrier_db(extra, b) / 20.0f);
            if (straight > 0.01f) k *= straight / (straight + extra);
            if (nb >= 2 && straight > 0.01f) {
                float ke = each[b] * straight / (straight + extra);
                if (ke < k) k = ke;
            }
            if (k > gain[b] + 1e-3f) gain[b] = k, raised = 1;
        }
        pr_extra_m = raised ? extra : 0;
        if (raised && way_exact && slot >= 0 && taut_cache[slot].extra >= 0) {   /* (step 5: the delay by the way made exact) */
            float te = taut_exact(slot, st % N, st / N) * tile_m_;
            if (te < pr_extra_m) pr_extra_m = te;
        }
        return raised;
    }
    for (int b = 0; b < 3; b++) {
        static const float OLD_K[3] = {1.0f, 0.8f, 0.5f};   /* ("Open door muffling" None: the way round as before) */
        float k = (open_none ? OLD_K[b] : open_g[b]) * (1.0f - d / ROUND_REACH);
        if (k > gain[b] + 1e-3f) gain[b] = k, raised = 1;
    }
    pr_extra_m = raised ? d * tile_m_ : 0;
    return raised;
}

/* --- the paths (2026-11-30, step 2 of work\steps\PLAN-rays-paths.md: logged only, nothing heard changes) --- */
/* the first shut door the straight line from `to` to p crosses, not one in the source's own tile (stx, stz), as
   path_ray walks it: 1 + its index, 0 none (a wall stops the walk) */
static int door_on_line(const float to[3], const float p[3], int stx, int stz)
{
    float d[3] = {p[0] - to[0], p[1] - to[1], p[2] - to[2]}, o[3] = {to[0], to[1], to[2]};
    float left = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) - 2e-3f;
    for (int k = 0; k < 16 && left > 0; k++) {
        UwaHit h;
        if (ray_walk(o, d, left, &h, NULL) != 1) return 0;
        float adv = h.dist + 2e-3f, len = left + 2e-3f;
        float hx = o[0] + d[0] / len * h.dist, hz = o[2] + d[2] / len * h.dist;
        if (h.kind == UWA_DOOR && h.door && ((int)floorf(hx) != stx || (int)floorf(hz) != stz)) return h.door;
        for (int i = 0; i < 3; i++) o[i] += d[i] / len * adv;
        d[0] = p[0] - o[0], d[1] = p[1] - o[1], d[2] = p[2] - o[2];
        left -= adv;
    }
    return 0;
}
static unsigned path_hash(unsigned h, int v) { return (h ^ (unsigned)v) * 16777619u; }
/* the edges a way may bend round near p (a tile round it), at p's height: rock's convex corners (a grid corner with
   one solid tile of its four) moved 0.05 tile into the open, away from that tile, and a framed door's jambs moved
   0.05 into its opening (EDGE_PTS at most, defined above) */
static int edge_points(const float p[3], float e[EDGE_PTS][3])
{
    int n = 0, cx = (int)floorf(p[0] + 0.5f), cz = (int)floorf(p[2] + 0.5f);
    for (int z = cz - 1; z <= cz + 1; z++)
        for (int x = cx - 1; x <= cx + 1; x++) {
            int solid = 0, sx = 0, sz = 0;
            for (int j = 0; j < 4; j++) {
                int tx = x - 1 + (j & 1), tz = z - 1 + (j >> 1);
                const UwaTile *t = tile_at(tx, tz);
                if (!t || t->type == UWAT_SOLID) solid++, sx = tx, sz = tz;
            }
            if (solid != 1 || n >= EDGE_PTS) continue;
            /* (away from the solid tile's middle: each axis 0.5 of it, so 0.0707 of that is 0.05 along the diagonal) */
            e[n][0] = (float)x + ((float)x - (float)sx - 0.5f) * 0.0707107f, e[n][1] = p[1], e[n][2] = (float)z + ((float)z - (float)sz - 0.5f) * 0.0707107f;
            n++;
        }
    for (int z = (int)floorf(p[2]) - 1; door_frames && z <= (int)floorf(p[2]) + 1; z++)
        for (int x = (int)floorf(p[0]) - 1; x <= (int)floorf(p[0]) + 1; x++) {
            if (x < 0 || x >= N || z < 0 || z >= N || !frame_at[z * N + x]) continue;
            const UwaDoor *d = &doors[frame_at[z * N + x] - 1];
            int span_x = (d->heading & 2) == 0;   /* (as ray_walk: heading 0 / 4 spans x, its plane z = tz + 0.5) */
            for (int s = 0; s < 2 && n < EDGE_PTS; s++) {
                float u = s ? DOOR_RIGHT - 0.05f : DOOR_LEFT + 0.05f;
                e[n][0] = (float)x + (span_x ? u : 0.5f), e[n][1] = p[1], e[n][2] = (float)z + (span_x ? 0.5f : u);
                n++;
            }
        }
    return n;
}
static float dist3(const float a[3], const float b[3])
{
    float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}
/* uwac_paths' work; round_g: uwac_path_round's gains already worked out by a caller that knows it raised the sound
   (uwac_round_from: only the way round is wanted then, the straight line left out), NULL: all of it */
static int paths_do(const float from[3], const float to[3], UwaPath *out, int max, const float *round_g)
{
    float c[3] = {from[0], from[1], from[2]}, g[3], gr[3];
    int n = 0, st, lt;
    if (max <= 0) return 0;
    if (round_g) memcpy(gr, round_g, sizeof gr);
    uwac_lift(c);   /* (the source as uwac_path lifts it for its rays) */
    float sx = c[0] - to[0], sy = c[1] - to[1], sz = c[2] - to[2], straight = sqrtf(sx * sx + sy * sy + sz * sz);
    /* the straight line: clear (or through rock), or through a shut door's leaf; heard from the source */
    if (!round_g) uwac_path(from, to, g);
    if (!round_g && (g[0] > 0 || g[1] > 0 || g[2] > 0)) {
        int tx = (int)floorf(c[0]), tz = (int)floorf(c[2]);
        int dr = have_grid && open_air(c) && open_air(to) ? door_on_line(to, c, tx, tz) : 0;
        UwaPath *p = &out[n++];
        p->type = dr ? UWAP_LEAF : UWAP_DIRECT;
        p->id = path_hash(2166136261u, p->type);
        if (dr) p->id = path_hash(p->id, doors[dr - 1].id);
        memcpy(p->arrive, c, sizeof p->arrive), memcpy(p->gain, g, sizeof p->gain);
        p->length = straight, p->edges = 0;
    }
    /* round the edges: when today's way round raises the sound (uwac_path_round), the way pulled tight (taut_pull's,
       whether or not the Esc row uses its length); heard from its last edge, nudged into the open */
    if (n < max && (round_g || uwac_path_round(from, to, gr)) && way_ends(from, to, &st, &lt) && way_cost[st] < WAY_NONE) {
        UwaPath *p = &out[n];
        int slot = taut_slot(from, to, st, lt), m = taut_cache[slot].n, sxs = st % N, szs = st / N;
        float q[TAUT_PTS][3];
        unsigned char snapped[TAUT_PTS] = {0};
        memcpy(q, taut_cache[slot].pts, sizeof q[0] * (size_t)m);
        /* the pulled way made exact on a copy (the cache's, and so the sound's, untouched): taut_pull's 16 rounds can
           leave a bend short of its edge, or a point on a straight run between two bends. Each round: a point whose
           neighbours see each other is dropped (no bend there); then each bend is put on the nearest edge both its
           neighbours see (edge_points), when that makes the way no more than 0.15 tile longer */
        for (int round = 0; round < 4 && m >= 3; round++) {
            int changed = 0;
            for (int k = 1; k < m - 1; )
                if (seen_from(q[k - 1], q[k + 1], sxs, szs)) {
                    memmove(q[k], q[k + 1], sizeof q[0] * (size_t)(m - k - 1)), memmove(&snapped[k], &snapped[k + 1], (size_t)(m - k - 1));
                    m--, changed = 1;
                } else k++;
            for (int k = 1; k < m - 1; k++) {
                /* (the edges round the bend and along its two legs, a tile apart: a bend left past its corner, its
                   leg grazing the corner, finds it there) */
                float now = dist3(q[k - 1], q[k]) + dist3(q[k], q[k + 1]), bl = snapped[k] ? now - 1e-4f : now + 0.15f, best[3];
                int bi = -1;   /* (a bend already on an edge moves only to a shorter one) */
                for (int leg = 0; leg < 3; leg++) {
                    const float *a = leg == 2 ? q[k + 1] : q[k - 1];
                    int steps = leg ? (int)dist3(q[k], a) + 1 : 1;
                    for (int s = 0; s < steps; s++) {
                        float at[3], e[EDGE_PTS][3], f = leg ? (float)s / (float)steps : 0;
                        for (int c = 0; c < 3; c++) at[c] = q[k][c] + (a[c] - q[k][c]) * f;
                        at[1] = q[k][1];   /* (the edges at the bend's height) */
                        int ne = edge_points(at, e);
                        for (int i = 0; i < ne; i++) {
                            float l = dist3(q[k - 1], e[i]) + dist3(e[i], q[k + 1]);
                            if (l < bl && dist3(e[i], q[k]) > 1e-4f && open_air(e[i]) && seen_from(q[k - 1], e[i], sxs, szs) && seen_from(e[i], q[k + 1], sxs, szs))
                                bl = l, bi = 1, memcpy(best, e[i], sizeof best);
                        }
                    }
                }
                if (bi >= 0) memcpy(q[k], best, sizeof q[0]), snapped[k] = 1, changed = 1;
            }
            if (!changed) break;
        }
        p->type = UWAP_EDGE, p->id = path_hash(2166136261u, UWAP_EDGE), p->edges = m - 2;
        memcpy(p->gain, gr, sizeof p->gain);
        if (m >= 3) {
            float len = 0;
            for (int k = 1; k < m; k++) len += dist3(q[k - 1], q[k]);
            p->length = len;
            /* the id: each edge's grid corner (rounded to whole x and z, so the id holds while the floats move) */
            for (int k = 1; k < m - 1; k++) p->id = path_hash(path_hash(p->id, (int)floorf(q[k][0] + 0.5f)), (int)floorf(q[k][2] + 0.5f));
            /* heard from the last edge, in the open: an edge put on (already 0.05 into the open), else moved 0.05 tile
               away from the line between its neighbours (that line cuts the corner's rock: away from it is open) */
            const float *e = q[m - 2], *a = q[m - 3], *b = q[m - 1];
            float ox = e[0] - 0.5f * (a[0] + b[0]), oz = e[2] - 0.5f * (a[2] + b[2]), ol = sqrtf(ox * ox + oz * oz);
            float w[3] = {e[0], e[1], e[2]};
            if (!snapped[m - 2] && ol > 1e-6f) w[0] += 0.05f * ox / ol, w[2] += 0.05f * oz / ol;
            memcpy(p->arrive, open_air(w) ? w : e, sizeof p->arrive);
        } else {   /* (no pulled way, or no bend in it: the walked way's, heard from the waypoint) */
            float wp[3], dt = uwac_detour(from, to);
            if (!uwac_waypoint(from, to, wp)) memcpy(wp, c, sizeof wp);
            memcpy(p->arrive, wp, sizeof p->arrive);
            p->length = straight + (dt > 0 ? dt : 0), p->edges = 0;
            p->id = path_hash(path_hash(p->id, (int)floorf(wp[0])), (int)floorf(wp[2]));
        }
        n++;
    }
    return n;
}
int uwac_paths(const float from[3], const float to[3], UwaPath *out, int max) { return paths_do(from, to, out, max, NULL); }

/* (2026-11-30 night, step 3 of work\steps\PLAN-rays-paths.md) the way round a corner as uwaudio.c hears it: the gains
   uwac_path_round gives (unchanged), and where the sound is heard from when the way round raised it. mode 1: the
   first tile middle on the walked way the listener sees (uwac_waypoint, as before); 2: the way's last edge, the
   corner it bends round (uwac_paths' way round), the arrival point of the first sound that reaches the listener.
   The edge is kept for the two ends' tiles (edge_memo, with the level's generation): the corner a way bends round
   is the same while neither end leaves its tile (the edge is put on the rock corner or door jamb itself), and the
   clean-up (uwac_paths, hundreds of rays) ran on nearly every tick of a moving sound when it was kept by the taut
   cache's 1/8-tile slot (the harness's 16 walking sources: 1.29 ms worst tick). 1 when raised and a place found. */
#define EDGE_MEMO 256
static struct { int st, lt; unsigned gen; int ok; float at[3]; } edge_memo[EDGE_MEMO];
int uwac_round_from(const float from[3], const float to[3], float g[3], float wp[3], int mode)
{
    heard_extra_m = 0;
    if (!uwac_path_round(from, to, g)) return 0;
    heard_extra_m = pr_extra_m;
    if (mode >= 2) {
        int st, lt;
        if (way_ends(from, to, &st, &lt) && way_cost[st] < WAY_NONE) {
            int slot = (int)(((unsigned)st * 2654435761u ^ (unsigned)lt * 40503u) % EDGE_MEMO);
            /* (the review of step 3) a kept edge is used only while the listener still sees it (one ray): on an S-shaped
               way the edge found from one spot of the tile may be hidden from another; then it is found again */
            int kept = edge_memo[slot].gen == level_gen + 1 && edge_memo[slot].st == st && edge_memo[slot].lt == lt;
            if (kept && edge_memo[slot].ok && !seen_from(to, edge_memo[slot].at, st % N, st / N)) kept = 0;
            if (!kept) {
                UwaPath p[4];
                /* (the source lifted off the floor as uwac_path lifts it for its rays: a game sound's place is its foot,
                   and the taut way's rays from the floor's own plane graze it; the harness lifts it already) */
                float lf[3] = {from[0], from[1], from[2]};
                uwac_lift(lf);
                int n = paths_do(lf, to, p, 4, g);
                edge_memo[slot].st = st, edge_memo[slot].lt = lt, edge_memo[slot].gen = level_gen + 1, edge_memo[slot].ok = 0;
                for (int i = 0; i < n; i++)
                    if (p[i].type == UWAP_EDGE && seen_from(to, p[i].arrive, st % N, st / N)) {
                        memcpy(edge_memo[slot].at, p[i].arrive, sizeof edge_memo[slot].at), edge_memo[slot].ok = 1;
                        break;
                    }
            }
            if (edge_memo[slot].ok) { memcpy(wp, edge_memo[slot].at, sizeof edge_memo[slot].at); return 1; }
        }
    }
    /* (the review of step 4: raised with no place found is 2, apart from 0, so the caller does not take the raised
       gains for the straight line) */
    return uwac_waypoint(from, to, wp) ? 1 : 2;
}

/* --- through a shut door (2026-11-30 night, step 4 of work\steps\PLAN-rays-paths.md) --- */
/* The user: a rat behind a shut wooden door "is too loud through the wooden door it doesn't sound like he is behind
   anything"; "i want it to sound like something is coming from around a corner or from under a door .. the way that
   rays get to the player should dictate the way the sound sounds".
   - "Sound under doors" (gap): a sound whose straight line goes through a shut door's leaf is heard from the slot
     under it (work\steps\research\rays\01-physics.md section 2: the gap carries the leak, so the first sound comes
     from there, at floor level), at our rays' level through the leaf, never louder (the row Sound under doors level:
     as it is, 4 dB less, or Gomperts' slot at 2 + 2 m, -21 / -19 / -24 dB, where that is lower).
   - "Ways through doors" (way): beside a shut door a sound was silent (the way finder never passed one: rock on the
     straight line, no way round), a square away from being heard through the leaf. Now the way may pass a shut door
     (way field [1]), the leaf's through on top of the bends on its way, so the sound fades as the rat moves aside,
     no cliff; heard from the slot (gap on: the slot is the opening, so the way's bends are only those on either side
     of it) or the leaf's middle. A portcullis is passed already, as before. Never louder than the straight line
     through the leaves would be. */
#define SLOT_UP 0.04f   /* the slot's height over the door's floor (tiles: about 10 cm, under the leaf's bottom edge) */
static const float GAP_PHYS[3] = {0.0891f, 0.1122f, 0.0631f};   /* (-21 / -19 / -24 dB) */
/* a shut door's point: on the slot (slot 1: its point nearest the straight line from a to b, kept 0.02 inside the
   opening) or the leaf's middle (0), in the door's plane */
static void door_point(const UwaDoor *d, const float a[3], const float b[3], int slot, float out[3])
{
    int span_x = (d->heading & 2) == 0;   /* (as ray_walk: heading 0 / 4 spans x, its plane z = tz + 0.5) */
    float plane = span_x ? (float)d->tz + 0.5f : (float)d->tx + 0.5f, pa = span_x ? a[2] : a[0], pb = span_x ? b[2] : b[0];
    float f = fabsf(pb - pa) > 1e-6f ? (plane - pa) / (pb - pa) : 0.5f;
    f = f < 0 ? 0 : f > 1 ? 1 : f;
    float u = span_x ? a[0] + (b[0] - a[0]) * f - (float)d->tx : a[2] + (b[2] - a[2]) * f - (float)d->tz;
    float lo = (door_frames ? DOOR_LEFT : 0) + 0.02f, hi = (door_frames ? DOOR_RIGHT : 1.0f) - 0.02f;
    u = !slot ? 0.5f : u < lo ? lo : u > hi ? hi : u;
    const UwaTile *t = tile_at(d->tx, d->tz);
    float y = (t ? (float)t->height * STEP : 0) + (slot ? SLOT_UP : DOOR_HIGH * 0.5f);
    out[0] = span_x ? (float)d->tx + u : plane, out[1] = y, out[2] = span_x ? plane : (float)d->tz + u;
}
/* 1 when p lies on door d's plane (within its tile) */
static int on_door_plane(const UwaDoor *d, const float p[3])
{
    int span_x = (d->heading & 2) == 0;
    float plane = span_x ? (float)d->tz + 0.5f : (float)d->tx + 0.5f;
    return fabsf((span_x ? p[2] : p[0]) - plane) < 0.01f && (int)floorf(p[0]) == d->tx && (int)floorf(p[2]) == d->tz;
}
/* the whole way's one barrier, as round a corner before: Maekawa by the way's extra length ex_m (metres), by band */
static void one_barrier(float ex_m, float g[3])
{
    for (int b = 0; b < 3; b++) g[b] = powf(10.0f, -barrier_db(ex_m, b) / 20.0f);
}
/* (the review of step 4) the way through shut doors kept by the two ends' TILES and the level's generation, as
   edge_memo (step 3): the work below (a pulled way on field [1], made exact, hundreds to thousands of rays) ran again
   whenever either end moved an eighth of a tile. Kept: the last shut door on the walked way (1 + its index; 0 none),
   the leaves' through on it, and the way's points (gap: to the slot and from it, the slot at index at; else the way
   through the leaf, at -1). The gains are worked out from them on every call, with the ends where they are now.
   level_gen moves with the tiles, the doors, the tile's size and the materials (uwac_tile_m, uwac_materials). */
#define DOOR_MEMO 256
static struct { int st, lt, gap, wd, m, at; unsigned gen; float lv[3]; float q[TAUT_PTS + 1][3]; } door_memo[DOOR_MEMO];
static int taut_log = -1;   /* (UWPORT_TAUT_LOG, read once) */
/* the way through shut doors from c (the source, lifted) to `to`, field [1]: its gain by band (the leaves' through,
   the bends, the spread) and the last shut door on it (1 + its index; 0: no way, or none that passes a shut door).
   Caveats (rare in the original's maps): the pulled way may cut through a leaf off the walked tiles, which is not
   charged; the walk does not weigh doors, so of two ways it takes the shorter, not the louder (quieter, the safe side) */
static int door_way(const float c[3], const float to[3], int gap, float g[3])
{
    int st, lt, wd = 0;
    if (!door_blocks) return 0;   /* (no shut door in the level: no way through one) */
    way_use(1);
    if (!way_ends(c, to, &st, &lt) || way_cost[st] >= WAY_NONE) { way_use(0); return 0; }
    /* (the slot by a mixed hash: st * K % 64 keeps only st's low bits, its x, so a column of tiles shared one slot) */
    unsigned hm = path_hash(path_hash(path_hash(2166136261u, st), lt), gap);
    hm ^= hm >> 16;
    int ms = (int)(hm % DOOR_MEMO);
    int kept = door_memo[ms].gen == level_gen + 1 && door_memo[ms].st == st && door_memo[ms].lt == lt && door_memo[ms].gap == gap;
    if (kept && door_memo[ms].wd && door_memo[ms].m >= 3) {
        /* (as edge_memo: a kept way is used only while its first point is seen from the source where it is now and its
           last from the listener, two rays; else, worked out from here again) */
        const float (*q)[3] = (const float (*)[3])door_memo[ms].q;
        int m = door_memo[ms].m;
        seen_leaves = door_memo[ms].at < 0;   /* (the way through the leaf: a leaf hides nothing on it) */
        int s1 = seen_from(c, q[1], st % N, st / N), s2 = s1 && seen_from(q[m - 2], to, st % N, st / N);
        if (!s2) kept = 0;
        seen_leaves = 0;
        if (taut_log < 0) { const char *e = getenv("UWPORT_TAUT_LOG"); taut_log = e && *e == '1'; }
        if (taut_log && !kept) fprintf(stderr, "door way: kept for its tiles, %s no longer seen: found again\n", s1 ? "its last point" : "its first point");
    } else if (taut_log > 0 && door_memo[ms].gen) {
        fprintf(stderr, "door way: not kept (%s)\n", door_memo[ms].gen != level_gen + 1 ? "the level changed" : "another pair of tiles");
    }
    if (!kept) {
        float lv[3] = {1, 1, 1};
        int m = 0, at = -1;
        for (int t = st, guard = 0; t >= 0 && guard < N * N; t = way_from[t], guard++) {   /* (from the source to the listener) */
            if (t != st && door_block[t]) {   /* (a door in the source's own tile does not count, as path_ray) */
                const UwaMaterial *mt = uwacmat_get(doors[door_block[t] - 1].mat);
                for (int b = 0; b < 3; b++) lv[b] *= mt ? mt->through[b] : 0;
                wd = door_block[t];
            }
            if (t == lt) break;
        }
        int slot = wd ? taut_slot(c, to, st, lt) : -1, cut = -1;
        float (*q)[3] = door_memo[ms].q;
        if (slot < 0 || taut_cache[slot].extra < 0 || taut_cache[slot].n < 2) wd = 0;
        if (wd && gap) {   /* (where the pulled way crosses the door's plane in its own tile, from the listener back: the leg cut) */
            const UwaDoor *d = &doors[wd - 1];
            const float (*p)[3] = (const float (*)[3])taut_cache[slot].pts;
            int span_x = (d->heading & 2) == 0, n = taut_cache[slot].n;
            float plane = span_x ? (float)d->tz + 0.5f : (float)d->tx + 0.5f;
            for (int k = n - 1; k >= 1 && cut < 0; k--) {
                float s0 = (span_x ? p[k - 1][2] : p[k - 1][0]) - plane, s1 = (span_x ? p[k][2] : p[k][0]) - plane;
                if (on_door_plane(d, p[k - 1]) || on_door_plane(d, p[k])) cut = k;
                else if ((s0 > 0) != (s1 > 0)) {
                    float f = s0 / (s0 - s1), x = p[k - 1][0] + (p[k][0] - p[k - 1][0]) * f, z = p[k - 1][2] + (p[k][2] - p[k - 1][2]) * f;
                    if ((int)floorf(x) == d->tx && (int)floorf(z) == d->tz) cut = k;
                }
            }
            if (cut >= 1) {   /* (the slot is the opening: the way to it and from it, made exact with the slot held) */
                float sp[3];
                door_point(d, c, to, 1, sp);
                for (int k = 0; k < cut; k++) if (!on_door_plane(d, p[k])) memcpy(q[m++], p[k], sizeof q[0]);
                at = m;
                memcpy(q[m++], sp, sizeof q[0]);
                for (int k = cut; k < n; k++) if (!on_door_plane(d, p[k])) memcpy(q[m++], p[k], sizeof q[0]);
                /* (the points kept were pulled toward the leaf at the ear's height; the slot lies on the floor) */
                seen_leaves = 1;
                m = way_tighten(q, m, &at, st % N, st / N);
                seen_leaves = 0;
                if (taut_log < 0) { const char *e = getenv("UWPORT_TAUT_LOG"); taut_log = e && *e == '1'; }
                if (taut_log) {   /* (the checks: the way to the slot and from it) */
                    fprintf(stderr, "slot way: %d points, the slot %d:", m, at);
                    for (int k = 0; k < m; k++) fprintf(stderr, " (%.3f %.3f %.3f)", q[k][0], q[k][1], q[k][2]);
                    fprintf(stderr, "\n");
                }
            }
        }
        if (wd && at < 0) {   /* (through the leaf, round its jambs: the pulled way, cleaned) */
            m = taut_bends(slot, st % N, st / N);
            memcpy(q, taut_cache[slot].bq, sizeof q[0] * (size_t)m);
        }
        door_memo[ms].st = st, door_memo[ms].lt = lt, door_memo[ms].gap = gap, door_memo[ms].gen = level_gen + 1;
        door_memo[ms].wd = wd, door_memo[ms].m = m, door_memo[ms].at = at;
        memcpy(door_memo[ms].lv, lv, sizeof lv);
    }
    wd = door_memo[ms].wd;
    if (wd) {
        /* the gains, with the ends where they are now */
        int m = door_memo[ms].m, at = door_memo[ms].at;
        float q[TAUT_PTS + 1][3], ls[3], straight = dist3(c, to), whole[3];
        memcpy(q, door_memo[ms].q, sizeof q[0] * (size_t)m);
        memcpy(q[0], c, sizeof q[0]), memcpy(q[m - 1], to, sizeof q[0]);
        if (at > 0) {
            /* (each side its own barriers: the slot is no bend. The source is the ball of rays uwac_path sends to, so
               that the way fades as the straight line through the leaf does: each of its points that sees the slot has
               no bend on its side, the others bend round the same edges; the gains averaged, as there. Each point
               never louder than the whole way's one barrier, as round a corner (Each bend counts, the review of step
               4); one barrier: that one, as before) */
            float gb[3], lb, sum[3] = {0, 0, 0};
            door_point(&doors[wd - 1], c, to, 1, q[at]);
            int nb = bends_loss((const float (*)[3])q + at, m - at, gb, &lb), np = 0, csees = 0;
            float cside = 0, ex = q[1][0], ez = q[1][2];
            /* (one bend before the slot, an upright edge: whether a point of the ball sees the slot is which side of
               the line from it to the slot the edge lies on, against the centre's own ray; no ray a point. More bends:
               a ray each) */
            if (at == 2) {
                /* (the edge itself: a rock corner's point was put 0.05 into the open, edge_points; its line is the
                   grid corner's) */
                const float *s = q[at];
                float gx = floorf(ex + 0.5f), gz = floorf(ez + 0.5f);
                if (fabsf(ex - gx) < 0.08f && fabsf(ez - gz) < 0.08f) ex = gx, ez = gz;
                cside = (s[0] - c[0]) * (ez - c[2]) - (s[2] - c[2]) * (ex - c[0]);
                csees = seen_from(c, s, st % N, st / N);
            }
            /* (2026-12-01, step 4.D(a), Soft shadow edge) the slot in sight of the centre (no bend before it): until
               now every point of the ball counted as seeing it, and the ball was weighed against an edge only once
               the centre had gone behind the jamb, so half the ball went into shadow at one step (the harness's
               sweep: 8 dB at 12 kHz in an eighth of a square). Now each point is tested against the door tile's
               jambs on the source's side (its face's corners, where the tile beside it is rock): a line to the slot
               crossing that face outside the tile bends round the corner, at the same barrier as behind it. No ray
               spent: the corners are the grid's */
            int jamb = 0, jspan = 0, jrock[2] = {0, 0};
            float jface = 0;
            if (soft_edge && at == 1) {
                const UwaDoor *d = &doors[wd - 1];
                jspan = (d->heading & 2) == 0;
                float plane = jspan ? (float)d->tz + 0.5f : (float)d->tx + 0.5f, pc = jspan ? c[2] : c[0];
                jface = plane + (pc > plane ? 0.5f : -0.5f);
                for (int e = 0; e < 2; e++) {
                    const UwaTile *nt = jspan ? tile_at(d->tx + (e ? 1 : -1), d->tz) : tile_at(d->tx, d->tz + (e ? 1 : -1));
                    jrock[e] = !nt || nt->type == UWAT_SOLID;
                }
                jamb = jrock[0] || jrock[1];
            }
            for (int k = -1; k < RAYS_BALL; k++) {
                float p[TAUT_PTS + 1][3], ga[3], la, one[3];
                memcpy(p, q, sizeof q[0] * (size_t)(at + 1));
                if (k >= 0) ball_point(c, k, p[0]);
                if (k >= 0 && !open_air(p[0])) continue;
                int pm = at + 1, sees;
                if (jamb) {
                    const UwaDoor *d = &doors[wd - 1];
                    const float *sl = q[at];
                    float pd = jspan ? p[0][2] : p[0][0], sd = jspan ? sl[2] : sl[0];
                    float f = fabsf(sd - pd) > 1e-6f ? (jface - pd) / (sd - pd) : -1.0f;
                    sees = 0;
                    if (f > 0 && f < 1) {
                        float u = (jspan ? p[0][0] + (sl[0] - p[0][0]) * f - (float)d->tx : p[0][2] + (sl[2] - p[0][2]) * f - (float)d->tz);
                        int side = u < 0 ? 0 : u > 1 ? 1 : -1;
                        if (side >= 0 && jrock[side]) {   /* (round that corner) */
                            float ey = p[0][1] + (sl[1] - p[0][1]) * f;
                            p[1][0] = jspan ? (float)d->tx + (float)side : jface, p[1][1] = ey;
                            p[1][2] = jspan ? jface : (float)d->tz + (float)side;
                            memcpy(p[2], sl, sizeof p[0]), pm = 3;
                        }
                    }
                } else if (pm <= 2) sees = 0;
                else if (at == 2) {
                    const float *s = q[at];
                    float side = (s[0] - p[0][0]) * (ez - p[0][2]) - (s[2] - p[0][2]) * (ex - p[0][0]);
                    sees = (side > 0) == (cside > 0) ? csees : !csees;
                } else sees = seen_from(p[0], p[at], st % N, st / N);
                if (sees) memcpy(p[1], p[at], sizeof p[0]), pm = 2;   /* (it sees the slot) */
                int na = bends_loss((const float (*)[3])p, pm, ga, &la);
                /* (the one barrier: the extra length on either side of the slot, against the straight lines to it and
                   from it; the slot is the opening, its dip to the floor bends nothing) */
                float ln = la + lb, sp = dist3(p[0], to);
                if (k < 0) dw_extra_m = (ln - sp > 0 ? ln - sp : 0) * tile_m_;   /* (step 5: the centre's way) */
                one_barrier((la - dist3(p[0], p[pm - 1]) + lb - dist3(q[at], to)) * tile_m_, whole);
                for (int b = 0; b < 3; b++) {
                    one[b] = na + nb == 0 ? 1.0f : !bend_each || na + nb < 2 ? whole[b] : ga[b] * gb[b];
                    if (one[b] > whole[b] && na + nb > 0) one[b] = whole[b];
                    sum[b] += one[b] * (ln > 1e-6f && sp < ln ? sp / ln : 1.0f);
                }
                np++;
            }
            for (int b = 0; b < 3; b++) ls[b] = sum[b] / (float)(np ? np : 1);
        } else {   /* (through the leaf, round its jambs) */
            float len;
            int nb = bends_loss((const float (*)[3])q, m, ls, &len);
            dw_extra_m = (len - straight > 0 ? len - straight : 0) * tile_m_;   /* (step 5) */
            one_barrier((len - straight) * tile_m_, whole);
            for (int b = 0; b < 3; b++) {
                ls[b] = !bend_each || nb < 2 || whole[b] < ls[b] ? whole[b] : ls[b];
                ls[b] *= len > 1e-6f && straight < len ? straight / len : 1.0f;
            }
        }
        for (int b = 0; b < 3; b++) g[b] = door_memo[ms].lv[b] * ls[b];
    }
    way_use(0);
    return wd;
}
/* raised: g is the way round's (uwac_round_from placed it); else the straight line's (uwac_path) */
int uwac_door_hear(const float from[3], const float to[3], float g[3], float at[3], int gap, int gap_level, int way, int raised)
{
    float c[3] = {from[0], from[1], from[2]}, gw[3];
    if (!have_grid || !rays_on || (!gap && !way) || (raised && !way) || g[1] >= 0.5f) return 0;
    uwac_lift(c);   /* (the source as uwac_path lifts it for its rays) */
    if (!open_air(c) || !open_air(to)) return 0;
    int tx = (int)floorf(c[0]), tz = (int)floorf(c[2]), dr = raised ? 0 : door_on_line(to, c, tx, tz), wd = way ? door_way(c, to, gap, gw) : 0, said = 0;
    if (dr && doors[dr - 1].bars) dr = 0;   /* (a portcullis: heard through its bars, as before) */
    int better = 0;
    float gg[3] = {g[0], g[1], g[2]};
    for (int b = 0; wd && b < 3; b++) if (gw[b] > g[b] * 1.001f + 1e-9f) better = 1;   /* (relative: an iron door's way is under -60 dB) */
    if (raised) {
        /* (the review of step 4) a way round was raised: the way through the door as well, the louder of the two by
           band (not their sum: "too loud"); heard from the door where it is the louder in the middle band, else from
           the way round's place (returns 0 then, its gains raised where the door's way is louder) */
        for (int b = 0; gap && wd && b < 3; b++) {   /* (Sound under doors level, on what comes under the door) */
            if (gap_level == 1) gw[b] *= 0.6310f;
            else if (gap_level == 2 && gw[b] > GAP_PHYS[b]) gw[b] = GAP_PHYS[b];
        }
        better = 0;
        for (int b = 0; wd && b < 3; b++) if (gw[b] > g[b] * 1.001f + 1e-9f) better = 1;   /* (relative: an iron door's way is under -60 dB) */
        if (!wd || !better) return 0;
        for (int b = 0; b < 3; b++) if (gw[b] > g[b]) g[b] = gw[b];
        if (gw[1] <= gg[1]) return 0;
        door_point(&doors[wd - 1], c, to, gap, at);
        if (!seen_from(to, at, tx, tz)) return 0;
        heard_extra_m = dw_extra_m;   /* (step 5) */
        return gap ? UWAC_HEAR_SLOT : UWAC_HEAR_LEAF;
    }
    if (wd && better) {   /* the way through the door, louder than the straight line in some band: the louder of the two by band */
        for (int b = 0; b < 3; b++) if (gw[b] > gg[b]) gg[b] = gw[b];
        door_point(&doors[wd - 1], c, to, gap, at);
        said = gap ? UWAC_HEAR_SLOT : UWAC_HEAR_LEAF;
    } else if (dr && gap) door_point(&doors[dr - 1], c, to, 1, at), said = UWAC_HEAR_SLOT;   /* (the straight line through the leaf) */
    if (!said) return 0;
    if (!seen_from(to, at, tx, tz)) {   /* (the slot hidden from the listener, a corner past the door: the way's first square it sees) */
        if (!(wd && better)) return 0;
        way_use(1);
        int ok = uwac_waypoint(c, to, at);
        way_use(0);
        if (!ok) return 0;
        said = UWAC_HEAR_LEAF;
    }
    for (int b = 0; gap && b < 3; b++) {   /* (Sound under doors level) */
        if (gap_level == 1) gg[b] *= 0.6310f;
        else if (gap_level == 2 && gg[b] > GAP_PHYS[b]) gg[b] = GAP_PHYS[b];
    }
    memcpy(g, gg, sizeof gg);
    heard_extra_m = wd && better ? dw_extra_m : 0;   /* (step 5: through the leaf on the straight line, none) */
    return said;
}

/* what the floor under a point is made of (a preset index); -1 outside the map, in rock, or before a level */
int uwac_floor_mat(const float at[3])
{
    const UwaTile *t = tile_at((int)floorf(at[0]), (int)floorf(at[2]));
    return !have_grid || !t || t->type == UWAT_SOLID ? -1 : t->floor_mat;
}

/* --- (2026-12-01, step 4.D(b) of work\steps\PLAN-rays-paths.md) "Fade at the edge of hearing" --- */
/* A sound heard only by its way round (or through a door) went silent in one 100 ms probe the moment its walked way
   passed the way finder's reach (acoustics_way_max, 12 tiles): from about -30 dB to nothing. And a rat pacing at
   the reach's edge came and went every probe. Now (uwac_reach_*, for each sound): leaving, its last way (gains and
   place) is kept and faded out over UWAC_REACH_FADE_S, UWAC_REACH_FLOOR_DB down in dB steps, then cut; come back
   from silence it fades in again; and once out, a way round counts as in again only UWAC_REACH_IN tiles inside the
   reach (hysteresis), so pacing at the edge does not flicker. A sound that starts is taken as it is. */
float uwac_way_walked(const float from[3], const float to[3], int doors)
{
    int st, lt;
    float c = -1.0f;
    if (doors && !door_blocks) return -1.0f;
    way_use(doors ? 1 : 0);
    if (way_ends(from, to, &st, &lt) && way_cost[st] < WAY_NONE) c = way_cost[st];
    way_use(0);
    return c;
}
float uwac_way_reach(void) { return way_max; }
static int reach_silent(const float g[3]) { return g[0] < 1e-4f && g[1] < 1e-4f && g[2] < 1e-4f; }
int uwac_reach_wait(const UwaReach *r, int raised, const float g[3], float walked)
{
    return !r->in && raised && !reach_silent(g) && walked >= 0 && walked > way_max - UWAC_REACH_IN;
}
void uwac_reach_probe(UwaReach *r, int fresh, int *raised, float g[3], float at[3], int *keep_y)
{
    int aud = !reach_silent(g);
    if (fresh) {
        memset(r, 0, sizeof *r);
        r->in = aud, r->u = aud ? 1.0f : 0.0f;
    } else if (r->in && !aud && r->raised) {   /* leaving: the last way kept, faded out (uwac_reach_fade) */
        r->in = 0, r->kept = 1;
    } else if (!r->in && aud) {                /* in again: faded in from where the fade is (0 from silence) */
        r->in = 1, r->kept = 0;
    }
    if (r->in) {
        memcpy(r->g, g, sizeof r->g), r->raised = *raised, r->keep_y = *keep_y;
        if (*raised) memcpy(r->at, at, sizeof r->at);
    } else if (r->kept) {
        memcpy(g, r->g, sizeof r->g), *raised = r->raised, *keep_y = r->keep_y;
        memcpy(at, r->at, sizeof r->at);
    } else r->u = 0;
}
float uwac_reach_fade(UwaReach *r, float dt)
{
    float step = dt / UWAC_REACH_FADE_S;
    if (r->in) r->u = r->u + step >= 1.0f ? 1.0f : r->u + step;
    else if (r->kept) {
        r->u -= step;
        if (r->u <= 0) r->u = 0, r->kept = 0;
    }
    return r->u >= 1.0f ? 1.0f : r->u <= 0 ? 0.0f : powf(10.0f, -UWAC_REACH_FLOOR_DB * (1.0f - r->u) / 20.0f);
}
int uwac_reach_fading(const UwaReach *r) { return r->in ? r->u < 1.0f : r->kept; }

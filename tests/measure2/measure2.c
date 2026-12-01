/* measure2.c (2026-11-30, step 1 of work\steps\PLAN-rays-paths.md): the sound test harness, second version.
   The same game code as measure.c (uwacoustic.c, uwacmat.c, uwnear.c, rlog.c compiled from the game's own files,
   and uwsteam.c made into uwsteam_m2.c by make_m2.py with read-only hooks), with:
     - the final mix captured in STEREO (left and right kept apart); float WAVs under out2\<label>\
     - test signals that do not comb: seeded band-limited noise an octave wide round 300 Hz, 2.5 kHz and 12 kHz
       (a footstep's 2 ms attack and 35 ms decay), a 2 ms Hann noise burst (broadband), and the game's stone step
     - energy per band from the output filtered again by the same octave band (not from tones), over the whole
       render and over its first 50 ms (the early part, where an echo can take the direction: Haas)
     - each signal rendered three ways: dry only (echo off), echo only (the sound itself off), both
     - the direction the game hands to Steam Audio's binaural effect (be.direction), as azimuth / elevation in the
       listener's frame, beside the directions expected for the source and for the opening or edge
     - the onset of the first arrival (ms after the sound starts)
   It refuses to run when the game's sources differ from the ones it was built from (make_m2.py puts their hashes
   in uwsteam_m2.c): rebuild with build2.sh.

   Scenes (MEASURE_DIST=d sets each one's size; the default in brackets):
     0 rock, 1 shut, 2 open, 3 clear, 4 corner   measure.c's five, built the same way (the same grid, listener, facing
                  and distances), so their tables still compare: source and listener d tiles apart [5]
     5 lcorner    a 1-tile corridor bending 90 deg; source and listener d tiles from the corner tile [3]
     6 tjunc      the same with a third arm (a T); [3]
     7 plank      a shut plank door between two rooms; listener d metres in front, source d metres behind [2]
     8 winding    a 1-tile way east d, north d, east d (two bends) [3]
     9 offaxis    an open doorway with the source seen through it at 2 in 3 off the door's axis, d tiles out [3]
     10 wide      a 3-tile-wide corridor bending 90 deg, the listener hugging the inner wall d tiles past the inner
                  corner (the walked way's tile middles are far from the edge there) [0.6]
     11 doorside  an open doorway, the source round its side (no line of sight), the listener hugging the wall
                  d tiles beside the doorway [1.5]
     12 plankside the shut plank door, listener 2 m in front, the rat 2 m behind it and d tiles to the side [2]
     13 sweep     (step 4) the same door (MEASURE_DOOR: planks as it comes, or iron), listener 2 m in front, the rat 2 m
                  behind it and d tiles across (d from -2 to 2, + toward +z) [0]; the name carries the door's preset
     14 sweeploop (the review of step 4) the sweep with a corridor over the top joining the two rooms (z 18, x 15-17): a
                  rat beside the door with a long way round as well [0]
     MEASURE2_CPU_DOOR=1 (cpu) the sources walk room A behind the shut door, the listener room B
   Usage: measure2.exe <phonon dir> <scene 0-14> [acoustics.txt dir]
          measure2.exe <phonon dir> geom    where each scene's sound is heard from (uwacoustic.c only, no Steam Audio)
          measure2.exe <phonon dir> cpu N   the CPU scene: N sources walking a corridor, the listener walking too
     MEASURE2_CLEAR=1  the scene's clear twin: the same source, listener and facing with every tile of the scene's
                       box open and no door (the reference "clear at the same distance and direction")
     MEASURE2_OUT=dir  where the WAVs go (none when unset); MEASURE2_WAV_ALL=1: every render's, not only the both-mix
                       of the burst and the step, and the dry and the echo of the burst
     the env switches of measure.c as before (MEASURE_CORNER_OFF, MEASURE_SET_LEVELS, MEASURE_DOOR, ...)
     (step 4) MEASURE2_DOOR_GAP_OFF=1, MEASURE2_DOOR_WAY_OFF=1, MEASURE2_BEND_EACH_OFF=1: those rows Off;
     MEASURE2_DOOR_GAP_LEVEL=0/1/2: Sound under doors level Today / -4 dB / Physics
     MEASURE2_PATHS=1  (cpu) each source's uwac_paths every tick, the ids against the last tick's ("PID ..." line)
   Prints "G ..." (the scene), "PN" / "P ..." (step 2: the paths uwac_paths finds, also in geom), "D ..." (the
   direction handed) and one "E ..." line per signal and way (run2.py reads them). One process a scene: the old harness found a scene change in one process changes the echoes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "uwsteam.h"
#include "uwacoustic.h"
#include "uwacmat.h"
#define RATE 48000
#define NS (RATE / 2)                 /* room for each signal (half a second) */
#define CAPB 400                      /* blocks a render may last at most (as measure.c) */
#define CAP (CAPB * UWST_FRAME)       /* frames of capture */
#define EARLY (RATE / 20)             /* the early window: the first 50 ms */
#define NSCENE 15
#define PI 3.14159265358979
extern int M_ir_null, M_mute_direct, M_mute_paths, M_by_ear_blocks, M_own_blocks, M_paths_used;
extern float M_de[3], M_eq[3], M_share, M_occ, M_trans[3], M_gain[3], M_echo[3];
extern int M_floor;
extern float M_dir[3], M_blend, M_heard[3];
extern int M_dir_n;
extern const int M_SRC_N;                       /* (make_m2.py) the sources this build was made from, and their hashes */
extern const char *const M_SRC_FILE[];
extern const unsigned long long M_SRC_HASH[];
static const float DRY = 0.80f, WET = 0.80f * 0.10f, ECHO = 0.30f;   /* acoustics_direct_level; wet * echo_level; fx_step_echo (stone: 1) */
static const int LAT = 3;     /* the echo's timing: the listener's response for 3 blocks, then a run every 7 (measure.c's "game3") */

/* ---- the game's sources unchanged since the build? (FNV-1a 64 of each file's bytes, as make_m2.py) ---- */
static int sources_current(void)
{
    int ok = 1;
    for (int i = 0; i < M_SRC_N; i++) {
        FILE *f = fopen(M_SRC_FILE[i], "rb");
        unsigned long long h = 14695981039346656037ull;
        int ch;
        if (!f) { printf("stale: cannot read %s\n", M_SRC_FILE[i]); ok = 0; continue; }
        while ((ch = fgetc(f)) != EOF) h = (h ^ (unsigned char)ch) * 1099511628211ull;
        fclose(f);
        if (h != M_SRC_HASH[i]) printf("stale: %s changed since this build (run build2.sh)\n", M_SRC_FILE[i]), ok = 0;
    }
    return ok;
}

/* ---- the scene ---- */
static UwaTile grid[64 * 64];
static float L[3], SRC[3], YAW, EDGE[3];   /* listener, source (before the lift), facing, the opening or edge expected */
static int THROUGH_ROCK;                    /* 1: rock stands on the straight line (the sound can only come round) */
static const char *SN[NSCENE] = {"rock", "shut", "open", "clear", "corner", "lcorner", "tjunc", "plank", "winding", "offaxis", "wide", "doorside", "plankside", "sweep", "sweeploop"};
static const float DDEF[NSCENE] = {5, 5, 5, 5, 5, 3, 3, 2, 3, 3, 0.6f, 1.5f, 2, 0, 0};
static void open_rect(int x0, int z0, int x1, int z1)   /* tiles x0..x1, z0..z1 made open (inclusive) */
{
    for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) grid[z * 64 + x].type = UWAT_OPEN;
}
static void two_rooms(void)   /* measure.c's rooms: A x 10-15, B x 17-22 (z 11-17), x 16 rock but for the door tile (16, 14) */
{
    open_rect(10, 11, 15, 17), open_rect(17, 11, 22, 17), open_rect(16, 14, 16, 14);
}
static void door_at(UwaDoor *door, int *nd, int mat, int shut)   /* the door in tile (16, 14), its plane x = 16.5 */
{
    door->id = 1, door->tx = 16, door->tz = 14, door->heading = 2, door->mat = mat, door->shut = shut, door->bars = 0;
    *nd = 1;
}
/* the scene's tiles, its door, and where the source, the listener and the expected edge are. d: MEASURE_DIST */
static void build(int c, float d, int wall_mat, int door_mat, UwaDoor *door, int *nd)
{
    for (int i = 0; i < 64 * 64; i++) grid[i].type = UWAT_SOLID, grid[i].height = 0, grid[i].wall_mat = (unsigned char)wall_mat, grid[i].floor_mat = 0;
    *nd = 0;
    L[1] = 0.64f, SRC[1] = 0.0f, EDGE[1] = L[1];
    THROUGH_ROCK = c == 0 || c == 4 || c == 5 || c == 6 || c == 8 || c == 10 || c == 11;
    if (c <= 4) {   /* measure.c's five: room A x 10-15, room B x 17-22 (z 11-17); x 16 rock, open for the clear line, a door at z 14 */
        for (int z = 11; z <= 17; z++) for (int x = 10; x <= 22; x++) if (x != 16 || c == 3) grid[z * 64 + x].type = UWAT_OPEN;
        if (c == 4) grid[13 * 64 + 16].type = UWAT_OPEN;   /* the gap one tile off the straight line */
        if (c == 1 || c == 2) {
            grid[14 * 64 + 16].type = UWAT_OPEN;
            door_at(door, nd, door_mat, c == 1);
            door->bars = getenv("MEASURE_BARS") != NULL;
        }
        SRC[0] = 16.0f - d / 2, SRC[2] = 14.5f, L[0] = 16.0f + d / 2, L[2] = 14.5f, YAW = 1.5707963f;   /* facing east (as measure.c: the source behind) */
        /* the opening or edge: the gap's last corner the listener sees (17, 14); the door's middle; else the source */
        if (c == 4) EDGE[0] = 17.0f, EDGE[2] = 14.0f;
        else if (c == 1 || c == 2) EDGE[0] = 16.5f, EDGE[2] = 14.5f;
        else EDGE[0] = SRC[0], EDGE[2] = SRC[2];
        return;
    }
    int n = (int)(d + 0.5f);
    if (c == 5 || c == 6) {   /* L-corner (T-junction: one more arm east): a 1-tile corridor, the corner tile (30, 30) */
        open_rect(30 - n - 1, 30, 30, 30);          /* the west arm, the source's (one tile past it) */
        open_rect(30, 30, 30, 30 + n + 1);          /* the north arm, the listener's */
        if (c == 6) open_rect(30, 30, 30 + n + 1, 30);   /* the T's east arm */
        SRC[0] = 30 - n + 0.5f, SRC[2] = 30.5f, L[0] = 30.5f, L[2] = 30 + n + 0.5f, YAW = (float)PI;   /* facing south, toward the corner */
        EDGE[0] = 30.0f, EDGE[2] = 31.0f;            /* the inner corner's edge (rock tile (29, 31)'s corner) */
    } else if (c == 7 || c == 12 || c == 13 || c == 14) {   /* the shut plank door between two rooms, d metres either side (12-14: the rat d tiles aside too) */
        two_rooms(), door_at(door, nd, door_mat, 1);
        if (c == 14) open_rect(15, 18, 17, 18);   /* (14: a corridor over the top joins the rooms, a long way round the wall) */
        float t = (c == 7 ? d : 2.0f) / 2.4f;       /* metres to tiles (acoustics_tile_m 2.4) */
        SRC[0] = 16.5f - t, SRC[2] = 14.5f + (c >= 12 ? d : 0), L[0] = 16.5f + t, L[2] = 14.5f, YAW = -1.5707963f;   /* facing west, at the door */
        EDGE[0] = 16.5f, EDGE[2] = 14.5f;            /* the door's middle */
    } else if (c == 8) {      /* a long winding way: east n, north n, east n (two bends) */
        open_rect(30 - n - 1, 30, 30, 30), open_rect(30, 30, 30, 30 + n), open_rect(30, 30 + n, 30 + n + 1, 30 + n);
        SRC[0] = 30 - n + 0.5f, SRC[2] = 30.5f, L[0] = 30 + n + 0.5f, L[2] = 30 + n + 0.5f, YAW = -1.5707963f;   /* facing west, up the way */
        EDGE[0] = 31.0f, EDGE[2] = (float)(30 + n);  /* the second bend's inner corner, the last the listener sees */
    } else if (c == 9) {      /* an open doorway seen off-axis: the straight line through the door at 2 in 3 */
        two_rooms(), door_at(door, nd, door_mat, 0);
        SRC[0] = 16.5f - n, SRC[2] = 14.5f - n * 2.0f / 3, L[0] = 16.5f + n, L[2] = 14.5f + n * 2.0f / 3, YAW = -1.5707963f;
        EDGE[0] = 16.5f, EDGE[2] = 14.5f;            /* the doorway's middle */
    } else if (c == 10) {     /* a 3-wide corridor bending 90 deg: west arm z 30-32, north arm x 30-32; inner corner (30, 33) */
        open_rect(22, 30, 32, 32), open_rect(30, 30, 32, 40);
        SRC[0] = 26.5f, SRC[2] = 31.5f, L[0] = 30.15f, L[2] = 33.0f + d, YAW = (float)PI;   /* hugging the inner (west) wall, facing south */
        EDGE[0] = 30.0f, EDGE[2] = 33.0f;            /* the inner corner (rock tile (29, 33)'s corner) */
    } else {                  /* 11: an open doorway, the source in room A to its north, the listener in room B hugging the wall */
        two_rooms(), door_at(door, nd, door_mat, 0);
        SRC[0] = 13.5f, SRC[2] = 16.5f, L[0] = 17.2f, L[2] = 14.5f + d, YAW = (float)PI;   /* facing south, along the wall */
        EDGE[0] = 17.0f, EDGE[2] = 15.0f;            /* the doorway's corner on the listener's side (rock tile (16, 15)'s) */
    }
}
/* the clear twin: every tile in the box round the scene's open tiles made open, no door */
static void clear_twin(int *nd)
{
    int x0 = 64, z0 = 64, x1 = -1, z1 = -1;
    for (int z = 0; z < 64; z++) for (int x = 0; x < 64; x++) if (grid[z * 64 + x].type == UWAT_OPEN) {
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (z < z0) z0 = z;
        if (z > z1) z1 = z;
    }
    open_rect(x0, z0, x1, z1);
    *nd = 0, THROUGH_ROCK = 0;
}

/* ---- the direction: a point's azimuth and elevation in the listener's frame (the game's own sums, uwsteam.c
   block(): x right, y up, -z ahead; ours yaw 0 looks north, +z). Azimuth 0 ahead, + to the right, +-180 behind ---- */
static void az_el(float x, float y, float z, float *az, float *el)
{
    *az = (float)(atan2(x, -z) * 180 / PI), *el = (float)(asin(y > 1 ? 1 : y < -1 ? -1 : y) * 180 / PI);
}
static void dir_of(const float p[3], float *az, float *el)
{
    float d[3] = {p[0] - L[0], p[1] - L[1], p[2] - L[2]}, l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    float ax = sinf(YAW), azv = cosf(YAW);
    if (l < 1e-6f) { *az = *el = 0; return; }
    az_el((d[0] * azv - d[2] * ax) / l, d[1] / l, -(d[0] * ax + d[2] * azv) / l, az, el);
}

/* ---- the signals ---- */
static short sig[5][NS];
static int sig_n[5];
static const char *SGN[5] = {"b300", "b2k5", "b12k", "burst", "step"};
static const double FC[3] = {300, 2500, 12000};   /* the octave bands' middles: fc / sqrt 2 .. fc * sqrt 2 */
typedef struct { double b0, b1, b2, a1, a2, x1, x2, y1, y2; } Biquad;
static void bq_make(Biquad *q, int hp, double f)   /* RBJ cookbook, Q 0.7071 */
{
    double w = 2 * PI * f / RATE, c = cos(w), al = sin(w) / (2 * 0.70710678), a0 = 1 + al;
    q->b0 = (hp ? (1 + c) / 2 : (1 - c) / 2) / a0, q->b1 = (hp ? -(1 + c) : 1 - c) / a0, q->b2 = q->b0;
    q->a1 = -2 * c / a0, q->a2 = (1 - al) / a0, q->x1 = q->x2 = q->y1 = q->y2 = 0;
}
static double bq_run(Biquad *q, double x)
{
    double y = q->b0 * x + q->b1 * q->x1 + q->b2 * q->x2 - q->a1 * q->y1 - q->a2 * q->y2;
    q->x2 = q->x1, q->x1 = x, q->y2 = q->y1, q->y1 = y;
    return y;
}
/* an octave band-pass: two high-passes at fc / sqrt 2 and two low-passes at fc * sqrt 2 (4th order each side) */
typedef struct { Biquad q[4]; } Band;
static void band_make(Band *b, int k)
{
    bq_make(&b->q[0], 1, FC[k] / sqrt(2.0)), bq_make(&b->q[1], 1, FC[k] / sqrt(2.0));
    bq_make(&b->q[2], 0, FC[k] * sqrt(2.0)), bq_make(&b->q[3], 0, FC[k] * sqrt(2.0));
}
static double band_run(Band *b, double x) { for (int i = 0; i < 4; i++) x = bq_run(&b->q[i], x); return x; }
static unsigned rng = 1;
static double frand(void) { rng ^= rng << 13, rng ^= rng >> 17, rng ^= rng << 5; return (rng & 0xFFFFFF) / (double)0x800000 - 1.0; }   /* -1..1 */
static void make_signals(void)
{
    static double tmp[NS + 4800];
    for (int k = 0; k < 3; k++) {   /* band noise, 125 ms, a step's envelope (2 ms attack, 35 ms decay), seeded */
        Band b;
        int n = RATE / 8, pre = 4800;   /* (100 ms of noise first, for the filter to settle) */
        double rms = 0;
        rng = 0x9E3779B9u + (unsigned)k * 7919u;
        band_make(&b, k);
        for (int i = 0; i < pre + n; i++) tmp[i] = band_run(&b, frand());
        for (int i = 0; i < n; i++) rms += tmp[pre + i] * tmp[pre + i];
        rms = sqrt(rms / n);
        for (int i = 0; i < n; i++) {
            double t = (double)i / RATE, env = (t < 0.002 ? t / 0.002 : exp(-(t - 0.002) / 0.035)), v = 6000.0 * env * tmp[pre + i] / rms;
            sig[k][i] = (short)(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
        }
        sig_n[k] = n;
    }
    {   /* the burst: 2 ms of white noise under a Hann window, seeded, its peak at 20000 */
        int n = RATE / 500;
        double pk = 0;
        rng = 0x2545F491u;
        for (int i = 0; i < n; i++) tmp[i] = frand() * 0.5 * (1 - cos(2 * PI * (i + 0.5) / n));
        for (int i = 0; i < n; i++) if (fabs(tmp[i]) > pk) pk = fabs(tmp[i]);
        const char *ld = getenv("MEASURE2_BURST_LEAD"), *tl = getenv("MEASURE2_BURST_TAIL");   /* (ms of silence before and after it) */
        int lead = ld ? atoi(ld) * RATE / 1000 : 0, tail = tl ? atoi(tl) * RATE / 1000 : RATE / 5;
        for (int i = 0; i < n; i++) sig[3][lead + i] = (short)(20000.0 * tmp[i] / pk);
        /* (200 ms of silence after it as it comes: a sound of two blocks or less gets no echo at all in uwsteam.c
           (measured 2026-11-30: the burst with 10 ms after it rang -450 dB; with 200 ms after it, as a step does) */
        sig_n[3] = lead + n + tail;
    }
}
static int load_wav(const char *path, short *out, int max)   /* a mono 16-bit wav (44-byte header), resampled to RATE (measure.c's) */
{
    FILE *f = fopen(path, "rb");
    unsigned char h[44];
    if (!f || fread(h, 1, 44, f) != 44) { if (f) fclose(f); return 0; }
    int rate = h[24] | h[25] << 8 | h[26] << 16 | h[27] << 24;
    static short raw[RATE * 2];
    int n = (int)fread(raw, 2, RATE * 2, f), m = 0;
    fclose(f);
    for (; m < max; m++) {
        double at = (double)m * rate / RATE;
        int a = (int)at;
        if (a + 1 >= n) break;
        out[m] = (short)(raw[a] + (raw[a + 1] - raw[a]) * (at - a));
    }
    return m;
}

/* ---- one render: a sound played through the game's code, the stereo mix captured ---- */
static float cap[CAP * 2];
static int cap_n;
static float our_g[3], wp[3], wp_raw[3], DLY;   /* (DLY: step 5's delay, seconds, as ac_path hands it) */
static int raised;
/* (2026-11-30 night, step 3) the row "Corner sound from the opening": MEASURE2_CORNER_MODE 0 Off, 1 Tile middle, 2 Edge
   (as it comes); MEASURE_CORNER_OFF=1 is 0 */
static int corner_mode(void)
{
    const char *e = getenv("MEASURE2_CORNER_MODE");
    if (getenv("MEASURE_CORNER_OFF")) return 0;
    return e && *e ? atoi(e) : 2;
}
/* (step 4) the rows Sound under doors (MEASURE2_DOOR_GAP_OFF=1: Off; MEASURE2_DOOR_GAP_LEVEL 0 Today, 1 -4 dB,
   2 Physics) and Ways through doors (MEASURE2_DOOR_WAY_OFF=1), On as they come; Each bend counts Off as it comes
   (since the review of step 4, until the user's ear test), MEASURE2_BEND_EACH_ON=1 On (MEASURE2_BEND_EACH_OFF=1 is
   still read: Off). With Rays (MEASURE_SET_LEVELS unset), as ac_path where they are shown. off_unset: 1 unless the
   _OFF variable is set to something other than 0 */
static int off_unset(const char *k) { const char *e = getenv(k); return !(e && *e && *e != '0'); }
static int bend_each_on(void) { const char *e = getenv("MEASURE2_BEND_EACH_ON"); return e && *e == '1' && off_unset("MEASURE2_BEND_EACH_OFF"); }
static void place(const float pos[3], const float w[3], int keep_y)   /* ac_place: toward w at the source's own distance */
{
    float dx = w[0] - L[0], dy = keep_y ? w[1] - L[1] : 0, dz = w[2] - L[2], s[3] = {pos[0] - L[0], pos[1] - L[1], pos[2] - L[2]};
    float dl = sqrtf(dx * dx + dy * dy + dz * dz), sl = sqrtf(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]);
    memcpy(wp_raw, w, sizeof wp_raw);
    if (dl < 1e-3f) memcpy(wp, pos, sizeof wp);   /* (ac_place leaves the place as it was) */
    else wp[0] = L[0] + dx / dl * sl, wp[1] = L[1] + dy / dl * sl, wp[2] = L[2] + dz / dl * sl;
}
/* uwaudio.c ac_path (AC.detour 1, AC.occl 1.0) as far as the gains and the place go: uwac_round_from 1 raised and
   placed (the door's way asked too), 2 raised with no place (as it was), 0 not raised (the door asked); *g, *w; the
   flag passed to uwst_direct */
static double qpc_ms(void);
static double prof_round, prof_door;   /* (MEASURE2_PROF: the CPU ticks' time in the two calls) */
static int ac_path_m(const float pos[3], const float lis[3], float g[3], float w[3], int *keep_y)
{
    /* (the switches read once, as the game reads its settings once: getenv scans the environment every call) */
    static int got, deep, gap, way, lvl, cmode;
    if (!got) {
        const char *gl = getenv("MEASURE2_DOOR_GAP_LEVEL");
        deep = !getenv("MEASURE_SET_LEVELS"), gap = off_unset("MEASURE2_DOOR_GAP_OFF"), way = off_unset("MEASURE2_DOOR_WAY_OFF");
        lvl = gl && *gl ? atoi(gl) : 0, cmode = corner_mode() >= 2 ? 2 : 1, got = 1;
    }
    double p0 = qpc_ms();
    int rr = uwac_round_from(pos, lis, g, w, cmode), dh;
    double p1 = qpc_ms();
    prof_round += p1 - p0;
    *keep_y = 0;
    if (rr == 1) {
        float dp[3];
        dh = deep ? uwac_door_hear(pos, lis, g, dp, gap, lvl, way, 1) : 0;
        prof_door += qpc_ms() - p1;
        if (!dh) return 1;
        memcpy(w, dp, sizeof dp), *keep_y = dh == UWAC_HEAR_SLOT;
        return UWST_DOOR;
    }
    dh = deep && !rr ? uwac_door_hear(pos, lis, g, w, gap, lvl, way, 0) : 0;
    prof_door += qpc_ms() - p1;
    if (!dh) return 0;
    *keep_y = dh == UWAC_HEAR_SLOT;
    return UWST_DOOR;
}
static void our_path(const float pos[3])
{
    float g[3], w[3];
    int keep_y;
    uwac_bend_each(!getenv("MEASURE_SET_LEVELS") && bend_each_on());
    uwac_soft_edge(getenv("MEASURE_SET_LEVELS") || off_unset("MEASURE2_SOFT_EDGE_OFF"));   /* (step 4.D(a), as ac_path) */
    {   /* (2026-12-01) MEASURE2_HEAR_CURVE=2: Distance fall at Physics, its level by the way made exact (as ac_path) */
        const char *hc = getenv("MEASURE2_HEAR_CURVE");
        int phys = hc && *hc == '2', deep2 = !getenv("MEASURE_SET_LEVELS");
        uwac_way_exact(deep2 && (off_unset("MEASURE2_PATH_DELAY_OFF") || phys));   /* (step 5, as ac_path) */
        uwac_level_exact(deep2 && phys);
    }
    raised = ac_path_m(pos, L, g, w, &keep_y);
    DLY = raised && !getenv("MEASURE_SET_LEVELS") && off_unset("MEASURE2_PATH_DELAY_OFF") ? uwac_heard_extra_m() / 343.0f : 0;   /* (step 5, as ac_path) */
    if (raised) place(pos, w, keep_y);
    else memcpy(wp, pos, sizeof wp), memcpy(wp_raw, pos, sizeof wp_raw);   /* (g as uwac_round_from left it, as ac_path) */
    memcpy(our_g, g, sizeof our_g);
}
/* lat < 0: the source's own response from the start; lat >= 1000: never a run; else by_ear for lat blocks, then a
   run every 7 blocks (measure.c's hear, with the capture) */
static int hear_nosim;   /* (2026-12-01) MEASURE2_NOSIM: the measured renders without a simulation (live: a new sound's
                            first blocks before the worker's run); set after the level's warm-up */
static void hear(int s, float dry, float wet, int lat)
{
    float pos[3] = {SRC[0], SRC[1], SRC[2]}, blk[UWST_FRAME * 2];
    if (hear_nosim) lat = 1000;   /* (never a run while it sounds) */
    uwac_lift(pos);
    our_path(pos);
    uwst_direct_level(dry);
    uwst_listener(L[0], L[1], L[2], YAW);
    int tick_late = hear_nosim && getenv("MEASURE2_TICK_LATE") && *getenv("MEASURE2_TICK_LATE") == '1';
    if (tick_late) uwst_direct_thread(1), uwst_direct_tick();   /* (the game's order: a tick just before the sound) */
    int v = uwst_begin(pos[0], pos[1], pos[2], sig[s], sig_n[s], RATE, 1.0f);
    if (v < 0) { printf("no voice\n"); exit(1); }
    uwst_echo(v, ECHO), uwst_direct(v, wp, our_g, raised), uwst_delay(v, DLY);
    M_by_ear_blocks = M_own_blocks = M_paths_used = 0, M_share = 0, memset(M_eq, 0, sizeof M_eq), M_dir_n = 0;
    if (lat < 0) uwst_simulate();
    cap_n = 0;
    for (int b = 0; b < CAPB; b++) {
        if (lat >= 0 && lat < 1000 && b >= lat && (b - lat) % 7 == 0) uwst_simulate();
        int busy = uwst_mix_float(blk, UWST_FRAME, wet, 1);
        if (tick_late) uwst_direct_tick();   /* (then a tick after each block) */
        memcpy(cap + 2 * cap_n, blk, sizeof blk), cap_n += UWST_FRAME;
        if (!busy && b > 4) break;
    }
    uwst_direct_level(DRY);
}
/* a render's energy: [band 0-2, 3 broadband][left, right], whole and the first 50 ms; the onset */
typedef struct { double e[4][2], early[4][2]; double onset_ms; } Energy;
static void measure_cap(Energy *o)
{
    for (int k = 0; k < 3; k++) {
        Band b[2];
        band_make(&b[0], k), band_make(&b[1], k);
        o->e[k][0] = o->e[k][1] = o->early[k][0] = o->early[k][1] = 0;
        for (int i = 0; i < cap_n; i++)
            for (int c = 0; c < 2; c++) {
                double y = band_run(&b[c], cap[2 * i + c]);
                o->e[k][c] += y * y;
                if (i < EARLY) o->early[k][c] += y * y;
            }
    }
    o->e[3][0] = o->e[3][1] = o->early[3][0] = o->early[3][1] = 0;
    for (int i = 0; i < cap_n; i++)
        for (int c = 0; c < 2; c++) {
            double y = (double)cap[2 * i + c] * cap[2 * i + c];
            o->e[3][c] += y;
            if (i < EARLY) o->early[3][c] += y;
        }
    /* the onset: the first sample where the 1 ms RMS of left + right reaches -20 dB of its peak (05-perception-tests.md) */
    {
        const int W = RATE / 1000;
        static double env[CAP];
        double run = 0, pk = 0;
        int n = 0;
        for (int i = 0; i < cap_n; i++) {
            run += (double)cap[2 * i] * cap[2 * i] + (double)cap[2 * i + 1] * cap[2 * i + 1];
            if (i >= W) run -= (double)cap[2 * (i - W)] * cap[2 * (i - W)] + (double)cap[2 * (i - W) + 1] * cap[2 * (i - W) + 1];
            env[n++] = run < 0 ? 0 : run;
            if (run > pk) pk = run;
        }
        o->onset_ms = -1;
        for (int i = 0; i < n && pk > 0; i++) if (env[i] >= pk * 0.01) { o->onset_ms = (i - W / 2) * 1000.0 / RATE; break; }   /* (energy 1 / 100: -20 dB; the window's middle) */
    }
}
static void wav_write(const char *path)   /* the capture as a 32-bit float stereo WAV */
{
    FILE *f = fopen(path, "wb");
    if (!f) { printf("cannot write %s\n", path); return; }
    unsigned data = (unsigned)cap_n * 8, v;
    unsigned short u;
    fwrite("RIFF", 1, 4, f), v = 36 + data, fwrite(&v, 4, 1, f), fwrite("WAVEfmt ", 1, 8, f);
    v = 16, fwrite(&v, 4, 1, f), u = 3, fwrite(&u, 2, 1, f), u = 2, fwrite(&u, 2, 1, f);   /* IEEE float, 2 channels */
    v = RATE, fwrite(&v, 4, 1, f), v = RATE * 8, fwrite(&v, 4, 1, f), u = 8, fwrite(&u, 2, 1, f), u = 32, fwrite(&u, 2, 1, f);
    fwrite("data", 1, 4, f), fwrite(&data, 4, 1, f), fwrite(cap, 8, (size_t)cap_n, f);
    fclose(f);
}

static void level(int wall_mat, int door_mat, int c, float d, int twin)
{
    UwaDoor door; int nd;
    memset(&door, 0, sizeof door);
    build(c, d, wall_mat, door_mat, &door, &nd);
    if (twin) clear_twin(&nd);
    if (twin && getenv("MEASURE2_EDGE_TWIN") && *getenv("MEASURE2_EDGE_TWIN") == '1') {
        /* (2026-12-01, rule 14's fair twin, MCP) the clear source moved onto the corner's EDGE's bearing from the
           listener, at its own horizontal distance: a sound round a corner should seem to come from the edge, so its
           IACC is held to a plain-sight sound from there; the squares between opened (the box may not reach it) */
        float dx = SRC[0] - L[0], dz = SRC[2] - L[2], ex = EDGE[0] - L[0], ez = EDGE[2] - L[2];
        float r = sqrtf(dx * dx + dz * dz), e = sqrtf(ex * ex + ez * ez);
        if (e > 1e-3f) {
            SRC[0] = L[0] + ex / e * r, SRC[2] = L[2] + ez / e * r;
            int x0 = (int)floorf(SRC[0] < L[0] ? SRC[0] : L[0]) - 1, x1 = (int)floorf(SRC[0] > L[0] ? SRC[0] : L[0]) + 1;
            int z0 = (int)floorf(SRC[2] < L[2] ? SRC[2] : L[2]) - 1, z1 = (int)floorf(SRC[2] > L[2] ? SRC[2] : L[2]) + 1;
            open_rect(x0 < 1 ? 1 : x0, z0 < 1 ? 1 : z0, x1 > 62 ? 62 : x1, z1 > 62 ? 62 : z1);
            uwac_grid(grid, 0, 2.4f), uwac_doors(&door, nd);
        }
    }
    uwac_grid(grid, 0, 2.4f), uwac_doors(&door, nd);
    uwst_level(grid, 0, &door, nd, 2.4f);
    for (int w = 0; w < 300; w++) { uwst_simulate(); if (w > 5 && !uwst_pathing_busy() && uwst_pathing_probes() > 0) break; Sleep(50); }
    uwst_listener(L[0], L[1], L[2], YAW), uwst_simulate();   /* the listener's own response ready (by_ear) */
    hear(4, DRY, WET, -1), hear(4, DRY, WET, LAT);              /* (warm-up, as measure.c) */
    hear_nosim = getenv("MEASURE2_NOSIM") && *getenv("MEASURE2_NOSIM") == '1';
}

/* the scene line: where everything is, and the directions expected */
static void print_scene(const char *name, int c, int twin, float d)
{
    float pos[3] = {SRC[0], SRC[1], SRC[2]}, saz, sel, eaz, eel;
    uwac_lift(pos);
    float dx = pos[0] - L[0], dy = pos[1] - L[1], dz = pos[2] - L[2];
    dir_of(pos, &saz, &sel), dir_of(EDGE, &eaz, &eel);
    printf("G %s scene %d twin %d d %g rock %d src %.3f %.3f %.3f lis %.3f %.3f %.3f yaw %.4f edge %.3f %.3f %.3f straight %.4f az_src %.2f el_src %.2f az_edge %.2f el_edge %.2f\n",
           name, c, twin, d, THROUGH_ROCK, pos[0], pos[1], pos[2], L[0], L[1], L[2], YAW, EDGE[0], EDGE[1], EDGE[2], sqrtf(dx * dx + dy * dy + dz * dz), saz, sel, eaz, eel);
    if (!twin && (c == 1 || c == 7 || c == 12 || c == 13 || c == 14)) {
        /* (step 4) the shut door's slot as the scene's geometry gives it, worked out here, not by the game: the door's
           plane x = 16.5, its opening z 14.25 to 14.75, the floor at 0; the slot's point nearest the straight line from
           the source to the listener (where that line crosses the plane, kept inside the opening) */
        float sl[3], az, el, f = fabsf(L[0] - pos[0]) > 1e-6f ? (16.5f - pos[0]) / (L[0] - pos[0]) : 0.5f;
        float z = pos[2] + (L[2] - pos[2]) * f;
        sl[0] = 16.5f, sl[1] = 0.0f, sl[2] = z < 14.25f ? 14.25f : z > 14.75f ? 14.75f : z;
        dir_of(sl, &az, &el);
        printf("S %s slot %.3f %.3f %.3f az %.2f el %.2f\n", name, sl[0], sl[1], sl[2], az, el);
    }
}

/* (step 2 of the plan) the paths our rays find, uwac_paths: one "P" line each, its arrival's azimuth and elevation in
   the listener's frame beside its type, id, length (tiles), gains and bends. pos: the source as heard (lifted) */
static void print_paths(const char *name, const float pos[3])
{
    UwaPath p[8];
    int n = uwac_paths(pos, L, p, 8);
    printf("PN %s %d\n", name, n);
    for (int i = 0; i < n; i++) {
        float az, el;
        dir_of(p[i].arrive, &az, &el);
        printf("P %s %d type %d id %08x arrive %.3f %.3f %.3f az %.2f el %.2f length %.4f gain %.6f %.6f %.6f edges %d\n", name, i, p[i].type, p[i].id,
               p[i].arrive[0], p[i].arrive[1], p[i].arrive[2], az, el, p[i].length, p[i].gain[0], p[i].gain[1], p[i].gain[2], p[i].edges);
    }
}

/* geom: each scene's way round worked out by uwacoustic.c alone (no Steam Audio): raised or not, our gains, the
   waypoint, and the direction ac_place hands on (toward the waypoint), against the source's and the edge's */
static int geom(int rock, int wood)
{
    for (int c = 0; c < NSCENE; c++) {
        static const float DS[NSCENE][3] = {{3, 7}, {3, 7}, {3, 7}, {3, 7}, {3, 7}, {3, 5}, {3, 5}, {2}, {3, 5}, {3, 5}, {0.6f, 1.5f}, {1.5f, 2.5f}, {2}, {0.5f, 0.75f}, {0}};
        for (int k = 0; c >= 13 ? k < 17 : k < 3 && DS[c][k] > 0; k++) {   /* (the sweep: 0 to 2 squares across, a quarter apart) */
            UwaDoor door; int nd;
            float pos[3], haz, hel;
            char name[64];
            memset(&door, 0, sizeof door);
            float dd = c >= 13 ? 0.25f * (float)(k - 8) : DS[c][k];
            build(c, dd, rock, wood, &door, &nd);
            uwac_grid(grid, 0, 2.4f), uwac_doors(&door, nd);
            memcpy(pos, SRC, sizeof pos), uwac_lift(pos);
            our_path(pos);
            snprintf(name, sizeof name, "%s_%g", SN[c], dd);
            print_scene(name, c, 0, dd);
            dir_of(wp, &haz, &hel);
            printf("W %s raised %d ours %.4f %.4f %.4f waypoint %.3f %.3f %.3f heard %.3f %.3f %.3f az_heard %.2f el_heard %.2f\n",
                   name, raised, our_g[0], our_g[1], our_g[2], wp_raw[0], wp_raw[1], wp_raw[2], wp[0], wp[1], wp[2], haz, hel);
            print_paths(name, pos);
        }
    }
    return 0;
}

/* cpu: n sources walking up and down the 3-wide corridor's west arm and the listener walking up and down its north
   arm, both at 2 m/s (0.83 tiles a second), with uwaudio.c's work for each source on every 100 ms tick (ac_path:
   uwac_path_round, and uwac_waypoint when it raised). The time of each tick, and of uwac_path_round alone, by
   QueryPerformanceCounter. With UWPORT_TAUT_LOG=1 each worked-out taut way (a miss of the taut cache) is a "taut:"
   line on stderr; a "tick N" line on stderr before each tick lets run2.py count them a tick. */
static double qpc_ms(void) { LARGE_INTEGER c, f; QueryPerformanceCounter(&c), QueryPerformanceFrequency(&f); return (double)c.QuadPart * 1000.0 / (double)f.QuadPart; }
static int cpu(int rock, int wood, int n)
{
    UwaDoor door; int nd;
    const float speed = 2.0f / 2.4f * 0.1f;   /* tiles a tick */
    const int ticks = 150;                    /* 15 s */
    float sx[64], sz[64], sdir[64];
    double worst = 0, sum = 0, worst_round = 0, sum_round = 0;
    int raised_n = 0;
    /* (the review of step 4) MEASURE2_CPU_DOOR=1: the sources walk up and down room A behind the shut door (16, 14)
       (the plank door as it comes), across it, and the listener walks up and down room B in front of it: the door's way
       and the slot are worked out for them on every tick (uwac_door_hear) */
    int by_door = getenv("MEASURE2_CPU_DOOR") && *getenv("MEASURE2_CPU_DOOR") == '1';
    memset(&door, 0, sizeof door);
    if (by_door) build(13, 0.0f, rock, wood, &door, &nd);
    else build(10, 1.0f, rock, wood, &door, &nd), open_rect(30, 30, 32, 44);   /* (the north arm longer, for the listener's walk) */
    uwac_grid(grid, 0, 2.4f), uwac_doors(&door, nd);
    if (n > 64) n = 64;
    /* (all within the way finder's reach of 10 tiles, so every source is worked out round the corner) */
    for (int i = 0; i < n; i++) sx[i] = 25.0f + 0.5f * (float)(i * 7 % 9), sz[i] = 30.5f + (float)(i % 3), sdir[i] = i & 1 ? 1.0f : -1.0f;
    if (by_door) for (int i = 0; i < n; i++) sx[i] = 15.7f - 0.3f * (float)(i % 4), sz[i] = 11.5f + 0.37f * (float)(i * 5 % 16);   /* (walking along z, in room A) */
    float lz = by_door ? 12.0f : 33.6f, ldir = 1.0f, lx = by_door ? 17.4f : 31.5f, zlo = by_door ? 11.5f : 33.6f, zhi = by_door ? 17.4f : 38.0f;
    /* MEASURE2_PATHS=1 (step 2; not timed apart, so run it on its own): each source's uwac_paths every tick against its
       last tick's. A tick whose ways keep their types and bends ("the same topology") should keep their ids too */
    int paths_on = getenv("MEASURE2_PATHS") && *getenv("MEASURE2_PATHS") == '1';
    static unsigned last_sig[64], last_id[64][8];
    static int last_n[64];
    int compared = 0, topo_changes = 0, id_changes = 0, id_paths = 0;
    printf("CPU sources %d ticks %d\n", n, ticks);
    uwac_bend_each(!getenv("MEASURE_SET_LEVELS") && bend_each_on());   /* (step 4, as ac_path) */
    uwac_soft_edge(getenv("MEASURE_SET_LEVELS") || off_unset("MEASURE2_SOFT_EDGE_OFF"));
    uwac_way_exact(!getenv("MEASURE_SET_LEVELS") && off_unset("MEASURE2_PATH_DELAY_OFF"));   /* (step 5: its cost counted) */
    for (int t = 0; t < ticks; t++) {
        float lis[3] = {lx, 0.64f, lz};
        double t0 = qpc_ms(), tr = 0;
        fprintf(stderr, "tick %d\n", t);
        memcpy(L, lis, sizeof L);
        for (int i = 0; i < n; i++) {
            float p[3] = {sx[i], 0, sz[i]}, g[3], w[3];
            uwac_lift(p);
            double r0 = qpc_ms();
            int ky, up = ac_path_m(p, lis, g, w, &ky);   /* (ac_path's calls: the way round, and the door's) */
            tr += qpc_ms() - r0;
            if (up) raised_n++;
            if (paths_on) {
                UwaPath pp[8];
                int np = uwac_paths(p, lis, pp, 8);
                unsigned sig = 2166136261u;   /* the topology: the ways' types and bends */
                for (int k = 0; k < np; k++) sig = ((sig ^ (unsigned)pp[k].type) * 16777619u ^ (unsigned)pp[k].edges) * 16777619u;
                sig ^= (unsigned)np;
                if (t > 0) {
                    compared++;
                    if (sig != last_sig[i] || np != last_n[i]) topo_changes++;
                    else for (int k = 0; k < np; k++) {
                        id_paths++;
                        if (pp[k].id != last_id[i][k]) {
                            id_changes++;
                            fprintf(stderr, "id change: tick %d source %d way %d type %d %08x -> %08x at (%.3f %.3f) arrive (%.3f %.3f)\n", t, i, k, pp[k].type,
                                    last_id[i][k], pp[k].id, p[0], p[2], pp[k].arrive[0], pp[k].arrive[2]);
                        }
                    }
                }
                last_sig[i] = sig, last_n[i] = np;
                for (int k = 0; k < np; k++) last_id[i][k] = pp[k].id;
            }
            if (by_door) {   /* (across the door, room A's z 11.5 to 17.4) */
                sz[i] += sdir[i] * speed;
                if (sz[i] > 17.4f || sz[i] < 11.5f) sdir[i] = -sdir[i];
            } else {
                sx[i] += sdir[i] * speed;
                if (sx[i] > 29.5f || sx[i] < 25.0f) sdir[i] = -sdir[i];
            }
        }
        double ms = qpc_ms() - t0;
        lz += ldir * speed;
        if (lz > zhi || lz < zlo) ldir = -ldir;
        printf("T %d ms %.4f round_ms %.4f\n", t, ms, tr);
        if (getenv("MEASURE2_PROF")) {   /* (and, untimed in the tick, what the 33 rays and the way round cost alone) */
            double a0 = qpc_ms(), a1, a2;
            for (int i = 0; i < n; i++) { float p[3] = {sx[i], 0, sz[i]}, g[3]; uwac_lift(p); uwac_path(p, lis, g); }
            a1 = qpc_ms();
            for (int i = 0; i < n; i++) { float p[3] = {sx[i], 0, sz[i]}, g[3]; uwac_lift(p); uwac_path_round(p, lis, g); }
            a2 = qpc_ms();
            fprintf(stderr, "PROF %d round_from %.4f door_hear %.4f path %.4f path_round %.4f\n", t, prof_round, prof_door, a1 - a0, a2 - a1);
        }
        prof_round = prof_door = 0;
        sum += ms, sum_round += tr;
        if (ms > worst) worst = ms;
        if (tr > worst_round) worst_round = tr;
    }
    printf("CPU sources %d mean_ms %.4f worst_ms %.4f mean_round_ms %.4f worst_round_ms %.4f raised %d\n", n, sum / ticks, worst, sum_round / ticks, worst_round, raised_n);
    if (paths_on) printf("PID sources %d compared %d topo_changes %d same_topo_paths %d id_changes %d\n", n, compared, topo_changes, id_paths, id_changes);
    return 0;
}

/* (2026-12-01, step 4.D(b)) "reach": an L-corridor, the west arm long (x 10-30, z 30), the listener 3 tiles up the
   north arm (30.5, 33.5): the walked way 3 + k tiles for the rat k tiles west of the corner, so with the harness's
   reach of 10 it leaves between tiles x 23 and 22, and with the row on is back only from tile 24. The rat walks
   west from x 27.5 to 20.5 (2 m/s), paces across the edge (x 22.9 +- 0.4, a 1.2 s period, 6 s), then walks back.
   Each 100 ms probe as uwaudio.c ac_path (ac_path_m, then uwac_reach_wait / _probe), each 10 ms frame the fade (as
   ac_step). MEASURE2_REACH_FADE_OFF=1: the row Off (as before). Prints a "Q" line a frame (tick, x, in, mid-band
   level in dB, -200 silent) and a "REACH" summary: how often the sound went silent and came back (in the pacing and
   in all), the largest step in level between two frames while heard (the fade's last cut from its floor apart) */
static int reach_test(int rock, int wood)
{
    UwaDoor door; int nd = 0;
    memset(&door, 0, sizeof door);
    for (int i = 0; i < 64 * 64; i++) grid[i].type = UWAT_SOLID, grid[i].height = 0, grid[i].wall_mat = (unsigned char)rock, grid[i].floor_mat = 0;
    (void)wood;
    open_rect(10, 30, 30, 30), open_rect(30, 30, 30, 36);
    uwac_grid(grid, 0, 2.4f), uwac_doors(&door, nd);
    int on = off_unset("MEASURE2_REACH_FADE_OFF"), fresh = 1, was_aud = -1, gone = 0, back = 0, gone_pace = 0, back_pace = 0, ticks = 0;
    float lis[3] = {30.5f, 0.64f, 33.5f}, x = 27.5f, worst = 0, last_db = -200, start_db = -200;
    const float speed = 2.0f / 2.4f * 0.1f;
    UwaReach r;
    memset(&r, 0, sizeof r);
    uwac_bend_each(0);
    memcpy(L, lis, sizeof L);
    for (int phase = 0; phase < 3; phase++) {
        int n = phase == 1 ? 60 : (int)((27.5f - 20.5f) / speed + 0.5f);
        for (int t = 0; t < n; t++, ticks++) {
            if (phase == 0) x = 27.5f - speed * (float)t;
            else if (phase == 1) x = 22.9f + 0.4f * sinf(2.0f * 3.14159265f * (float)t / 12.0f);
            else x = 20.5f + speed * (float)t;
            float pos[3] = {x, 0, 30.5f}, g[3], w[3], at[3];
            int ky = 0;
            uwac_lift(pos);
            int rz = ac_path_m(pos, lis, g, w, &ky);
            memcpy(at, w, sizeof at);
            if (on) {
                if (!fresh && rz && uwac_reach_wait(&r, rz, g, uwac_way_walked(pos, lis, 0))) {
                    float al[3];
                    uwac_path(pos, lis, al);
                    if (al[0] < 1e-4f && al[1] < 1e-4f && al[2] < 1e-4f) memcpy(g, al, sizeof al), rz = 0, ky = 0;
                }
                uwac_reach_probe(&r, fresh, &rz, g, at, &ky);
            }
            fresh = 0;
            for (int f = 0; f < 10; f++) {
                float m = on ? uwac_reach_fade(&r, 0.01f) : 1.0f, v = g[1] * m;
                float dbv = v > 1e-10f ? 20.0f * log10f(v) : -200.0f;
                int aud = dbv > -80.0f;   /* (silent as uwac_reach and uwsteam.c take it: every band under 1e-4) */
                printf("Q %d %.3f %d %.2f\n", ticks, x, on ? r.in : aud, dbv);
                if (was_aud >= 0 && aud != was_aud) {
                    if (aud) back++, back_pace += phase == 1;
                    else gone++, gone_pace += phase == 1;
                }
                if (aud && !(was_aud == 1)) start_db = dbv;
                if (aud && was_aud == 1 && fabsf(dbv - last_db) > worst) worst = fabsf(dbv - last_db);
                if (!aud && was_aud == 1 && on && last_db > start_db - UWAC_REACH_FLOOR_DB + 1.0f && last_db - dbv > worst) worst = last_db - dbv;   /* (a cut from above the fade's floor) */
                if (!aud && was_aud == 1 && !on && last_db - dbv > worst) worst = last_db - dbv;
                was_aud = aud, last_db = dbv;
            }
        }
    }
    printf("REACH row %s gone %d back %d gone_pacing %d back_pacing %d worst_step_db %.2f ticks %d\n", on ? "on" : "off", gone, back, gone_pace, back_pace, worst, ticks);
    return 0;
}

/* (2026-12-01, step 5, rule 13 (c)) "glide": a steady 1 kHz tone, 6 s, in the clear scene, its delay handed 0, then
   20 ms at 0.5 s, then 5 ms at 3 s (uwst_delay); the left channel's rising zero crossings t_k give the delay itself
   (t_k - k / 1000, against the first) and the pitch (the period against 1 ms). Prints "GLIDE f_dev_pct X click_ratio
   X end_ms X target_ms 5 settle_s X": the largest pitch error, the largest second difference of the samples against
   the steady tone's (0.1 to 0.45 s), the delay at the end, and the longest time a change took to settle (the pitch
   within 0.05 % for good after it) */
static short tone[RATE * 8];
static float gcap[RATE * 10];
static int glide_test(int rock, int wood)
{
    int ge0 = getenv("MEASURE2_GLIDE_ECHO") && *getenv("MEASURE2_GLIDE_ECHO") == '1';
    const int n = ge0 ? RATE * 8 : RATE * 6;   /* (the echo path: 8 s, its changes after the room has built up) */
    const double t1 = ge0 ? 2.0 : 0.5, t2 = ge0 ? 4.6 : 3.0;
    for (int i = 0; i < n; i++) tone[i] = (short)(12000.0 * sin(2.0 * 3.14159265358979 * 1000.0 * i / RATE));
    level(rock, wood, 3, 5.0f, 0);
    float blk[UWST_FRAME * 2];
    static const float one[3] = {1, 1, 1};
    uwst_listener(L[0], L[1], L[2], YAW);
    int v = uwst_begin(SRC[0], 0.64f, SRC[2], tone, n, RATE, 1.0f);
    if (v < 0) { printf("no voice\n"); return 1; }
    /* (2026-12-01) MEASURE2_GLIDE_ECHO=1: the echoes alone (the sound itself at 0, the echo at full), the same delays:
       rule 13 (c) for the echo path (a steady tone through the room's response stays a steady tone) */
    int ge = getenv("MEASURE2_GLIDE_ECHO") && *getenv("MEASURE2_GLIDE_ECHO") == '1';
    if (ge) uwst_direct_level(0);
    uwst_echo(v, ge ? 1.0f : 0), uwst_direct(v, NULL, one, 0), uwst_delay(v, 0);
    uwst_simulate();
    int gn = 0;
    for (int b = 0; b < (ge0 ? RATE * 10 : RATE * 7) / UWST_FRAME - 1; b++) {
        double t = (double)b * UWST_FRAME / RATE;
        if (t >= t1 && t - (double)UWST_FRAME / RATE < t1) uwst_delay(v, 0.020f);
        if (t >= t2 && t - (double)UWST_FRAME / RATE < t2) uwst_delay(v, 0.005f);
        int busy = uwst_mix_float(blk, UWST_FRAME, ge ? 1.0f : 0.0f, 1);
        for (int k = 0; k < UWST_FRAME; k++) gcap[gn++] = blk[2 * k];
        if (!busy && b > 10) break;
    }
    if (ge) {   /* (the echo path: its FEED, written by uwsteam.c UWPORT_ECHO_FEED_RAW, read in place of the output) */
        const char *fp = getenv("UWPORT_ECHO_FEED_RAW");
        FILE *f = fp ? fopen(fp, "rb") : NULL;
        gn = 0;
        if (f) {   /* (the tone's voice's records, each block at its pos; the warm-up's other voices left out) */
            int hd[2];
            static float rb[UWST_FRAME];
            memset(gcap, 0, sizeof gcap);
            while (fread(hd, sizeof hd, 1, f) == 1 && fread(rb, sizeof(float), UWST_FRAME, f) == UWST_FRAME)
                if (hd[0] == v && hd[1] >= 0 && hd[1] + UWST_FRAME <= (int)(sizeof gcap / sizeof gcap[0])) {
                    memcpy(gcap + hd[1], rb, sizeof rb);
                    if (hd[1] + UWST_FRAME > gn) gn = hd[1] + UWST_FRAME;
                }
            fclose(f);
        }
        if (gn <= 0) { printf("GLIDE no feed (UWPORT_ECHO_FEED_RAW)\n"); return 1; }
    }
    /* the rising zero crossings (between 0.1 s and the tone's end) */
    static double zc[RATE * 7 / 40];
    int nz = 0;
    for (int i = (int)(0.1 * RATE); i < gn - 1 && nz < (int)(sizeof zc / sizeof zc[0]); i++)
        if (gcap[i] < 0 && gcap[i + 1] >= 0) zc[nz++] = i + (double)(-gcap[i]) / (double)(gcap[i + 1] - gcap[i]);
    double dev = 0, last_bad = 0, last_bad2 = 0, d_end = 0, T0 = (double)RATE / 1000.0;
    int k_end = 0;
    for (int k = 0; k + 1 < nz; k++) {
        double tk = zc[k] / RATE;
        if (zc[k + 1] / RATE > (ge ? 7.9 : 5.9)) break;   /* (before the tone's end: its last period is cut, not glided) */
        double p = T0 / (zc[k + 1] - zc[k]) - 1.0;
        if (fabs(p) > dev) dev = fabs(p);
        if (fabs(p) > 0.0005) { if (tk < t2) last_bad = tk; else last_bad2 = tk; }
        k_end = k + 1;
    }
    /* the delay: t_k - k T0 (samples), against the first crossing's */
    if (k_end > 0) d_end = ((zc[k_end] - k_end * T0) - zc[0]) * 1000.0 / RATE;
    double ref = 0, worst = 0;
    for (int i = 2; i < gn; i++) {
        double d2 = fabs((double)gcap[i] - 2.0 * gcap[i - 1] + gcap[i - 2]), t = (double)i / RATE;
        if (t >= 0.1 && t < 0.45 && d2 > ref) ref = d2;
        if (t >= 0.1 && t < (ge ? 7.9 : 5.9) && d2 > worst) worst = d2;
    }
    double settle = last_bad - t1 > last_bad2 - t2 ? last_bad - t1 : last_bad2 - t2;
    if (0 && ge) {   /* (kept for reference: the output's phase, which the room bends; the feed is read instead) */
        /* (2026-12-01) the echo path: the tone's phase by lock-in at 1 kHz over 10 ms windows, 5 ms apart. A tone
           through the room's response (linear, fixed) keeps its frequency; only the delay moves its phase, -2 pi f0 D(t),
           so the pitch error is the phase's slope / (2 pi f0) and the delay the phase's whole change. The click: in each
           window its largest second difference against the window's own RMS of them, the largest such ratio against
           the median window's (a click stands out of its own window; the room's build-up does not) */
        const int Wn = RATE / 100, hop = RATE / 200;
        static double ph[RATE * 10 / (RATE / 200) + 2], cr[RATE * 10 / (RATE / 200) + 2];
        int nw = 0;
        for (int a = (int)(1.8 * RATE); a + Wn < (int)(7.9 * RATE) && a + Wn < gn; a += hop, nw++) {
            double I = 0, Q = 0, mx = 0, s2 = 0;
            for (int k = a; k < a + Wn; k++) {
                double w = 2.0 * 3.14159265358979 * 1000.0 * k / RATE;
                I += gcap[k] * cos(w), Q += gcap[k] * sin(w);
                if (k >= 2) { double d2 = fabs((double)gcap[k] - 2.0 * gcap[k - 1] + gcap[k - 2]); if (d2 > mx) mx = d2; s2 += d2 * d2; }
            }
            ph[nw] = atan2(Q, I), cr[nw] = s2 > 0 ? mx / sqrt(s2 / Wn) : 0;
        }
        dev = 0, last_bad = 0, last_bad2 = 0;
        double total = 0;
        for (int i = 1; i < nw; i++) {
            double dp = ph[i] - ph[i - 1];
            while (dp > 3.14159265358979) dp -= 2 * 3.14159265358979;
            while (dp < -3.14159265358979) dp += 2 * 3.14159265358979;
            total += dp;
            double p = fabs(dp) / (2.0 * 3.14159265358979 * 1000.0 * hop / RATE), tk = (1.8 * RATE + (double)i * hop) / RATE;
            if (p > dev) dev = p;
            if (p > 0.0005) { if (tk < t2) last_bad = tk; else last_bad2 = tk; }
        }
        d_end = fabs(total) / (2.0 * 3.14159265358979 * 1000.0) * 1000.0;   /* (ms: the delay moved from 0 at the start) */
        settle = last_bad - t1 > last_bad2 - t2 ? last_bad - t1 : last_bad2 - t2;
        static double srt[RATE * 10 / (RATE / 200) + 2];
        for (int i = 0; i < nw; i++) srt[i] = cr[i];
        for (int i = 1; i < nw; i++) for (int j = i; j > 0 && srt[j - 1] > srt[j]; j--) { double t = srt[j]; srt[j] = srt[j - 1], srt[j - 1] = t; }
        double med = nw ? srt[nw / 2] : 1, top = nw ? srt[nw - 1] : 0;
        ref = med, worst = top;
    }
    printf("GLIDE f_dev_pct %.3f click_ratio %.3f end_ms %.3f target_ms %.3f settle_s %.3f\n", dev * 100.0, ref > 0 ? worst / ref : 99.0, d_end, 5.0, settle < 0 ? 0 : settle);
    return 0;
}

/* (2026-12-01, the by_ear sharing bug: work\steps\PLAN-steam-pathing.md "Echoes on more cores", Next 1) "pair": two
   sounds begun in the same block, both before their own response is made (both ring by ear, with the listener's
   S.ear response), echo only (the sound itself at 0). Voice A plays b300, voice B b2k5 (three octaves apart), so each
   is read in its own band: A's echo in the 300 Hz band, B's in the 2.5 kHz band. Each is rendered alone too. Every
   render three times, the mean. MEASURE2_PAIR_LAT: the simulation's timing (as hear; 1000 never a run while they
   sound, the default: by ear all through; 3 the game's timing). MEASURE2_PAIR_SCENE (3 clear as it comes).
   Prints "PAIR" lines; the pass mark: each voice's echo in the pair within 3 dB of its echo alone (exit 1 on FAIL) */
static void hear_set(const int *sg, int ns, int lat)
{
    float pos[3] = {SRC[0], SRC[1], SRC[2]}, blk[UWST_FRAME * 2];
    uwac_lift(pos);
    our_path(pos);
    uwst_direct_level(0.0f);
    /* a fresh listener's response, pending (as after the game's simulation run): the listener stepped 1 m aside and
       back, a run each time (the response is stale then: it is run again with nothing sounding) */
    uwst_listener(L[0] + 0.42f, L[1], L[2], YAW), uwst_simulate();
    uwst_listener(L[0], L[1], L[2], YAW), uwst_simulate();
    for (int j = 0; j < ns; j++) {   /* (all begun before the next block: the same block) */
        int v = uwst_begin(pos[0], pos[1], pos[2], sig[sg[j]], sig_n[sg[j]], RATE, 1.0f);
        if (v < 0) { printf("no voice\n"); exit(1); }
        uwst_echo(v, ECHO), uwst_direct(v, wp, our_g, raised), uwst_delay(v, DLY);
    }
    M_by_ear_blocks = M_own_blocks = 0;
    cap_n = 0;
    for (int b = 0; b < CAPB; b++) {
        if (lat >= 0 && lat < 1000 && b >= lat && (b - lat) % 7 == 0) uwst_simulate();
        int busy = uwst_mix_float(blk, UWST_FRAME, WET, 1);
        memcpy(cap + 2 * cap_n, blk, sizeof blk), cap_n += UWST_FRAME;
        if (!busy && b > 4) break;
    }
    uwst_direct_level(DRY);
}
static double pair_db(const Energy *o, int k) { double e = o->e[k][0] + o->e[k][1]; return e > 0 ? 10.0 * log10(e) : -300.0; }
static int pair_test(int rock, int wood)
{
    const char *ls = getenv("MEASURE2_PAIR_LAT"), *ss = getenv("MEASURE2_PAIR_SCENE");
    int lat = ls && *ls ? atoi(ls) : 1000, c = ss && *ss ? atoi(ss) : 3;
    if (c < 0 || c >= NSCENE) return 2;
    level(rock, wood, c, DDEF[c], 0);
    static const int A[1] = {0}, B[1] = {1}, AB[2] = {0, 1}, BA[2] = {1, 0};
    static const struct { const int *sg; int n; const char *name; } R[4] = {{A, 1, "A alone"}, {B, 1, "B alone"}, {AB, 2, "A then B"}, {BA, 2, "B then A"}};
    double a[4], b[4];
    for (int r = 0; r < 4; r++) {
        Energy one;
        double ea = 0, eb = 0;
        int ear = 0, own = 0;
        for (int k = 0; k < 3; k++) {
            hear_set(R[r].sg, R[r].n, lat), measure_cap(&one);
            ea += (one.e[0][0] + one.e[0][1]) / 3, eb += (one.e[1][0] + one.e[1][1]) / 3;
            printf("PAIR   render %d of %s: A %8.2f dB, B %8.2f dB\n", k + 1, R[r].name, pair_db(&one, 0), pair_db(&one, 1));
            ear += M_by_ear_blocks, own += M_own_blocks;
        }
        a[r] = ea > 0 ? 10 * log10(ea) : -300, b[r] = eb > 0 ? 10 * log10(eb) : -300;
        printf("PAIR %-9s scene %s lat %d: A (300 Hz band) %8.2f dB, B (2.5 kHz band) %8.2f dB; by-ear slot-blocks %d, own %d\n",
               R[r].name, SN[c], lat, a[r], b[r], ear / 3, own / 3);
    }
    int ok = 1;
    for (int r = 2; r < 4; r++) {
        double da = a[r] - a[0], db = b[r] - b[1];
        int pass = fabs(da) <= 3.0 && fabs(db) <= 3.0;
        ok &= pass;
        printf("PAIR %s against alone: A %+.2f dB, B %+.2f dB (mark: both within 3 dB): %s\n", R[r].name, da, db, pass ? "PASS" : "FAIL");
    }
    printf("PAIR result %s\n", ok ? "PASS" : "FAIL");
    uwst_shutdown();
    return ok ? 0 : 1;
}

int main(int argc, char **argv)
{
    char dir[1024], p[1400], *e;
    setvbuf(stdout, NULL, _IONBF, 0);
    GetModuleFileNameA(NULL, dir, sizeof dir - 32);
    if ((e = strrchr(dir, 92)) != NULL) *e = 0;
    if (argc < 3) { printf("usage: measure2.exe <phonon dir> <scene 0-%d | geom | cpu N> [acoustics.txt dir]\n", NSCENE - 1); return 2; }
    if (!sources_current()) return 3;
    int mode_geom = !strcmp(argv[2], "geom"), mode_cpu = !strcmp(argv[2], "cpu"), mode_reach = !strcmp(argv[2], "reach");
    const char *matdir = mode_cpu ? (argc > 4 ? argv[4] : dir) : (argc > 3 ? argv[3] : dir);
    uwacmat_write_default(matdir);   /* the table brought up to date as the game does */
    if (!uwacmat_load(matdir)) { printf("no acoustics.txt\n"); return 1; }
    int rock = 0, wood = 0, door_named = 0;
    const char *dn = getenv("MEASURE_DOOR");   /* the door's preset: planks (as it comes), iron, slab, wood */
    for (int i = 0; i < uwacmat_count(); i++) {
        if (!strcmp(uwacmat_get(i)->name, "rock")) rock = i;
        if (!door_named && !strcmp(uwacmat_get(i)->name, "wood")) wood = i;
        if (!strcmp(uwacmat_get(i)->name, dn ? dn : "planks")) wood = i, door_named = 1;
    }
    /* uwacoustic.c's rows as measure.c sets them (each Off by its own variable) */
    uwac_tune(112, 8, 10.0f, 10.0f), uwac_frames(1);
    {
        if (getenv("MEASURE_SOLID_OFF")) uwac_solid(0);
        const char *sd = getenv("MEASURE_SHUT_DB"), *od = getenv("MEASURE_OPEN_DB");
        uwac_door_muffle(sd ? (float)atof(sd) : 46.0f, od ? (float)atof(od) : 8.0f);
        const char *pd = getenv("MEASURE_PLANK_DB"), *bd = getenv("MEASURE_BARS_DB");
        uwac_door_kinds(pd ? (float)atof(pd) : 11.0f, bd ? (float)atof(bd) : 3.0f);
        uwac_rays(getenv("MEASURE_SET_LEVELS") ? 0 : 1);
        uwac_corner_taut(!getenv("MEASURE_CORNER_OFF") && !getenv("MEASURE_TAUT_OFF"));
    }
    if (mode_geom) return geom(rock, wood);
    if (mode_cpu) return cpu(rock, wood, argc > 3 ? atoi(argv[3]) : 8);
    if (mode_reach) return reach_test(rock, wood);   /* (step 4.D(b)) */
    /* the user's settings, as measure.c: echo order 2, echo_ms 1500, scatter 80, echo voices 14, quality 1 */
    uwst_order(2), uwst_length(1.5f), uwst_scatter(0.80f), uwst_echo_voices(14), uwst_ear(1), uwst_quality(2048, 16), uwst_fast_rays(1);
    if (getenv("MEASURE2_EMBREE_OFF")) uwst_fast_rays(0);   /* (2026-12-01, the checks: Steam Audio's own rays, for a render that repeats) */
    /* (2026-12-01) Echoes on more cores On as the game's; MEASURE2_ECHO_THREADS_OFF=1 the row Off (one thread, as before) */
    uwst_echo_threads(off_unset("MEASURE2_ECHO_THREADS_OFF"));
    if (!uwst_init(argv[1], RATE)) { printf("no Steam Audio\n"); return 1; }
    uwst_direct_mode(1, 1, 0.25f, 16, 8), uwst_pathing(1, 1.0f), uwst_path_walls(getenv("MEASURE_PATH_WALLS_OFF") ? 0 : 1);
    uwst_frames(1);
    if (getenv("MEASURE_ECHO_RAW")) uwst_echo_muffled(0);
    if (getenv("MEASURE_SOLID_OFF")) uwst_solid(0);
    uwst_rays(getenv("MEASURE_SET_LEVELS") ? 0 : 1);
    /* (2026-12-01) Corner echoes On as the game's (the user's to change: MCP); MEASURE2_CORNER_ECHO_OFF=1 the option
       Off (rule 15's reference); the s7 runs had it Off as it came, MEASURE2_CORNER_ECHO_ON=1 for On */
    uwst_corner(corner_mode() != 0, !getenv("MEASURE_CORNER_OFF") && off_unset("MEASURE2_CORNER_ECHO_OFF"));
    uwst_no_way(!getenv("MEASURE2_NO_WAY_OFF"));   /* (row Silent with no way) */
    uwst_echo_delay(off_unset("MEASURE2_ECHO_DELAY_OFF"));   /* (2026-12-01: Echoes wait for the sound) */
    make_signals();
    snprintf(p, sizeof p, "%s\\step01.wav", dir);
    if (!(sig_n[4] = load_wav(p, sig[4], NS))) { printf("no %s\n", p); return 1; }
    if (!strcmp(argv[2], "glide")) return glide_test(rock, wood);   /* (step 5) */
    if (!strcmp(argv[2], "pair")) return pair_test(rock, wood);   /* (2026-12-01: the by_ear sharing bug) */
    int c = atoi(argv[2]), twin = getenv("MEASURE2_CLEAR") && *getenv("MEASURE2_CLEAR") == '1';
    if (c < 0 || c >= NSCENE) return 2;
    const char *ds = getenv("MEASURE_DIST");
    float d = ds && *ds ? (float)atof(ds) : DDEF[c];
    level(rock, wood, c, d, twin);
    const char *od = getenv("MEASURE2_OUT");
    int wav_all = getenv("MEASURE2_WAV_ALL") != NULL;
    char name[64];
    if (c >= 13) snprintf(name, sizeof name, "%s%s%s_%g", SN[c], dn ? dn : "planks", twin ? "_clear" : "", d);   /* (step 4: the door's preset in the name) */
    else snprintf(name, sizeof name, "%s%s_%g", SN[c], twin ? (getenv("MEASURE2_EDGE_TWIN") && *getenv("MEASURE2_EDGE_TWIN") == '1' ? "_edge" : "_clear") : "", d);
    print_scene(name, c, twin, d);
    {   /* (the paths with the same ends as the renders' our_path: the taut cache's answer is the one they had) */
        float pos[3] = {SRC[0], SRC[1], SRC[2]};
        uwac_lift(pos), print_paths(name, pos);
    }
    for (int s = 0; s < 5; s++) {
        static const char *WN[3] = {"dry", "echo", "both"};
        for (int w = 0; w < 3; w++) {
            int reps = w == 0 ? 1 : 3;   /* (the dry part is the same every time; the echoes vary with the threads: three) */
            Energy sum, one;
            double onset0 = -1;
            memset(&sum, 0, sizeof sum);
            for (int r = 0; r < reps; r++) {
                hear(s, w == 1 ? 0.0f : DRY, w == 0 ? 0.0f : WET, LAT);
                measure_cap(&one);
                for (int k = 0; k < 4; k++) for (int ch = 0; ch < 2; ch++) sum.e[k][ch] += one.e[k][ch] / reps, sum.early[k][ch] += one.early[k][ch] / reps;
                if (r == 0) onset0 = one.onset_ms;
                if (r == 0 && od && *od && (wav_all || (s == 3) || (w == 2 && s == 4))) {
                    snprintf(p, sizeof p, "%s\\%s_%s_%s.wav", od, name, SGN[s], WN[w]);
                    wav_write(p);
                }
                if (s == 4 && w == 0) printf("Y %s delay_ms %.3f extra_m %.4f\n", name, DLY * 1000.0f, DLY * 343.0f);   /* (step 5) */
                if (s == 4 && w == 0) {   /* the direction handed, from the dry step (the listener and source stand still) */
                    float az = 0, el = 0;
                    if (M_dir_n) az_el(M_dir[0], M_dir[1], M_dir[2], &az, &el);
                    printf("D %s blocks %d dir %.5f %.5f %.5f blend %.3f az %.2f el %.2f heard %.3f %.3f %.3f waypoint %.3f %.3f %.3f raised %d ours %.5f %.5f %.5f occ %.5f trans %.6f %.6f %.6f de %.6f %.6f %.6f paths %d share %.5f eq %.4f %.4f %.4f eg %.5f %.5f %.5f\n",
                           name, M_dir_n, M_dir[0], M_dir[1], M_dir[2], M_blend, az, el, M_heard[0], M_heard[1], M_heard[2], wp_raw[0], wp_raw[1], wp_raw[2], raised,
                           our_g[0], our_g[1], our_g[2], M_occ, M_trans[0], M_trans[1], M_trans[2], M_de[0], M_de[1], M_de[2], M_paths_used, M_share,
                           M_eq[0], M_eq[1], M_eq[2], M_echo[0], M_echo[1], M_echo[2]);
                }
            }
            printf("E %s %s %s onset %.3f e", name, SGN[s], WN[w], onset0);
            for (int k = 0; k < 4; k++) printf(" %.6g %.6g", sum.e[k][0], sum.e[k][1]);
            printf(" early");
            for (int k = 0; k < 4; k++) printf(" %.6g %.6g", sum.early[k][0], sum.early[k][1]);
            printf("\n");
        }
    }
    uwst_shutdown();
    return 0;
}

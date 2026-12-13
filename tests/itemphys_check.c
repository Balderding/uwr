/* itemphys_check.c (2026-12-06): the 3D items' physics (src/itemphys.h) checked on the CPU, no game, no window.
 * Every model in a folder (NNN.obj), each on four floors (flat, a slope, beside a step up, beside a wall), three
 * ways (settled at a level's load, dropped, thrown and let lie): it must come to rest within 6 s, no hull point
 * under the floor (2 mm) or in the wall (any frame), within IP_RMAX of the game's position; the same twice over;
 * dropped at 30, 60 and 144 frames a second, at rest within IP_RMAX of the same place. Then items against items: 8
 * dropped on one spot, a pile of 20, 6 into a corner, each twice: all at rest, none more than 2 mm in another, the
 * same both times.
 * Build: clang -O2 -I src tests/itemphys_check.c -o itemphys_check.exe
 * Run:   itemphys_check DIR [size] [piles]   (size: the Esc row's World items 3D size, 1.7 by default; piles: those alone)
 * Exit 0 when every case passes; a line per failure, a summary line. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "itemphys.h"

#define SPRITE_SCALE_CHECK (1.0f / 48.0f)   /* world.h's SPRITE_SCALE (tiles a pixel of the original picture) */

static int floor_kind;
static float fl(void *c, float x, float z)
{
    (void)c, (void)z;
    switch (floor_kind) {
    case 1: return 0.25f * (x - 10);              /* a slope, rising along x (within its square, as the game's) */
    case 2: return x >= 11 ? 0.25f : 0;           /* a step up at the square x 11 (a square's side, as in the game) */
    default: return 0;
    }
}
static int so(void *c, float x, float z)   /* a solid square from x 11 (and in the corner case from z 11 too) */
{
    (void)c;
    return (floor_kind == 3 && x >= 11) || (floor_kind == 4 && (x >= 11 || z >= 11));
}

static int load_obj(const char *path, float (**pts)[3], int *np)
{
    FILE *f = fopen(path, "rb");
    char line[512];
    float (*v)[3] = NULL, (*p)[3] = NULL;
    int nv = 0, cv = 0, n = 0, cp = 0;
    if (!f) return 0;
    while (fgets(line, sizeof line, f)) {
        if (line[0] == 'v' && line[1] == ' ') {
            if (nv == cv) v = realloc(v, sizeof *v * (size_t)(cv = cv ? cv * 2 : 256));
            if (sscanf(line + 2, "%f %f %f", &v[nv][0], &v[nv][1], &v[nv][2]) == 3) nv++;
        } else if (line[0] == 'f' && line[1] == ' ') {
            char *s = line + 2, *e;
            for (;;) {
                long a = strtol(s, &e, 10);
                if (e == s) break;
                if (a < 0) a = nv + 1 + a;
                if (a >= 1 && a <= nv) {
                    if (n == cp) p = realloc(p, sizeof *p * (size_t)(cp = cp ? cp * 2 : 256));
                    memcpy(p[n++], v[a - 1], 12);
                }
                s = e;
                while (*s && *s != ' ' && *s != '\t') s++;
            }
        }
    }
    fclose(f), free(v);
    *pts = p, *np = n;
    return n > 0;
}

static int fails, cases, piling;
static unsigned pose_sum = 2166136261u;   /* every rest pose's bytes, FNV-1a: the same run to run */
static void fail(const char *item, const char *what, const char *how, float a)
{
    printf(" FAIL %s %s %s (%.4f)\n", item, what, how, a);
    fails++;
}
/* the body at rest checked: floor, wall, distance */
static void check_rest(const char *item, const char *what, const IpBody *b, const IpShape *sh, const float logic[3])
{
    float R[9], lo = 1e9f, hix = -1e9f;
    ip_q2m(b->q, R);
    if (b->mode != IP_ASLEEP) fail(item, what, "not at rest after 6 s", sqrtf(ip_dot(b->v, b->v)));
    for (int i = 0; i < sh->m->nh; i++) {
        float a[3] = {sh->m->hull[i][0] * sh->s, sh->m->hull[i][1] * sh->s, sh->m->hull[i][2] * sh->s}, r[3];
        ip_mv(R, a, r);
        float x = b->P[0] + r[0], y = b->P[1] + r[1], z = b->P[2] + r[2], d = y - fl(NULL, x, z);
        if (d < lo) lo = d;
        if (x > hix) hix = x;
        if (so(NULL, x, z) && (x - 11 > 0.01f || z - 11 > 0.01f)) fail(item, what, "in the wall", x - 11 > z - 11 ? x - 11 : z - 11);
    }
    if (lo < -0.002f) fail(item, what, "under the floor", lo);
    if (lo > 0.02f && floor_kind != 2 && !piling) fail(item, what, "floating", lo);   /* (on a pile it lies on others) */
    float dx = b->P[0] - logic[0], dz = b->P[2] - logic[2];
    /* within IP_RMAX; beside the wall or the step, further only when the rock pushed it (it touches the side) */
    if (sqrtf(dx * dx + dz * dz) > (piling ? IP_RMAX_PILE : IP_RMAX) + 1e-3f && !(floor_kind >= 2 && hix > 11 - 0.02f)) fail(item, what, "too far from the game's position", sqrtf(dx * dx + dz * dz));
    cases++;
    const unsigned char *u = (const unsigned char *)b->P;
    for (int i = 0; i < 12; i++) pose_sum = (pose_sum ^ u[i]) * 16777619u;
    u = (const unsigned char *)b->q;
    for (int i = 0; i < 16; i++) pose_sum = (pose_sum ^ u[i]) * 16777619u;
}

/* a drawn pose with a hull point more than 1 cm into the rock (the wall's square) */
static void check_rock(const char *item, const char *what, const float P[3], const float R[9], const IpShape *sh)
{
    static char last[96];
    for (int i = 0; i < sh->m->nh; i++) {
        float a[3] = {sh->m->hull[i][0] * sh->s, sh->m->hull[i][1] * sh->s, sh->m->hull[i][2] * sh->s}, r[3];
        ip_mv(R, a, r);
        if (so(NULL, P[0] + r[0], P[2] + r[2]) && (P[0] + r[0] - 11 > 0.01f || P[2] + r[2] - 11 > 0.01f)) {
            char key[96];
            snprintf(key, sizeof key, "%s %s", item, what);
            if (strcmp(key, last)) fail(item, what, "into the rock (a frame)", P[0] + r[0] - 11), snprintf(last, sizeof last, "%s", key);
            return;
        }
    }
}

/* every model of the folder, in the lying frame, as world.c makes it */
static IpModel model[0x140];
static IpShape shape[0x140];
static int list[0x140], nlist;

static void load_models(const char *dir, float size)
{
    char path[1024];
    for (int k = 0; k < 0x140; k++) {
        float (*pts)[3], lo[3], hi[3];
        int np;
        snprintf(path, sizeof path, "%s/%03d.obj", dir, k);
        if (!load_obj(path, &pts, &np)) continue;
        /* world.c's lying frame: x across, -y up, -z along, about the box's centre */
        memcpy(lo, pts[0], 12), memcpy(hi, pts[0], 12);
        for (int i = 0; i < np; i++)
            for (int a = 0; a < 3; a++) lo[a] = pts[i][a] < lo[a] ? pts[i][a] : lo[a], hi[a] = pts[i][a] > hi[a] ? pts[i][a] : hi[a];
        for (int i = 0; i < np; i++) {
            float x = pts[i][0] - (lo[0] + hi[0]) / 2, y = (lo[1] + hi[1]) / 2 - pts[i][1], z = -(pts[i][2] - (lo[2] + hi[2]) / 2);
            pts[i][0] = x, pts[i][1] = y, pts[i][2] = z;
        }
        ip_model_build((const float (*)[3])pts, np, &model[k]);
        ip_shape_init(&shape[k], &model[k], SPRITE_SCALE_CHECK * 0.5f * size);
        list[nlist++] = k;
        free(pts);
    }
}
/* a fresh scene: nothing in it, past the load (what appears is dropped) */
static void scene(float dt) { ip_reset(); ip_loading = 0; ip_tick(dt); }

/* the bodies in slots s0..s0+n-1 at rest: each checked alone, and no item's contact point more than 2 mm in another's
   boxes */
static void check_pile(const char *what, int s0, int n, const float logic[][3])
{
    char item[16];
    piling = 1;
    for (int i = 0; i < n; i++) {
        snprintf(item, sizeof item, "%03d", ip_body[s0 + i].item);
        check_rest(item, what, &ip_body[s0 + i], ip_body[s0 + i].sh, logic[i]);
    }
    piling = 0;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            IpBody *A = &ip_body[s0 + i], *B = &ip_body[s0 + j];
            float RA[9], RB[9], worst = 0;
            if (i == j) continue;
            ip_q2m(A->q, RA), ip_q2m(B->q, RB);
            for (int c = 0; c < A->sh->m->ncp; c++) {
                float a[3] = {A->sh->m->cp[c][0] * A->sh->s, A->sh->m->cp[c][1] * A->sh->s, A->sh->m->cp[c][2] * A->sh->s}, r[3], p[3], nn[3], dep;
                ip_mv(RA, a, r);
                p[0] = A->P[0] + r[0], p[1] = A->P[1] + r[1], p[2] = A->P[2] + r[2];
                if (ip_in_boxes(p, B, RB, nn, &dep, 0, NULL) && dep > worst) worst = dep;
            }
            if (worst > 0.002f) {
                char who[32];
                snprintf(who, sizeof who, "%03d in %03d", A->item, B->item);
                fail(who, what, "one item in another at rest", worst);
            }
        }
}
/* items dropped one by one on a spot (slots 20..), every gap frames, then 10 s more; frames of dt. Its poses' sum */
static unsigned run_drops(const char *what, int n, int first, float x, float z, float dt, int gap)
{
    float P[3], R[9], Pp[3], Rp[9], logic[64][3];
    int total = (int)(10 / dt) + n * gap;
    scene(dt);
    for (int f = 0; f < total; f++) {
        for (int i = 0; i < n; i++) {
            if (f < i * gap) continue;
            int k = list[(first + i * 7) % nlist];
            logic[i][0] = x, logic[i][2] = z, logic[i][1] = fl(NULL, x, z);
            ip_pose(20 + i, k, logic[i], (i * 3) & 7, &shape[k], P, R, Pp, Rp);
            check_rock("pile", what, P, R, &shape[k]);
        }
        ip_tick(dt);
    }
    if (getenv("ITEMPHYS_PILE"))
        for (int i = 0; i < n; i++) {
            IpBody *B = &ip_body[20 + i];
            printf("  %s #%d item %03d mode %d P %.3f %.3f %.3f v %.3f %.3f %.3f w %.2f %.2f %.2f awake %.1f\n", what, i, B->item, B->mode, B->P[0], B->P[1], B->P[2], B->v[0], B->v[1], B->v[2], B->w[0], B->w[1], B->w[2], B->awake);
        }
    unsigned before = pose_sum;
    pose_sum = 2166136261u;
    check_pile(what, 20, n, (const float (*)[3])logic);
    unsigned mine = pose_sum;
    pose_sum = (before ^ mine) * 16777619u;   /* (folded in order: equal runs do not cancel) */
    return mine;
}

int main(int argc, char **argv)
{
    float size = argc > 2 ? (float)atof(argv[2]) : 1.7f;
    int piles_only = argc > 3 && !strcmp(argv[3], "piles");
    if (argc < 2) { fprintf(stderr, "itemphys_check DIR [size] [piles]\n"); return 2; }
    ip_world(NULL, fl, so);
    load_models(argv[1], size);
    for (int li = 0; li < nlist && !piles_only; li++) {
        int k = list[li];
        IpShape sh = shape[k];
        char item[16];
        snprintf(item, sizeof item, "%03d", k);
        for (floor_kind = 0; floor_kind < 4; floor_kind++) {
            static const char *FL[4] = {"flat", "slope", "step", "wall"};
            float logic[3] = {floor_kind >= 2 ? 10.9f : 10.5f, 0, 10.5f};   /* (0.1 from the step or the wall) */
            char what[64];
            logic[1] = fl(NULL, logic[0], logic[2]);
            for (int heading = 0; heading < 8; heading += 3) {
                /* settled at a level's load, twice: the same */
                IpBody a, b2;
                ip_reset(), ip_tick(1.0f / 60);
                ip_spawn(&a, 7, k, logic, heading, &sh, 1, 0);
                ip_spawn(&b2, 7, k, logic, heading, &sh, 1, 0);
                snprintf(what, sizeof what, "%s h%d load", FL[floor_kind], heading);
                check_rest(item, what, &a, &sh, logic);
                if (memcmp(a.P, b2.P, 12) || memcmp(a.q, b2.q, 16)) fail(item, what, "not the same twice", 0);
                /* dropped: 6 s of frames through ip_pose, at 30, 60 and 144 frames a second; every frame no hull point
                   in the rock; the three rest within IP_RMAX of each other */
                float P[3], R[9], Pp[3], Rp[9], restP[3][3];
                static const float FPS[3] = {30, 60, 144};
                for (int r = 0; r < 3; r++) {
                    float dt = 1.0f / FPS[r];
                    scene(dt);
                    for (int f = 0; f < (int)(6 * FPS[r]); f++) {
                        ip_pose(9, k, logic, heading, &sh, P, R, Pp, Rp);
                        ip_tick(dt);
                        snprintf(what, sizeof what, "%s h%d drop %dfps", FL[floor_kind], heading, (int)FPS[r]);
                        check_rock(item, what, P, R, &sh);
                    }
                    check_rest(item, what, &ip_body[9], &sh, logic);
                    memcpy(restP[r], ip_body[9].P, 12);
                }
                for (int r = 0; r < 3; r += 2) {
                    float dx = restP[r][0] - restP[1][0], dy = restP[r][1] - restP[1][1], dz = restP[r][2] - restP[1][2];
                    snprintf(what, sizeof what, "%s h%d drop %dfps vs 60", FL[floor_kind], heading, (int)FPS[r]);
                    if (sqrtf(dx * dx + dy * dy + dz * dz) > IP_RMAX) fail(item, what, "rests elsewhere", sqrtf(dx * dx + dy * dy + dz * dz));
                }
                /* thrown: the game moves it 0.6 tile along -x in an arc over 20 frames, then lets it lie */
                float t0[3] = {logic[0] + 0.6f, logic[1] + 0.3f, logic[2]}, cur[3];
                scene(1.0f / 60);
                for (int f = 0; f < 380; f++) {
                    float u = f < 20 ? (float)f / 20 : 1;
                    cur[0] = t0[0] + (logic[0] - t0[0]) * u, cur[2] = logic[2];
                    cur[1] = t0[1] + (logic[1] - t0[1]) * u + 0.25f * u * (1 - u);
                    if (floor_kind == 3 && cur[0] > 10.95f) cur[0] = 10.95f;   /* (the game keeps it out of the wall) */
                    ip_pose(11, k, f < 20 ? cur : logic, heading, &sh, P, R, Pp, Rp);
                    ip_tick(1.0f / 60);
                    snprintf(what, sizeof what, "%s h%d throw", FL[floor_kind], heading);
                    check_rock(item, what, P, R, &sh);
                }
                check_rest(item, what, &ip_body[11], &sh, logic);
                /* (MCP) beside the wall, once it lies, struck toward it at 4 tiles a second: across the square's side
                   into the rock it must not go, on any frame */
                if (floor_kind == 3) {
                    scene(1.0f / 60);
                    snprintf(what, sizeof what, "wall h%d shove", heading);
                    for (int f = 0; f < 420; f++) {
                        if (f == 60) ip_body[9].mode = IP_AWAKE, ip_body[9].v[0] = 4, ip_body[9].v[1] = 0.5f, ip_body[9].still = 0, ip_body[9].awake = 0;
                        ip_pose(9, k, logic, heading, &sh, P, R, Pp, Rp);
                        ip_tick(1.0f / 60);
                        check_rock(item, what, P, R, &sh);
                    }
                    check_rest(item, what, &ip_body[9], &sh, logic);
                }
            }
        }
    }
    /* the piles (the user's picture: dropped items lay in each other): 8 dropped on one spot, a pile of 20, 6 into a
       corner; twice each (the same), the 8 also at 30 and 144 frames a second (each at rest, none in another) */
    if (nlist) {
        floor_kind = 0;
        unsigned a1 = run_drops("8 on a spot 60fps", 8, 0, 10.5f, 10.5f, 1.0f / 60, 30);
        unsigned a2 = run_drops("8 on a spot 60fps again", 8, 0, 10.5f, 10.5f, 1.0f / 60, 30);
        if (a1 != a2) fail("pile", "8 on a spot", "not the same twice", 0);
        run_drops("8 on a spot 30fps", 8, 0, 10.5f, 10.5f, 1.0f / 30, 15);
        run_drops("8 on a spot 144fps", 8, 0, 10.5f, 10.5f, 1.0f / 144, 72);
        unsigned b1 = run_drops("20 on a spot", 20, 3, 10.5f, 10.5f, 1.0f / 60, 9);
        unsigned b2 = run_drops("20 on a spot again", 20, 3, 10.5f, 10.5f, 1.0f / 60, 9);
        if (b1 != b2) fail("pile", "20 on a spot", "not the same twice", 0);
        floor_kind = 4;
        unsigned c1 = run_drops("6 in a corner", 6, 5, 10.85f, 10.85f, 1.0f / 60, 20);
        unsigned c2 = run_drops("6 in a corner again", 6, 5, 10.85f, 10.85f, 1.0f / 60, 20);
        if (c1 != c2) fail("pile", "6 in a corner", "not the same twice", 0);
        floor_kind = 0;
    }
    printf("itemphys_check: %d models, %d cases, %d failures (size %.1f), poses %08x\n", nlist, cases, fails, size, pose_sum);
    return fails || !nlist ? 1 : 0;
}

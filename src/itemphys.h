/* itemphys.h (2026-12-06): the 3D items' physics, presentation only. Included once, by world.c (and the CPU check
 * tests/itemphys_check.c); everything static.
 *
 * The game's rules stay the original's: where an item lies, falls or flies is the game's object position (the
 * Object's x, y, z, moved by the original's code). Only the drawing follows a rigid body: an item that comes to lie
 * (dropped, thrown, the level loaded) falls on its own shape, tips over and settles on the floor, a slope, a step's
 * lip or other items; a thrown one tumbles in the air while the game moves it. The body stays near the game's
 * position (IP_RMAX; IP_RMAX_PILE where it lies on or against other items), so what the player sees is where the
 * game has the item; the rock always wins over both.
 *
 * A body: centre P, orientation q (a unit quaternion), velocity v, spin w. Its shape (IpModel, made once per model):
 * the model's convex hull points (against the floor and the rock), a few boxes along its length (what other items
 * rest on) and contact points (the hull's and the boxes' corners: what touches other items' boxes); in the body's
 * frame, a unit = a model unit, times the size s. Contacts: hull points under the floor (its slope the normal), in a
 * solid square or at a step's side (pushed back across the square's side); a contact point of one item in a box of
 * another. Sequential impulses with friction, a little bounce; every body steps together at a fixed 1/240 s, in
 * slot order, so the same at any frame rate and run to run. A body still a while sleeps; one touched wakes. */
#ifndef ITEMPHYS_H
#define ITEMPHYS_H
#include <math.h>
#include <string.h>

#define IP_SLOTS 1024        /* the level's object slots */
#define IP_HULL 64           /* hull points an item at most */
#define IP_BOX 4             /* boxes along an item at most */
#define IP_CP 96             /* contact points (against other items) at most */
#define IP_G 8.0f            /* gravity, tiles a second squared (a tile about 1.2 m) */
#define IP_H (1.0f / 240.0f) /* the step */
#define IP_RMAX 0.14f        /* how far (tiles) the drawn item may lie from the game's position */
#define IP_RMAX_PILE 0.30f   /* ... where it touches another item (room for a pile to spread) */
#define IP_MU 0.55f          /* friction */
#define IP_STEP 0.06f        /* a hull point this far under its square's floor came at a step's side: its face pushes */
#define IP_MAXC 32768        /* contacts in a step at most */
#define IP_SLOP 0.004f       /* a contact counts this far (tiles) before it touches: the solver lets it come no closer
                                than touching (speculative), so a thing at rest stays touching instead of falling in and
                                being pushed out again */

typedef float (*IpFloorFn)(void *ctx, float x, float z);
typedef int (*IpSolidFn)(void *ctx, float x, float z);

typedef struct {
    float hull[IP_HULL][3];
    int nh;
    float box[IP_BOX][2][3];  /* lo, hi */
    int nb;
    float cp[IP_CP][3];
    int ncp;
    float rad;                /* the farthest contact point (hull or box corner) from the centre */
} IpModel;
typedef struct {
    const IpModel *m;
    float s;                  /* model units to tiles */
    float iinv[3];            /* the inverse inertia about the body's axes (mass 1) */
} IpShape;

enum { IP_NONE, IP_AWAKE, IP_ASLEEP, IP_FLY };
typedef struct {
    int item, mode, touch;
    unsigned seen;            /* the frame it was last drawn */
    const IpShape *sh;        /* its shape as last drawn */
    float P[3], q[4], v[3], w[3];
    float Pp[3], qp[4];       /* last frame's (the motion vectors) */
    float logic[3];           /* the game's position as last seen */
    float still;              /* seconds since the game last moved it (flying), or the body was last moving (awake) */
    float flyv[3];
    float s;                  /* the size it was settled at */
    float awake;              /* seconds awake (past 2.5 s it is damped harder: a thing that rocks on an edge rests) */
    double slept_at;          /* (ip_time) when it last fell asleep */
    unsigned char fresh;        /* come into range this frame, settled alone: in ip_unoverlap it is the one that moves */
    unsigned short on[IP_HULL]; /* each hull point: the square (x | z << 8, + 1) whose floor it last rested on, 0 none */
} IpBody;

static IpBody ip_body[IP_SLOTS];
static unsigned ip_frame_no;  /* 0: never ticked (no physics: the plain pose) */
static float ip_dt, ip_acc;
static double ip_time;        /* the steps' time (seconds), for waking */
static int ip_loading = 1, ip_posed, ip_joint;   /* ip_joint: bodies settled one by one wait to be settled together */
static int ip_settle_new;   /* (the caller, for one ip_pose) a new body here came into range, not dropped: it lies as at a
                               load, settled by itself; next frame out of any item it lies in (ip_unover_new) */
static int ip_unover_new;
static void *ip_ctx;
static IpFloorFn ip_floor;
static IpSolidFn ip_solid;

/* ---- small maths ---- */
static void ip_q2m(const float q[4], float R[9])
{
    float w = q[0], x = q[1], y = q[2], z = q[3];
    R[0] = 1 - 2 * (y * y + z * z), R[1] = 2 * (x * y - w * z), R[2] = 2 * (x * z + w * y);
    R[3] = 2 * (x * y + w * z), R[4] = 1 - 2 * (x * x + z * z), R[5] = 2 * (y * z - w * x);
    R[6] = 2 * (x * z - w * y), R[7] = 2 * (y * z + w * x), R[8] = 1 - 2 * (x * x + y * y);
}
static void ip_mv(const float R[9], const float a[3], float o[3])
{
    o[0] = R[0] * a[0] + R[1] * a[1] + R[2] * a[2];
    o[1] = R[3] * a[0] + R[4] * a[1] + R[5] * a[2];
    o[2] = R[6] * a[0] + R[7] * a[1] + R[8] * a[2];
}
static void ip_mtv(const float R[9], const float a[3], float o[3])   /* R transposed */
{
    o[0] = R[0] * a[0] + R[3] * a[1] + R[6] * a[2];
    o[1] = R[1] * a[0] + R[4] * a[1] + R[7] * a[2];
    o[2] = R[2] * a[0] + R[5] * a[1] + R[8] * a[2];
}
static void ip_cross(const float a[3], const float b[3], float o[3])
{
    float x = a[1] * b[2] - a[2] * b[1], y = a[2] * b[0] - a[0] * b[2], z = a[0] * b[1] - a[1] * b[0];
    o[0] = x, o[1] = y, o[2] = z;
}
static float ip_dot(const float a[3], const float b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void ip_qmul(const float a[4], const float b[4], float o[4])
{
    float w = a[0] * b[0] - a[1] * b[1] - a[2] * b[2] - a[3] * b[3];
    float x = a[0] * b[1] + a[1] * b[0] + a[2] * b[3] - a[3] * b[2];
    float y = a[0] * b[2] - a[1] * b[3] + a[2] * b[0] + a[3] * b[1];
    float z = a[0] * b[3] + a[1] * b[2] - a[2] * b[1] + a[3] * b[0];
    o[0] = w, o[1] = x, o[2] = y, o[3] = z;
}
static void ip_qnorm(float q[4])
{
    float l = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    if (l < 1e-12f) { q[0] = 1, q[1] = q[2] = q[3] = 0; return; }
    for (int i = 0; i < 4; i++) q[i] /= l;
}
/* q turned by the spin w (world frame) over h seconds */
static void ip_qstep(float q[4], const float w[3], float h)
{
    float a = sqrtf(ip_dot(w, w)) * h;
    if (a < 1e-9f) return;
    float k = sinf(a * 0.5f) / (a / h), d[4] = {cosf(a * 0.5f), w[0] * k, w[1] * k, w[2] * k};
    ip_qmul(d, q, q), ip_qnorm(q);
}
static unsigned ip_hash(unsigned a)
{
    a ^= a >> 16, a *= 0x7feb352dU, a ^= a >> 15, a *= 0x846ca68bU, a ^= a >> 16;
    return a;
}
static float ip_rnd(unsigned *s) { *s = ip_hash(*s + 0x9e3779b9U); return (float)(*s & 0xFFFFFF) / 16777215.0f * 2 - 1; }   /* -1..1 */

/* ---- the model's shape ---- */
/* a model's hull: the extreme points of its triangles' corners in 64 directions (an even spread on the sphere),
   each once; pt: the model's points already turned to the lying frame and centred. The count */
static int ip_hull_build(const float (*pt)[3], int n, float hull[IP_HULL][3])
{
    int idx[IP_HULL], nh = 0;
    for (int d = 0; d < IP_HULL; d++) {
        float y = 1 - (d + 0.5f) * 2.0f / IP_HULL, r = sqrtf(1 - y * y), a = (float)d * 2.39996323f;
        float dir[3] = {cosf(a) * r, y, sinf(a) * r}, best = -1e30f;
        int bi = -1;
        for (int i = 0; i < n; i++) {
            float t = ip_dot(pt[i], dir);
            if (t > best) best = t, bi = i;
        }
        if (bi < 0) continue;
        int dup = 0;
        for (int k = 0; k < nh; k++)
            if (idx[k] == bi || (pt[idx[k]][0] == pt[bi][0] && pt[idx[k]][1] == pt[bi][1] && pt[idx[k]][2] == pt[bi][2])) dup = 1;
        if (!dup) idx[nh] = bi, memcpy(hull[nh], pt[bi], 12), nh++;
    }
    return nh;
}
/* the model's body shape from its points (the lying frame, centred): the hull; along its longest side 1 to IP_BOX
   slices, each the box round its points (a sword: the guard's slice wide, the blade's narrow); the contact points */
static void ip_model_build(const float (*pt)[3], int n, IpModel *m)
{
    float lo[3], hi[3];
    memset(m, 0, sizeof *m);
    if (n <= 0) return;
    m->nh = ip_hull_build(pt, n, m->hull);
    memcpy(lo, pt[0], 12), memcpy(hi, pt[0], 12);
    for (int i = 0; i < n; i++)
        for (int a = 0; a < 3; a++) lo[a] = pt[i][a] < lo[a] ? pt[i][a] : lo[a], hi[a] = pt[i][a] > hi[a] ? pt[i][a] : hi[a];
    int la = 0;
    for (int a = 1; a < 3; a++) if (hi[a] - lo[a] > hi[la] - lo[la]) la = a;
    float len = hi[la] - lo[la], mid = 0;
    for (int a = 0; a < 3; a++) if (a != la && hi[a] - lo[a] > mid) mid = hi[a] - lo[a];
    int k = mid > 1e-3f ? (int)(len / mid + 0.5f) : IP_BOX;
    if (k < 1) k = 1;
    if (k > IP_BOX) k = IP_BOX;
    for (int s = 0; s < k; s++) {
        float a0 = lo[la] + len * (float)s / (float)k, a1 = lo[la] + len * (float)(s + 1) / (float)k, bl[3], bh[3];
        int got = 0;
        for (int i = 0; i < n; i++) {
            if (pt[i][la] < a0 - 1e-4f || pt[i][la] > a1 + 1e-4f) continue;
            if (!got) memcpy(bl, pt[i], 12), memcpy(bh, pt[i], 12), got = 1;
            for (int a = 0; a < 3; a++) bl[a] = pt[i][a] < bl[a] ? pt[i][a] : bl[a], bh[a] = pt[i][a] > bh[a] ? pt[i][a] : bh[a];
        }
        if (!got) continue;
        bl[la] = a0, bh[la] = a1;   /* (the slices meet: no gap between them) */
        memcpy(m->box[m->nb][0], bl, 12), memcpy(m->box[m->nb][1], bh, 12), m->nb++;
    }
    for (int i = 0; i < m->nh && m->ncp < IP_CP; i++) memcpy(m->cp[m->ncp++], m->hull[i], 12);
    for (int b = 0; b < m->nb; b++)
        for (int c = 0; c < 8 && m->ncp < IP_CP; c++) {
            float *p = m->cp[m->ncp++];
            p[0] = m->box[b][c & 1][0], p[1] = m->box[b][c >> 1 & 1][1], p[2] = m->box[b][c >> 2 & 1][2];
        }
    for (int i = 0; i < m->ncp; i++) {   /* (the boxes' corners too: they reach past the hull) */
        float r = sqrtf(ip_dot(m->cp[i], m->cp[i]));
        if (r > m->rad) m->rad = r;
    }
}
static void ip_shape_init(IpShape *sh, const IpModel *m, float s)
{
    float I[3] = {0, 0, 0};
    int n = m->nh;
    sh->m = m, sh->s = s;
    for (int i = 0; i < n; i++) {
        float x = m->hull[i][0] * s, y = m->hull[i][1] * s, z = m->hull[i][2] * s;
        I[0] += y * y + z * z, I[1] += x * x + z * z, I[2] += x * x + y * y;
    }
    for (int a = 0; a < 3; a++) {
        I[a] = n ? I[a] / (float)n : 1;
        if (I[a] < 1e-5f) I[a] = 1e-5f;   /* (a flat thing about its thin axis) */
        sh->iinv[a] = 1.0f / I[a];
    }
}
/* the world inverse inertia applied: o = R diag(iinv) R^T a */
static void ip_iapply(const IpShape *sh, const float R[9], const float a[3], float o[3])
{
    float l[3];
    ip_mtv(R, a, l);
    l[0] *= sh->iinv[0], l[1] *= sh->iinv[1], l[2] *= sh->iinv[2];
    ip_mv(R, l, o);
}
/* hull point i turned by R (tiles, from the centre) */
static void ip_hullpt(const IpShape *sh, const float R[9], int i, float r[3])
{
    float a[3] = {sh->m->hull[i][0] * sh->s, sh->m->hull[i][1] * sh->s, sh->m->hull[i][2] * sh->s};
    ip_mv(R, a, r);
}
/* the lowest hull point's depth under the centre, turned by R (>= 0) */
static float ip_low(const IpShape *sh, const float R[9])
{
    float lo = 0, r[3];
    for (int i = 0; i < sh->m->nh; i++) {
        ip_hullpt(sh, R, i, r);
        if (-r[1] > lo) lo = -r[1];
    }
    return lo;
}

/* ---- the level ---- */
static float ip_floor_at(float x, float z) { return ip_floor ? ip_floor(ip_ctx, x, z) : 0; }
static int ip_solid_at(float x, float z) { return ip_solid ? ip_solid(ip_ctx, x, z) : 0; }
static unsigned short ip_square(const float p[3])
{
    return (unsigned short)((((int)floorf(p[0]) & 255) | ((int)floorf(p[2]) & 255) << 8) + 1);
}
/* a point p in a solid square, the body's centre c in a free one: the way out (n, across the square's side toward
   c's square, the nearer side when both) and how deep (the depth); 0 when there is none */
static int ip_rock(const float p[3], const float c[3], float n[3], float *depth)
{
    int ix = (int)floorf(p[0]), iz = (int)floorf(p[2]), jx = (int)floorf(c[0]), jz = (int)floorf(c[2]);
    float dx = 1e9f, dz = 1e9f;
    if (ix == jx && iz == jz) return 0;
    if (ix < jx) dx = (float)(ix + 1) - p[0]; else if (ix > jx) dx = p[0] - (float)ix;
    if (iz < jz) dz = (float)(iz + 1) - p[2]; else if (iz > jz) dz = p[2] - (float)iz;
    n[0] = n[1] = n[2] = 0;
    if (dx <= dz) n[0] = ix < jx ? 1.0f : -1.0f, *depth = dx;
    else n[2] = iz < jz ? 1.0f : -1.0f, *depth = dz;
    return 1;
}
/* a point p under its square's floor that sits in a step up's side: between c's square and p's, across the side
   ip_rock gives, the floor is higher on p's side (more than half a step); then n and depth as ip_rock */
static int ip_stepface(const float p[3], const float c[3], float n[3], float *depth)
{
    if (!ip_rock(p, c, n, depth)) return 0;
    float bx = p[0] + n[0] * (*depth), bz = p[2] + n[2] * (*depth);   /* on the side */
    float hi = ip_floor_at(bx - n[0] * 0.01f, bz - n[2] * 0.01f), lo = ip_floor_at(bx + n[0] * 0.01f, bz + n[2] * 0.01f);
    return hi - lo > IP_STEP * 0.5f && hi - p[1] > 0.003f;
}
/* the body pushed out of the rock, the solid squares, and out of a step up's side (every hull point at R): the
   deepest on each side, again till none (a corner: one side, then the other) */
static void ip_unrock(IpBody *b, const float R[9])
{
    const IpShape *sh = b->sh;
    for (int pass = 0; pass < 8; pass++) {
        float push[3] = {0, 0, 0};
        for (int i = 0; i < sh->m->nh; i++) {
            float r[3], p[3], n[3], dep;
            ip_hullpt(sh, R, i, r);
            p[0] = b->P[0] + r[0], p[1] = b->P[1] + r[1], p[2] = b->P[2] + r[2];
            int face = (ip_solid_at(p[0], p[2]) && ip_rock(p, b->P, n, &dep)) ||
                       (ip_floor_at(p[0], p[2]) - p[1] > IP_STEP && b->on[i] != ip_square(p) && ip_stepface(p, b->P, n, &dep));
            if (!face) continue;
            dep += 0.001f;
            for (int k = 0; k < 3; k += 2)
                if (n[k] * dep > 0 ? n[k] * dep > push[k] : n[k] * dep < push[k]) push[k] = n[k] * dep;
        }
        if (push[0] == 0 && push[2] == 0) return;
        b->P[0] += push[0], b->P[2] += push[2];
    }
}
/* going to sleep: the last of the floor (lifted) and of the rock or a step's side (pushed off it) taken out */
static void ip_tidy(IpBody *b)
{
    const IpShape *sh = b->sh;
    float R[9];
    ip_q2m(b->q, R);
    for (int pass = 0; pass < 4; pass++) {
        float up = 0, push[3] = {0, 0, 0};
        for (int i = 0; i < sh->m->nh; i++) {
            float r[3], p[3], n[3], dep;
            ip_hullpt(sh, R, i, r);
            p[0] = b->P[0] + r[0], p[1] = b->P[1] + r[1], p[2] = b->P[2] + r[2];
            float d = ip_floor_at(p[0], p[2]) - p[1];
            if (d <= 0 && !ip_solid_at(p[0], p[2])) continue;
            int side = (ip_solid_at(p[0], p[2]) && ip_rock(p, b->P, n, &dep)) || (b->on[i] != ip_square(p) && ip_stepface(p, b->P, n, &dep));
            if (side) {
                dep += 0.001f;
                for (int k = 0; k < 3; k += 2)
                    if (n[k] * dep > 0 ? n[k] * dep > push[k] : n[k] * dep < push[k]) push[k] = n[k] * dep;
            } else if (d > up) up = d;
        }
        if (up == 0 && push[0] == 0 && push[2] == 0) return;
        b->P[0] += push[0], b->P[2] += push[2], b->P[1] += up;
    }
}

/* ---- the step: every body together ---- */
typedef struct { int a, b, bfix; float ra[3], rb[3], n[3], depth, jn; } IpContact;   /* b -1: the level; bfix: b asleep, held */
static IpContact ip_c[IP_MAXC];

/* a point p (world) in one of body B's boxes (grown by margin, tiles): the way out (n, across the nearest face that
   looks toward away, the direction the point's own item lies from B: a point deep in is never pushed through) and
   how deep (< 0: within the margin, not yet in); the deepest box's */
static int ip_in_boxes(const float p[3], const IpBody *B, const float RB[9], float n[3], float *depth, float margin, const float away[3])
{
    const IpModel *m = B->sh->m;
    float d[3], q[3], hl[3] = {0, 0, 0}, s = B->sh->s, deepest = -1e9f, mg = margin / s;
    int got = 0;
    d[0] = p[0] - B->P[0], d[1] = p[1] - B->P[1], d[2] = p[2] - B->P[2];
    ip_mtv(RB, d, q);
    q[0] /= s, q[1] /= s, q[2] /= s;
    if (away) ip_mtv(RB, away, hl);
    for (int b = 0; b < m->nb; b++) {
        const float *lo = m->box[b][0], *hi = m->box[b][1];
        if (q[0] <= lo[0] - mg || q[0] >= hi[0] + mg || q[1] <= lo[1] - mg || q[1] >= hi[1] + mg || q[2] <= lo[2] - mg || q[2] >= hi[2] + mg) continue;
        for (int pass = 0; pass < 2; pass++) {   /* the faces toward away; none: any */
            float best = 1e9f;
            int bf = -1;
            for (int f = 0; f < 6; f++) {
                int a = f >> 1;
                float sg = f & 1 ? 1.0f : -1.0f, dd = f & 1 ? hi[a] - q[a] : q[a] - lo[a];
                if (pass == 0 && away && sg * hl[a] < 0) continue;
                if (dd < best) best = dd, bf = f;
            }
            if (bf < 0) continue;
            if (best > deepest) {
                float e[3] = {0, 0, 0};
                e[bf >> 1] = bf & 1 ? 1.0f : -1.0f;
                ip_mv(RB, e, n), deepest = best, got = 1;
            }
            break;
        }
    }
    if (got) *depth = deepest * s;
    return got;
}
/* woken: a body asleep a while starts afresh; one woken again soon after (a pile still busy) keeps its time awake, so
   the harder damping past 2.5 s brings the whole pile to rest */
static void ip_wake(IpBody *b)
{
    if (b->mode != IP_ASLEEP) return;
    b->mode = IP_AWAKE, b->still = 0;
    if (ip_time - b->slept_at > 1.0) b->awake = 0;
}

/* the deepest of A's contact points in B's boxes (0: none), and its way out */
static float ip_pair_depth(const IpBody *A, const IpBody *B, float bn[3])
{
    float RA[9], RB[9], best = 0, away[3] = {A->P[0] - B->P[0], A->P[1] - B->P[1], A->P[2] - B->P[2]};
    ip_q2m(A->q, RA), ip_q2m(B->q, RB);
    for (int c = 0; c < A->sh->m->ncp; c++) {
        float a[3] = {A->sh->m->cp[c][0] * A->sh->s, A->sh->m->cp[c][1] * A->sh->s, A->sh->m->cp[c][2] * A->sh->s}, r[3], p[3], nn[3], dep;
        ip_mv(RA, a, r);
        p[0] = A->P[0] + r[0], p[1] = A->P[1] + r[1], p[2] = A->P[2] + r[2];
        if (ip_in_boxes(p, B, RB, nn, &dep, 0, away) && dep > best) best = dep, memcpy(bn, nn, 12);
    }
    return best;
}

/* something fell asleep: no resting item stays inside another. Of each pair still in each other the higher moves:
   sideways out when that keeps it near the game's position, else straight up (a pile grows, never spreads past its
   anchor); never into the rock. Slot order: the same every run */
static void ip_unoverlap(IpBody **L, int n)
{
    for (int pass = 0; pass < 64; pass++) {
        int moved = 0;
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++) {
                IpBody *A = L[i], *B = L[j];
                if (A->mode != IP_ASLEEP && B->mode != IP_ASLEEP) continue;   /* (both awake: the solver's) */
                float dx = A->P[0] - B->P[0], dy = A->P[1] - B->P[1], dz = A->P[2] - B->P[2];
                float rr = A->sh->m->rad * A->sh->s + B->sh->m->rad * B->sh->s;
                if (dx * dx + dy * dy + dz * dz > rr * rr) continue;
                float n1[3], n2[3], d1 = ip_pair_depth(A, B, n1), d2 = ip_pair_depth(B, A, n2);
                if (d1 <= 0.001f && d2 <= 0.001f) continue;
                IpBody *M = A->fresh != B->fresh ? (A->fresh ? A : B) : A->P[1] >= B->P[1] ? A : B;   /* the new one; else the higher */
                float bn[3], d = M == A ? d1 : d2, Rm[9];
                memcpy(bn, M == A ? n1 : n2, 12);
                if (d <= 0.001f) {   /* (only the other's points are in it: that way round, turned) */
                    IpBody *O = M == A ? B : A;
                    d = O == A ? d1 : d2;
                    for (int a = 0; a < 3; a++) bn[a] = -(O == A ? n1 : n2)[a];
                }
                float step = d + 0.001f, nx = M->P[0] + bn[0] * step - M->logic[0], nz = M->P[2] + bn[2] * step - M->logic[2];
                if (bn[1] > -0.3f && bn[1] < 0.7f && nx * nx + nz * nz <= IP_RMAX_PILE * IP_RMAX_PILE)
                    M->P[0] += bn[0] * step, M->P[2] += bn[2] * step, M->P[1] += bn[1] > 0 ? bn[1] * step : 0;
                else
                    M->P[1] += step < 0.004f ? 0.004f : step;
                ip_q2m(M->q, Rm), ip_unrock(M, Rm);
                moved = 1;
            }
        if (!moved) return;
    }
}

/* one step of h for the bodies L[0..n-1] (slot order); wake_asleep: sleeping ones touching are woken too (the
   settling of a level's items together) */
static void ip_step_all(IpBody **L, int n, float h, int wake_asleep)
{
    static float R[IP_SLOTS][9], lift[IP_SLOTS];
    int nc = 0, unover = 0;
    ip_time += h;
    for (int i = 0; i < n; i++) {
        IpBody *b = L[i];
        ip_q2m(b->q, R[i]);
        lift[i] = 0, b->touch = 0;
        if (b->mode == IP_AWAKE) b->v[1] -= IP_G * h;
    }
    /* the level */
    for (int i = 0; i < n; i++) {
        IpBody *b = L[i];
        if (b->mode != IP_AWAKE) continue;
        for (int j = 0; j < b->sh->m->nh && nc < IP_MAXC; j++) {
            float r[3], p[3], nn[3], dep;
            ip_hullpt(b->sh, R[i], j, r);
            p[0] = b->P[0] + r[0], p[1] = b->P[1] + r[1], p[2] = b->P[2] + r[2];
            float d = ip_floor_at(p[0], p[2]) - p[1];
            unsigned short sq = ip_square(p);
            if (d < -0.03f) b->on[j] = 0;
            /* in a solid square, or at a step up's side (deep under its floor, not resting on it): its side pushes */
            if ((ip_solid_at(p[0], p[2]) && ip_rock(p, b->P, nn, &dep)) || (d > IP_STEP && b->on[j] != sq && ip_stepface(p, b->P, nn, &dep))) {
                IpContact *k = &ip_c[nc++];
                k->a = i, k->b = -1, k->bfix = 0, memcpy(k->ra, r, 12), memcpy(k->n, nn, 12), k->depth = 0, k->jn = 0;
            } else if (d > -IP_SLOP) {   /* under the floor, or about to touch it (a step's lip too: it rests on the edge) */
                const float e = 0.03f;
                float gx = (ip_floor_at(p[0] + e, p[2]) - ip_floor_at(p[0] - e, p[2])) / (2 * e);
                float gz = (ip_floor_at(p[0], p[2] + e) - ip_floor_at(p[0], p[2] - e)) / (2 * e);
                if (fabsf(gx) > 3 || fabsf(gz) > 3) gx = gz = 0;   /* a step's edge, not a slope: up */
                float l = sqrtf(gx * gx + 1 + gz * gz);
                IpContact *k = &ip_c[nc++];
                if (d > 0) b->on[j] = sq;
                k->a = i, k->b = -1, k->bfix = 0, memcpy(k->ra, r, 12), k->n[0] = -gx / l, k->n[1] = 1 / l, k->n[2] = -gz / l, k->depth = d, k->jn = 0;
                if (d > lift[i]) lift[i] = d;
            }
        }
    }
    /* the other items: each pair once (lower slot first), at least one awake (or both, settling a level) */
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++) {
            IpBody *A = L[i], *B = L[j];
            if (A->mode != IP_AWAKE && B->mode != IP_AWAKE && !wake_asleep) continue;
            float dx = A->P[0] - B->P[0], dy = A->P[1] - B->P[1], dz = A->P[2] - B->P[2];
            float rr = A->sh->m->rad * A->sh->s + B->sh->m->rad * B->sh->s;
            if (dx * dx + dy * dy + dz * dz > rr * rr) continue;
            int found = 0;
            for (int side = 0; side < 2; side++) {   /* A's points in B's boxes, then B's in A's */
                IpBody *P = side ? B : A, *Q = side ? A : B;
                int pi = side ? j : i, qi = side ? i : j;
                for (int c = 0; c < P->sh->m->ncp && nc < IP_MAXC; c++) {
                    float a[3] = {P->sh->m->cp[c][0] * P->sh->s, P->sh->m->cp[c][1] * P->sh->s, P->sh->m->cp[c][2] * P->sh->s}, r[3], p[3], nn[3], dep;
                    ip_mv(R[pi], a, r);
                    p[0] = P->P[0] + r[0], p[1] = P->P[1] + r[1], p[2] = P->P[2] + r[2];
                    float away[3] = {P->P[0] - Q->P[0], P->P[1] - Q->P[1], P->P[2] - Q->P[2]};
                    if (!ip_in_boxes(p, Q, R[qi], nn, &dep, IP_SLOP, away)) continue;
                    IpContact *k = &ip_c[nc++];
                    k->a = pi, k->b = qi, k->bfix = 0, memcpy(k->ra, r, 12), memcpy(k->n, nn, 12), k->depth = dep, k->jn = 0;
                    k->rb[0] = p[0] - Q->P[0], k->rb[1] = p[1] - Q->P[1], k->rb[2] = p[2] - Q->P[2];
                    found = 1;
                }
            }
            if (found) {
                /* one asleep, the other only resting on it or brushing it: the sleeping one is held (it carries
                   what lies on it); a real hit, or deep in, wakes it */
                int hit = wake_asleep;
                for (int c = nc - 1; c >= 0 && (ip_c[c].a == i || ip_c[c].a == j) && (ip_c[c].b == i || ip_c[c].b == j); c--) {
                    IpContact *k = &ip_c[c];
                    IpBody *X = L[k->a], *Y = L[k->b];
                    float vx[3], vy[3];
                    ip_cross(X->w, k->ra, vx), ip_cross(Y->w, k->rb, vy);
                    for (int a = 0; a < 3; a++) vx[a] += X->v[a] - Y->v[a] - vy[a];
                    if (ip_dot(vx, k->n) < -0.15f || k->depth > 0.006f) hit = 1;
                }
                if (hit) ip_wake(A), ip_wake(B);
                for (int c = nc - 1; c >= 0 && (ip_c[c].a == i || ip_c[c].a == j) && (ip_c[c].b == i || ip_c[c].b == j); c--) {
                    IpContact *k = &ip_c[c];
                    if (L[k->b]->mode == IP_ASLEEP) k->bfix = 1;
                    if (L[k->a]->mode == IP_ASLEEP) {   /* (the sleeping one as the held side: the contact turned round) */
                        float t[3];
                        int x = k->a;
                        k->a = k->b, k->b = x, k->bfix = 1;
                        memcpy(t, k->ra, 12), memcpy(k->ra, k->rb, 12), memcpy(k->rb, t, 12);
                        for (int a = 0; a < 3; a++) k->n[a] = -k->n[a];
                    }
                }
                A->touch = B->touch = 1;
            }
        }
    /* the impulses: a few passes over the contacts */
    for (int it = 0; it < (n > 1 ? 12 : 6); it++)   /* (a pile: more passes, its weight carried down to the floor) */
        for (int c = 0; c < nc; c++) {
            IpContact *k = &ip_c[c];
            IpBody *A = L[k->a], *B = k->b >= 0 ? L[k->b] : NULL;
            float va[3], vb[3] = {0, 0, 0}, vr[3], t[3], rn[3], ira[3], irb[3] = {0, 0, 0}, x[3];
            if (A->mode != IP_AWAKE) continue;   /* (both asleep: nothing to do) */
            if (B && k->bfix) B = NULL;         /* held: it does not move, it carries */
            ip_cross(A->w, k->ra, va);
            for (int a = 0; a < 3; a++) va[a] += A->v[a];
            if (B) { ip_cross(B->w, k->rb, vb); for (int a = 0; a < 3; a++) vb[a] += B->v[a]; }
            for (int a = 0; a < 3; a++) vr[a] = va[a] - vb[a];
            float vn = ip_dot(vr, k->n);
            ip_cross(k->ra, k->n, rn), ip_iapply(A->sh, R[k->a], rn, ira), ip_cross(ira, k->ra, x);
            float kn = 1 + ip_dot(k->n, x);
            if (B) ip_cross(k->rb, k->n, rn), ip_iapply(B->sh, R[k->b], rn, irb), ip_cross(irb, k->rb, x), kn += 1 + ip_dot(k->n, x);
            float e = it == 0 && vn < -1.0f && k->depth >= 0 ? 0.25f : 0;   /* a little bounce from a real hit */
            float gap = k->depth < 0 ? -k->depth / h : 0;   /* (not yet touching: it may come that far this step) */
            float j = -((1 + e) * vn + gap) / kn, old = k->jn;
            k->jn = old + j < 0 ? 0 : old + j, j = k->jn - old;   /* (accumulated: never pulls) */
            for (int a = 0; a < 3; a++) A->v[a] += j * k->n[a], A->w[a] += j * ira[a];
            if (B) for (int a = 0; a < 3; a++) B->v[a] -= j * k->n[a], B->w[a] -= j * irb[a];
            /* friction along the sliding */
            ip_cross(A->w, k->ra, va);
            for (int a = 0; a < 3; a++) va[a] += A->v[a];
            if (B) { ip_cross(B->w, k->rb, vb); for (int a = 0; a < 3; a++) vb[a] += B->v[a]; }
            for (int a = 0; a < 3; a++) vr[a] = va[a] - vb[a];
            vn = ip_dot(vr, k->n);
            for (int a = 0; a < 3; a++) t[a] = vr[a] - vn * k->n[a];
            float vt = sqrtf(ip_dot(t, t));
            if (vt < 1e-6f) continue;
            for (int a = 0; a < 3; a++) t[a] /= vt;
            ip_cross(k->ra, t, rn), ip_iapply(A->sh, R[k->a], rn, ira), ip_cross(ira, k->ra, x);
            float kt = 1 + ip_dot(t, x);
            if (B) ip_cross(k->rb, t, rn), ip_iapply(B->sh, R[k->b], rn, irb), ip_cross(irb, k->rb, x), kt += 1 + ip_dot(t, x);
            float jt = -vt / kt, lim = IP_MU * k->jn;
            if (jt < -lim) jt = -lim;
            for (int a = 0; a < 3; a++) A->v[a] += jt * t[a], A->w[a] += jt * ira[a];
            if (B) for (int a = 0; a < 3; a++) B->v[a] -= jt * t[a], B->w[a] -= jt * irb[a];
        }
    /* out of each other, gently (each its half, never a jump) */
    for (int c = 0; c < nc; c++) {
        IpContact *k = &ip_c[c];
        if (k->b < 0 || k->depth <= 0 || L[k->a]->mode != IP_AWAKE) continue;
        float d = k->depth * 0.25f;
        if (d > 0.0015f) d = 0.0015f;
        if (k->bfix || L[k->b]->mode != IP_AWAKE) { for (int a = 0; a < 3; a++) L[k->a]->P[a] += k->n[a] * d * 2; continue; }
        /* the one the push lifts takes it all (the one under is never pressed into the floor) */
        if (k->n[1] > 0.3f) { for (int a = 0; a < 3; a++) L[k->a]->P[a] += k->n[a] * d * 2; continue; }
        if (k->n[1] < -0.3f) { for (int a = 0; a < 3; a++) L[k->b]->P[a] -= k->n[a] * d * 2; continue; }
        for (int a = 0; a < 3; a++) L[k->a]->P[a] += k->n[a] * d, L[k->b]->P[a] -= k->n[a] * d;
    }
    /* the move */
    for (int i = 0; i < n; i++) {
        IpBody *b = L[i];
        if (b->mode != IP_AWAKE) continue;
        int any = lift[i] > 0 || b->touch;
        for (int c = 0; c < nc && !any; c++) any = ip_c[c].a == i;
        if (any) {   /* touching: the air and the floor take a little of the motion (it comes to rest) */
            float dv = 1 - 1.5f * h, dw = 1 - 2.5f * h;
            for (int a = 0; a < 3; a++) b->v[a] *= dv, b->w[a] *= dw;
        }
        for (int a = 0; a < 3; a++) b->P[a] += b->v[a] * h;
        if (lift[i] > 0) b->P[1] += lift[i] * 0.5f < 0.003f ? lift[i] * 0.5f : 0.003f;   /* out of the floor, gently */
        ip_qstep(b->q, b->w, h);
        /* kept near the game's position (further on a pile) */
        float lim = b->touch ? IP_RMAX_PILE : IP_RMAX;
        float dx = b->P[0] - b->logic[0], dz = b->P[2] - b->logic[2], dl = sqrtf(dx * dx + dz * dz);
        if (dl > lim) {
            float kk = lim / dl, nx = dx / dl, nz = dz / dl, out = b->v[0] * nx + b->v[2] * nz;
            b->P[0] = b->logic[0] + dx * kk, b->P[2] = b->logic[2] + dz * kk;
            if (out > 0) b->v[0] -= out * nx, b->v[2] -= out * nz;
        }
        float Rn[9];
        ip_q2m(b->q, Rn);
        ip_unrock(b, Rn);   /* never in the rock: before all else */
        /* the rest: damped harder past 2.5 s awake; asleep after a still while */
        if (b->awake > 2.5f) {
            float k = 1 - h * 6 * (b->awake - 2.5f);
            if (k < 0.5f) k = 0.5f;
            for (int a = 0; a < 3; a++) b->v[a] *= a == 1 && b->v[1] < 0 ? 1 : k, b->w[a] *= k;
        }
        b->awake += h;
        float sv = ip_dot(b->v, b->v), sw = ip_dot(b->w, b->w);
        if (sv < 0.04f * 0.04f && sw < 0.6f * 0.6f) b->still += h;
        else b->still = 0;
        if (b->still > 0.4f || (b->awake > 4.5f && sv < 0.5f * 0.5f)) {   /* (still a while; or rocking slowly, past 4.5 s) */
            b->mode = IP_ASLEEP, memset(b->v, 0, 12), memset(b->w, 0, 12), b->slept_at = ip_time;
            ip_tidy(b);
            if (n > 1) unover = 1;
        }
    }
    if (unover) ip_unoverlap(L, n);
}
static int ip_any_awake(IpBody **L, int n)
{
    for (int i = 0; i < n; i++) if (L[i]->mode == IP_AWAKE) return 1;
    return 0;
}

/* the pose an item is first given: lying along its heading (the old look), a small tilt of its own so it settles
   on a face of its own shape; then (settle) simulated alone until it rests */
static void ip_spawn(IpBody *b, int slot, int item, const float logic[3], int heading, const IpShape *sh, int settle, float drop)
{
    unsigned r = ip_hash((unsigned)slot * 977u + (unsigned)item);
    float a = (float)heading * 0.785398f, R[9];
    float yaw[4] = {cosf(a * 0.5f), 0, sinf(a * 0.5f), 0};
    float tx = ip_rnd(&r) * 0.18f, tz = ip_rnd(&r) * 0.18f;
    float tilt[4] = {1, tx * 0.5f, 0, tz * 0.5f};
    memset(b, 0, sizeof *b);
    b->item = item, b->s = sh->s, b->sh = sh;
    ip_qnorm(tilt), ip_qmul(yaw, tilt, b->q);
    memcpy(b->logic, logic, 12);
    ip_q2m(b->q, R);
    b->P[0] = logic[0], b->P[2] = logic[2];
    b->P[1] = ip_floor_at(logic[0], logic[2]) + ip_low(sh, R) + 0.01f + drop;
    if (logic[1] > b->P[1] - ip_low(sh, R)) b->P[1] = logic[1] + ip_low(sh, R);   /* (on a table: the game's height) */
    b->mode = IP_AWAKE;
    ip_unrock(b, R);   /* (beside a wall: out of the rock from the first frame) */
    if (drop > 0) b->w[0] = ip_rnd(&r) * 3, b->w[1] = ip_rnd(&r) * 2, b->w[2] = ip_rnd(&r) * 3;
    if (settle) {
        IpBody *one = b;
        for (int i = 0; i < 240 * 4 && b->mode == IP_AWAKE; i++) ip_step_all(&one, 1, IP_H, 0);
        if (b->mode != IP_ASLEEP) b->mode = IP_ASLEEP, memset(b->v, 0, 12), memset(b->w, 0, 12), ip_tidy(b);
    }
    memcpy(b->Pp, b->P, 12), memcpy(b->qp, b->q, 16);
}

/* ---- the frame's interface (world.c) ---- */
static void ip_world(void *ctx, IpFloorFn f, IpSolidFn s) { ip_ctx = ctx, ip_floor = f, ip_solid = s; }
/* the level changed (or the switch came on): everything forgotten; the next frame's items settle at once, alone and
   then together (no rain of things, no item in another) */
static void ip_reset(void) { memset(ip_body, 0, sizeof ip_body), ip_loading = 1, ip_posed = 0, ip_acc = 0, ip_joint = 0, ip_unover_new = 0, ip_time = 0; }
/* item's shape is about to go (its model read again): its bodies go with it, placed anew when next drawn */
static inline void ip_forget(int item)
{
    for (int s = 0; s < IP_SLOTS; s++)
        if (ip_body[s].mode != IP_NONE && ip_body[s].item == item) memset(&ip_body[s], 0, sizeof ip_body[s]);
}
/* the bodies drawn last frame, in slot order (flying ones apart) */
static int ip_live(IpBody **L, int fly)
{
    int n = 0;
    for (int s = 0; s < IP_SLOTS; s++) {
        IpBody *b = &ip_body[s];
        if (b->mode == IP_NONE || b->seen != ip_frame_no || !b->sh) continue;
        if ((b->mode == IP_FLY) == (fly != 0)) L[n++] = b;
    }
    return n;
}
/* a new frame of dt seconds: last frame's bodies move on (drawn with ip_pose after) */
static void ip_tick(float dt)
{
    static IpBody *L[IP_SLOTS];
    int n;
    if (ip_posed) ip_loading = 0;
    ip_posed = 0;
    dt = dt < 0 ? 0 : dt > 0.05f ? 0.05f : dt;
    if (ip_frame_no) {
        n = ip_live(L, 0);
        for (int i = 0; i < n; i++) memcpy(L[i]->Pp, L[i]->P, 12), memcpy(L[i]->qp, L[i]->q, 16);
        if (ip_joint) {   /* a level's items, each settled alone: now together, at once (up to 4 s of steps) */
            ip_step_all(L, n, IP_H, 1);
            for (int i = 0; i < 240 * 4 && ip_any_awake(L, n); i++) ip_step_all(L, n, IP_H, 0);
            for (int i = 0; i < n; i++)
                if (L[i]->mode == IP_AWAKE) L[i]->mode = IP_ASLEEP, memset(L[i]->v, 0, 12), memset(L[i]->w, 0, 12), ip_tidy(L[i]);
            ip_unoverlap(L, n);
            for (int i = 0; i < n; i++) L[i]->fresh = 0, memcpy(L[i]->Pp, L[i]->P, 12), memcpy(L[i]->qp, L[i]->q, 16);
            ip_joint = 0, ip_acc = 0, ip_unover_new = 0;
        } else {
            /* (review) one come into range: out of the others, no steps (what lies or moves near stays as it is) */
            if (ip_unover_new) {
                ip_unoverlap(L, n), ip_unover_new = 0;
                for (int i = 0; i < n; i++) L[i]->fresh = 0, memcpy(L[i]->Pp, L[i]->P, 12), memcpy(L[i]->qp, L[i]->q, 16);   /* (no smear) */
            }
            int steps;
            ip_acc += dt;
            steps = (int)(ip_acc / IP_H + 1e-4f);
            ip_acc -= (float)steps * IP_H;
            if (steps > 24) steps = 24, ip_acc = 0;   /* (a long frame: the rest dropped) */
            if (ip_any_awake(L, n))
                for (int s = 0; s < steps; s++) ip_step_all(L, n, IP_H, 0);
        }
        /* the flying ones: after the game's position, eased, turning; let lie 0.15 s, they fall from there */
        n = ip_live(L, 1);
        for (int i = 0; i < n; i++) {
            IpBody *b = L[i];
            float R0[9], t[3] = {b->logic[0], b->logic[1], b->logic[2]};
            memcpy(b->Pp, b->P, 12), memcpy(b->qp, b->q, 16);
            ip_q2m(b->q, R0);
            float fl = ip_floor_at(t[0], t[2]) + ip_low(b->sh, R0);
            if (t[1] < fl) t[1] = fl;
            float f = 1 - expf(-25 * dt);
            for (int a = 0; a < 3; a++) b->P[a] += (t[a] - b->P[a]) * f;
            ip_qstep(b->q, b->w, dt);
            ip_q2m(b->q, R0), ip_unrock(b, R0);
            b->still += dt;
            if (b->still > 0.15f) {
                float sp = sqrtf(ip_dot(b->flyv, b->flyv)), lim = sp > 4 ? 4 / sp : 1;
                for (int a = 0; a < 3; a++) b->v[a] = b->flyv[a] * lim;
                b->mode = IP_AWAKE, b->still = 0, b->awake = 0;
            }
        }
    }
    ip_frame_no++;
    ip_dt = dt;
}
/* item (slot: its object index) at the game's position logic, its heading, this frame: the pose to draw it in
   (P, R) and last frame's (Pp, Rp). A new one is placed; one the game moved flies */
static void ip_pose(int slot, int item, const float logic[3], int heading, const IpShape *sh,
                    float P[3], float R[9], float Pp[3], float Rp[9])
{
    IpBody *b = &ip_body[slot & (IP_SLOTS - 1)];
    int known = b->mode != IP_NONE && b->item == item && b->seen + 1 >= ip_frame_no;
    float dl[3] = {logic[0] - b->logic[0], logic[1] - b->logic[1], logic[2] - b->logic[2]};
    float d2 = ip_dot(dl, dl);
    ip_posed = 1;
    if (!known || d2 > 1.5f * 1.5f) {
        /* new here: at a level's load (or the switch on, or teleported) it lies as it settles (together with the
           rest next frame); else it is dropped now: from a little above (on the floor) or as it flies (in the air) */
        float fy = ip_floor_at(logic[0], logic[2]);
        int air = !ip_loading && (known || ip_settle_new) && logic[1] > fy + 0.06f;   /* (come into range flying: flies on) */
        int settle = ip_loading || known || (ip_settle_new && !air);
        ip_spawn(b, slot, item, logic, heading, sh, settle, settle ? 0 : 0.22f);
        if (ip_loading) ip_joint = 1;
        else if (ip_settle_new && !air) ip_unover_new = 1, b->fresh = 1;
        if (air) b->mode = IP_FLY;
    } else if (d2 > 1e-8f) {
        /* the game moved it: it flies (follows the game, tumbling) */
        float k = b->mode == IP_FLY && b->still > ip_dt ? b->still : ip_dt;
        if (k < 1e-3f) k = 1e-3f;
        for (int a = 0; a < 3; a++) b->flyv[a] = dl[a] / k;
        if (b->mode != IP_FLY && ip_dot(b->w, b->w) < 4) {
            unsigned r = ip_hash((unsigned)slot * 31u + ip_frame_no);
            b->w[0] = ip_rnd(&r) * 9, b->w[1] = ip_rnd(&r) * 4, b->w[2] = ip_rnd(&r) * 9;
        }
        b->mode = IP_FLY, b->still = 0;
        memcpy(b->logic, logic, 12);
    }
    int reshaped = b->sh && b->sh != sh;   /* (another mesh drawn for it: the textured set's female one, the Esc row) */
    b->sh = sh;
    if ((reshaped || sh->s != b->s) && b->mode == IP_ASLEEP) b->mode = IP_AWAKE, b->s = sh->s, b->still = 0, b->awake = 0;   /* resized: settles again */
    b->seen = ip_frame_no;
    memcpy(P, b->P, 12), ip_q2m(b->q, R);
    memcpy(Pp, b->Pp, 12), ip_q2m(b->qp, Rp);
}
/* (the pointer, uwview.c) slot's drawn body this frame: its centre and its reach (radius, tiles); 0 when it has none */
static inline int ip_drawn(int slot, int item, float c[3], float *radius)
{
    const IpBody *b = &ip_body[slot & (IP_SLOTS - 1)];
    if (!ip_frame_no || b->mode == IP_NONE || !b->sh || b->item != item || b->seen != ip_frame_no) return 0;   /* (posed this frame) */
    memcpy(c, b->P, 12), *radius = b->sh->m->rad * b->sh->s;
    return 1;
}
#endif

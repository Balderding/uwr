/* uweax.c: the classic EAX rooms (uweax.h). The presets' numbers are OpenAL Soft's (include\AL\efx-presets.h,
   1.25.2; LGPL, credited in THIRD-PARTY-NOTICES.md), in its field order with the pans left out. */
#include "uweax.h"
#include "uwacmat.h"
#include <stddef.h>

/* the ids, in the table's order */
enum {
    P_GENERIC, P_CASTLE_ALCOVE, P_CASTLE_CUPBOARD, P_STONEROOM, P_CAVE, P_STONECORRIDOR, P_CASTLE_LONGPASSAGE,
    P_CASTLE_HALL, P_CHAPEL, P_DOME_TOMB, P_SMALLWATERROOM, P_SEWERPIPE, P_WOODEN_SMALLROOM, P_WOODEN_MEDIUMROOM,
    P_COUNT
};

/*                     density  diffus   gain     gainhf   gainlf   decay    hfratio  lfratio  reflg    reflde   lateg    latede   echot    echod    modt     modd     airhf    hfref       lfref     rolloff  hflim */
static const UweaxPreset presets[P_COUNT] = {
    {"GENERIC",            1.0000f, 1.0000f, 0.3162f, 0.8913f, 1.0000f, 1.4900f, 0.8300f, 1.0000f, 0.0500f, 0.0070f, 1.2589f, 0.0110f, 0.2500f, 0.0000f, 0.2500f, 0.0000f, 0.9943f, 5000.0000f, 250.0000f, 0.0000f, 1},
    {"CASTLE_ALCOVE",      1.0000f, 0.8900f, 0.3162f, 0.5012f, 0.1000f, 1.6400f, 0.8700f, 0.3100f, 1.0000f, 0.0070f, 1.4125f, 0.0340f, 0.1380f, 0.0800f, 0.2500f, 0.0000f, 0.9943f, 5168.6001f, 139.5000f, 0.0000f, 1},
    {"CASTLE_CUPBOARD",    1.0000f, 0.8900f, 0.3162f, 0.2818f, 0.1000f, 0.6700f, 0.8700f, 0.3100f, 1.4125f, 0.0100f, 3.5481f, 0.0070f, 0.1380f, 0.0800f, 0.2500f, 0.0000f, 0.9943f, 5168.6001f, 139.5000f, 0.0000f, 1},
    {"STONEROOM",          1.0000f, 1.0000f, 0.3162f, 0.7079f, 1.0000f, 2.3100f, 0.6400f, 1.0000f, 0.4411f, 0.0120f, 1.1003f, 0.0170f, 0.2500f, 0.0000f, 0.2500f, 0.0000f, 0.9943f, 5000.0000f, 250.0000f, 0.0000f, 1},
    {"CAVE",               1.0000f, 1.0000f, 0.3162f, 1.0000f, 1.0000f, 2.9100f, 1.3000f, 1.0000f, 0.5000f, 0.0150f, 0.7063f, 0.0220f, 0.2500f, 0.0000f, 0.2500f, 0.0000f, 0.9943f, 5000.0000f, 250.0000f, 0.0000f, 0},
    {"STONECORRIDOR",      1.0000f, 1.0000f, 0.3162f, 0.7612f, 1.0000f, 2.7000f, 0.7900f, 1.0000f, 0.2472f, 0.0130f, 1.5758f, 0.0200f, 0.2500f, 0.0000f, 0.2500f, 0.0000f, 0.9943f, 5000.0000f, 250.0000f, 0.0000f, 1},
    {"CASTLE_LONGPASSAGE", 1.0000f, 0.8900f, 0.3162f, 0.3981f, 0.1000f, 3.4200f, 0.8300f, 0.3100f, 0.8913f, 0.0070f, 1.4125f, 0.0230f, 0.1380f, 0.0800f, 0.2500f, 0.0000f, 0.9943f, 5168.6001f, 139.5000f, 0.0000f, 1},
    {"CASTLE_HALL",        1.0000f, 0.8100f, 0.3162f, 0.2818f, 0.1778f, 3.1400f, 0.7900f, 0.6200f, 0.1778f, 0.0560f, 1.1220f, 0.0240f, 0.2500f, 0.0000f, 0.2500f, 0.0000f, 0.9943f, 5168.6001f, 139.5000f, 0.0000f, 1},
    {"CHAPEL",             1.0000f, 0.8400f, 0.3162f, 0.5623f, 1.0000f, 4.6200f, 0.6400f, 1.2300f, 0.4467f, 0.0320f, 0.7943f, 0.0490f, 0.2500f, 0.0000f, 0.2500f, 0.1100f, 0.9943f, 5000.0000f, 250.0000f, 0.0000f, 1},
    {"DOME_TOMB",          1.0000f, 0.7900f, 0.3162f, 0.3548f, 0.2239f, 4.1800f, 0.2100f, 0.1000f, 0.3868f, 0.0300f, 1.6788f, 0.0220f, 0.1770f, 0.1900f, 0.2500f, 0.0000f, 0.9943f, 2854.3999f,  20.0000f, 0.0000f, 0},
    {"SMALLWATERROOM",     1.0000f, 0.7000f, 0.3162f, 0.4477f, 1.0000f, 1.5100f, 1.2500f, 1.1400f, 0.8913f, 0.0200f, 1.4125f, 0.0300f, 0.1790f, 0.1500f, 0.8950f, 0.1900f, 0.9920f, 5000.0000f, 250.0000f, 0.0000f, 0},
    {"SEWERPIPE",          0.3071f, 0.8000f, 0.3162f, 0.3162f, 1.0000f, 2.8100f, 0.1400f, 1.0000f, 1.6387f, 0.0140f, 3.2471f, 0.0210f, 0.2500f, 0.0000f, 0.2500f, 0.0000f, 0.9943f, 5000.0000f, 250.0000f, 0.0000f, 1},
    {"WOODEN_SMALLROOM",   1.0000f, 1.0000f, 0.3162f, 0.1122f, 0.3162f, 0.7900f, 0.3200f, 0.8700f, 1.0000f, 0.0320f, 0.8913f, 0.0290f, 0.2500f, 0.0000f, 0.2500f, 0.0000f, 0.9943f, 4705.0000f,  99.6000f, 0.0000f, 1},
    {"WOODEN_MEDIUMROOM",  1.0000f, 1.0000f, 0.3162f, 0.1000f, 0.2818f, 1.4700f, 0.4200f, 0.8200f, 0.8913f, 0.0490f, 0.8913f, 0.0290f, 0.2500f, 0.0000f, 0.2500f, 0.0000f, 0.9943f, 4705.0000f,  99.6000f, 0.0000f, 1},
};

const UweaxPreset UWEAX_GENERIC =
    {"GENERIC",            1.0000f, 1.0000f, 0.3162f, 0.8913f, 1.0000f, 1.4900f, 0.8300f, 1.0000f, 0.0500f, 0.0070f, 1.2589f, 0.0110f, 0.2500f, 0.0000f, 0.2500f, 0.0000f, 0.9943f, 5000.0000f, 250.0000f, 0.0000f, 1};

int uweax_count(void) { return P_COUNT; }

const UweaxPreset *uweax_get(int id) { return id >= 0 && id < P_COUNT ? &presets[id] : NULL; }

static int same_name(const char *a, const char *b)   /* case-insensitive, ASCII */
{
    for (;; a++, b++) {
        int x = (unsigned char)*a, y = (unsigned char)*b;
        if (x >= 'A' && x <= 'Z') x += 32;
        if (y >= 'A' && y <= 'Z') y += 32;
        if (x != y) return 0;
        if (!x) return 1;
    }
}

int uweax_class_of(const char *mat_name)
{
    static const struct { const char *name; int cls; } names[] = {
        {"rock", UWEAX_ROCK}, {"dirt", UWEAX_ROCK},
        {"stone", UWEAX_DRESSED}, {"brick", UWEAX_DRESSED}, {"marble", UWEAX_DRESSED}, {"plaster", UWEAX_DRESSED},
        {"metal", UWEAX_DRESSED},
        {"wood", UWEAX_WOOD},
        {"water", UWEAX_WATER}, {"lava", UWEAX_WATER},
    };
    if (!mat_name) return -1;
    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++)
        if (same_name(mat_name, names[i].name)) return names[i].cls;
    return -1;
}

/* the size limits (metres of mean free path, seconds of mid ring time): the plan's starting points */
#define SMALL_MFP    2.5f
#define TINY_MFP     1.5f
#define LARGE_MFP    6.0f
#define LARGE_RT60   2.0f
#define VLARGE_MFP  10.0f
#define TOMB_RT60    4.0f
#define PASSAGE_X    3.0f    /* (the shape, 2026-12-03) a passage: its long way at least 3 times its short */
#define PASSAGE_W    4.0f    /* ... and its short way under 4 m (UW's corridors: one square, 2.4 m) */
#define TALL_M       6.0f    /* a tall room: floor to ceiling, metres */

int uweax_passage(const UwaRoom *r)
{
    return r && r->wide_m > 0 && r->wide_m < PASSAGE_W && r->long_m >= PASSAGE_X * r->wide_m;
}

int uweax_choose(const UwaRoom *r, int *cls, int shape)
{
    int share[UWEAX_NCLASS] = {0}, floor_all = 0, floor_water = 0, main = -1;
    if (cls) *cls = -1;
    if (!r || r->hits <= 0) return P_GENERIC;
    /* (the review: the Earlier material table, acoustics-2026-11-14.txt, has no "rock": every rock surface is its
       "stone" there, so with no rock preset loaded stone counts as rock, else a cave would be a castle hall) */
    int have_rock = 0;
    for (int m = 0, n = uwacmat_count(); m < n && !have_rock; m++) {
        const UwaMaterial *mat = uwacmat_get(m);
        have_rock = mat && uweax_class_of(mat->name) == UWEAX_ROCK && same_name(mat->name, "rock");
    }
    for (int m = 0; m < UWAC_ROOM_MATS; m++) {
        if (!r->first_mat[m] && !r->first_floor[m]) continue;
        const UwaMaterial *mat = uwacmat_get(m);
        int c = uweax_class_of(mat ? mat->name : NULL);
        if (!have_rock && mat && same_name(mat->name, "stone")) c = UWEAX_ROCK;
        floor_all += r->first_floor[m];
        if (c < 0) continue;
        share[c] += r->first_mat[m];
        if (c == UWEAX_WATER) floor_water += r->first_floor[m];
    }
    for (int c = 0; c < UWEAX_NCLASS; c++)
        if (share[c] > 0 && (main < 0 || share[c] > share[main])) main = c;
    if (floor_all > 0 && floor_water * 3 >= floor_all) main = UWEAX_WATER;   /* much water: a third of the floor */
    if (cls) *cls = main;
    if (main < 0) return P_GENERIC;

    float mfp = r->mfp_m, rt = r->rt60[1];
    int small = mfp < SMALL_MFP, vlarge = mfp > VLARGE_MFP, large = vlarge || mfp > LARGE_MFP || rt > LARGE_RT60;
    if (shape && uweax_passage(r)) {   /* (the shape: a passage sounds as one, whatever its size) */
        if (main == UWEAX_ROCK) return P_STONECORRIDOR;
        if (main == UWEAX_DRESSED) return P_CASTLE_LONGPASSAGE;
        if (main == UWEAX_WATER) return P_SEWERPIPE;
    }
    if (shape && main == UWEAX_DRESSED && !small && r->up_m >= TALL_M) {   /* (a tall dressed room: one size up) */
        if (large) vlarge = 1;
        large = 1;
    }
    switch (main) {
    case UWEAX_ROCK:
        if (small) return mfp < TINY_MFP ? P_CASTLE_CUPBOARD : P_CASTLE_ALCOVE;
        return large ? P_CAVE : P_STONEROOM;
    case UWEAX_DRESSED:
        if (small) return P_CASTLE_ALCOVE;
        if (vlarge) return rt > TOMB_RT60 ? P_DOME_TOMB : P_CHAPEL;
        return large ? P_CASTLE_HALL : P_STONEROOM;
    case UWEAX_WATER:
        return small ? P_SEWERPIPE : P_SMALLWATERROOM;
    case UWEAX_WOOD:
        return small ? P_WOODEN_SMALLROOM : P_WOODEN_MEDIUMROOM;
    }
    return P_GENERIC;
}

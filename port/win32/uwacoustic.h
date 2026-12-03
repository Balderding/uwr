/* uwacoustic.h: our sound rays over the level's tile grid (docs\superpowers\plans\2026-11-14-acoustics-ours.md, Tasks 3
   and 4): what a ray hits, how the room round a point rings, and how much of a sound reaches the listener past rock
   and shut doors. Presentation only: nothing here is read by the game. Plain C, no OpenAL, no DLL:
   tests\uwacoustic_test.c runs it alone (tools\fxcheck.py acoustics).

   Space: the renderer's (x east, y up, z north; one tile = 1.0; a floor at height * 0.25, the ceiling at 4.0).
   Distances are tiles; uwac_grid's tile_m (metres a tile) turns them into metres for the room's times.
   Materials are preset indices of uwacmat.h (uwacmat_get). */
#ifndef UWACOUSTIC_H
#define UWACOUSTIC_H
#include "uwacmat.h"

/* a tile's type: src\level.h's T_* (the same numbers) */
enum { UWAT_SOLID, UWAT_OPEN, UWAT_DIAG_SE, UWAT_DIAG_SW, UWAT_DIAG_NE, UWAT_DIAG_NW, UWAT_SLOPE_N, UWAT_SLOPE_S, UWAT_SLOPE_E, UWAT_SLOPE_W };

typedef struct { unsigned char type, height, wall_mat, floor_mat; } UwaTile;   /* mats: preset indices */
typedef struct { int id, tx, tz, heading, mat, shut, bars; } UwaDoor;   /* bars: a portcullis (2026-11-30) */
typedef struct { float lo[3], hi[3]; int mat; } UwaBox;   /* a thing standing in the level (a table, a pillar): its box in tiles, its preset */
typedef struct { float dist; int mat, kind; float n[3]; int door; } UwaHit;   /* door: 1 + the door hit (kind UWA_DOOR), else 0 */   /* kind UWA_* (uwacmat.h); dist in tiles; n the
                                                                     surface's unit normal, toward the ray's side */
#define UWAC_ROOM_MATS 32   /* the presets a room counts its first hits on (a higher index is not counted) */
typedef struct { float rt60[3], mfp_m, first_m; int hits; int first_mat[UWAC_ROOM_MATS], first_floor[UWAC_ROOM_MATS];
                 float long_m, wide_m, up_m, open; } UwaRoom;   /* (2026-12-03, the room's shape for the classic EAX
                 rooms) the longest and the shortest way across through the point (metres, from the level first rays
                 in 8 compass bins; 0 when a bin had none), floor to ceiling, the share of first rays that left */   /* seconds, low / mid / high; the room's mean
                                                                     free path, and the mean distance from the point
                                                                     to the first surface (the early echoes' delay),
                                                                     in metres; hits: the 64 first rays that hit;
                                                                     first_mat / first_floor: the first hits by
                                                                     material, all and floor only (2026-12-02,
                                                                     classic EAX rooms) */

void uwac_grid(const UwaTile t[64 * 64], int ceil_mat, float tile_m);   /* [z * 64 + x]; copied */
void uwac_doors(const UwaDoor *d, int n);                               /* copied (128 at most); only shut ones stop a ray */
void uwac_tile_m(float tile_m);                                         /* the metres a tile, changed alone */
/* the dials: the room probe's rays (64) and the legs each is followed for (12), how far a leg may go (16 tiles), how
   far the way round a corner may be (12 tiles) */
void uwac_tune(int rays, int legs, float reach, float way);
void uwac_frames(int on);     /* 1 (as it comes): a door's frame stands for a ray, its opening half a tile wide and 13/16 high */
/* the things standing in the level (copied, 256 at most): a ray stops on a box as on a wall of its material.
   uwac_things_on(0): they are not there for a ray (the Esc menu's "Furniture in the sound"). */
void uwac_things(const UwaBox *b, int n);
void uwac_things_on(int on);
void uwac_lift(float p[3]);   /* a thing's foot lifted 0.3 tile off its floor, kept under the ceiling */
void uwac_lift_by(float p[3], float above);   /* the same, at least `above` tiles off its floor */

/* a ray from o along dir (any length but 0), max tiles long: 1 and *hit when it hits, 0 when nothing within max, -1
   when o is not in open air (in rock, under the floor, above the ceiling, outside the map). It hits the floor, the
   ceiling, a wall on entering rock or a tile whose floor is above the ray there (the entered tile's wall material),
   a diagonal tile's wall across it, and a shut door: a plane across the middle of its tile, wall to wall and floor
   to ceiling (heading 0 / 4: spanning x; 2 / 6: spanning z). Outside the 64 x 64 grid is rock. */
int uwac_ray(const float o[3], const float dir[3], float max, UwaHit *hit);

/* the room round a point: 64 rays (a Fibonacci sphere), 16 tiles a leg at most, each scattered on from where it hits
   (a rough surface's cosine law, the same way every time) for 12 legs or until it leaves. The mean free path is the
   mean leg from the third on (the room's own, 4 V / S, wherever the point stands in it), the absorption the mean over
   every surface hit; Sabine's RT60 = 0.161 (V / S) / a. A leg that hits nothing within 16 tiles ends the ray as an
   open surface (absorb 1). 1 and *out; 0 when at is not in open air. */
int uwac_room(const float at[3], UwaRoom *out);

/* how much of a sound at `from` reaches `to`, by band (low, mid, high; 1: all of it): 1 always. Nine rays from `to`:
   one to the source and eight to the corners of a cube 0.3 tile round it (those of them in open air). A ray is 1
   when clear; through a shut door, the door's gain (a wooden one 0.006 / 0.002 / 0.0005, other materials by their
   transmit against wood's: uwac_door_muffle); through an open door's opening (with the frames), 0.50 / 0.32 / 0.18;
   through rock, a floor or the ceiling, 0. The mean over the rays (with uwac_solid(0), never under
   {0.15, 0.10, 0.03}, as before 2026-11-29). A door in the source's own tile does not count (a door's own creak is
   not behind the door), nor an open one in the listener's. A source within 0.1 tile of `to`, or either point not in
   open air: {1, 1, 1}. */
int uwac_path(const float from[3], const float to[3], float gain[3]);
/* (2026-11-29, the Esc menu) uwac_solid: 1 (as it comes) rock with no way round lets nothing through, 0 the old
   floor above. uwac_door_muffle: a wooden shut door's muffling and an open door's, in dB down (46 and 8 as they
   come; 0 none); the open door's is also the way round a corner's (uwac_path_round). shut_down_db is the solid
   doors' (iron, stone) since 2026-11-30.
   uwac_door_kinds (2026-11-30, the user: "wooden doors should let through a little more sound as they are made of
   gapped wood planks ... [the] portcullis shouldn't block much either"): a shut plank door's muffling (a door of the
   "wood" preset; 11 dB as it comes, its gaps letting the highs by more than a solid door does) and a shut
   portcullis's (3 dB: open bars; a way round may pass it). The user's word (2026-11-30): "plank doors would muffle
   more than porticles by probably 60%": a plank door lets by 40% of what a portcullis does, 8 dB more. 0 for
   either: that door muffled as a solid one, as before 2026-11-30.
   uwac_door_ours: 1 when that shut door's sound is ours alone (a plank door or a portcullis whose row is on), so
   Steam Audio's mesh leaves its leaf out (its wood preset would hold a plank door at -23 to -46 dB). */
void uwac_solid(int on);
void uwac_door_muffle(float shut_down_db, float open_down_db);
void uwac_door_kinds(float plank_down_db, float bars_down_db);
int uwac_door_ours(const UwaDoor *d);

/* (2026-11-30, the user: "We should be using rays to tell the game how much of the sound is actually getting there
   not a blanket db reduction") uwac_rays: 1 (as it comes) the Esc menu's "How sound gets through: Rays": each ray
   times what each face it crosses lets through (the materials' "through": a rock tile two faces, a door's leaf
   one), a portcullis its bars, an open doorway air round its frame, uwac_path over 33 rays through a ball round
   the source, and uwac_path_round's way round a corner diffraction from the geometry (Maekawa, by band, and the
   longer way's spread); none of the door rows' numbers. 0: Set levels, as before. uwac_bars_hit / uwac_bar_layout:
   the portcullis's bars, for Steam Audio's scene (uwsteam.c) to be the same bars. */
void uwac_rays(int on);
int uwac_rays_on(void);
int uwac_bars_hit(float ua, float ub, float upa, float upb);
int uwac_bar_layout(float u0, float u1, float *upright, int max, float cross[3], float *width, float *deep);

/* Task 5, sound round corners: the way a sound takes from `from` to `to` when rock stands on the straight line, as a
   person would walk it: over the open tiles (8 neighbours, a diagonal step only when both tiles beside it are open),
   not through a shut door (but a sound made in a shut door's own tile leaves it; uwac_door_hear's way passes one), not up a step of more than 4
   height steps (a wall to the sound that comes from below it), 12 tiles at most. The walked tiles less the straight
   ones (both between the tiles' middles); -1 when there is no way within 12. */
float uwac_detour(const float from[3], const float to[3]);
/* where that sound seems to come from at `to`: the last place on its way that `to` sees in a straight line (the
   opening it comes through), a tile's middle at to's height. 1 and *out; 0 when there is no way (out untouched). */
int uwac_waypoint(const float from[3], const float to[3], float out[3]);
/* uwac_path with the way round: when the middle band is under 0.5 and there is a way, each band is at least the open
   door's {0.50, 0.32, 0.18} * (1 - detour / 4) (nothing beyond a detour of 4 tiles). 1 when the way raised it, else 0. */
int uwac_path_round(const float from[3], const float to[3], float gain[3]);
/* (2026-11-30 evening) with the rays: 1 (as it comes) the way round's extra length pulled tight round the corners'
   edges for Maekawa; 0 the walked way's tile-middle length, as before */
void uwac_corner_taut(int on);

/* (2026-11-30, step 2 of work\steps\PLAN-rays-paths.md) the ways a sound at `from` reaches `to` as our rays find them,
   for the log (UWPORT_PATH_LOG) and the checks: nothing heard changes. At most max into out; the count.
   - UWAP_DIRECT the straight line (clear, or through rock), or UWAP_LEAF through a shut door's leaf on it: its
     gains uwac_path's, heard from the source (lifted as uwac_path lifts it); listed when any band is above 0.
   - UWAP_EDGE round the edges, when uwac_path_round raises the sound: its gains that function's, the way pulled tight
     (taut_pull's, the Esc row's taut setting or not), heard from its last edge moved 0.05 tile into the open.
   - UWAP_SLOT under a door (a placeholder for step 4: never given yet).
   id: the same while the way keeps to the same corners: a hash of the type, the door's id (UWAP_LEAF) and each edge's
   grid corner (its x and z rounded to whole tiles; the walked way's waypoint tile without a pulled way). arrive:
   where it is heard from; length: the way unfolded, tiles; gain: by band as today's sums give it; edges: its bends. */
enum { UWAP_DIRECT, UWAP_LEAF, UWAP_EDGE, UWAP_SLOT };
typedef struct { int type; unsigned id; float arrive[3], length, gain[3]; int edges; } UwaPath;
int uwac_paths(const float from[3], const float to[3], UwaPath *out, int max);
/* (2026-11-30 night) uwac_path_round's gains, and where the way round is heard from: mode 1 the opening's tile middle
   (uwac_waypoint), 2 the corner's edge it bends round; 1 when the way round raised it and a place was found, 2 when
   it raised it and no place was found (g raised: not the straight line's), 0 not raised */
int uwac_round_from(const float from[3], const float to[3], float g[3], float wp[3], int mode);
/* (2026-11-30 night, step 4 of work\steps\PLAN-rays-paths.md; with the rays, the caller's rows shown with Acoustics
   High and Rays only)
   uwac_bend_each(1): "Each bend counts": uwac_path_round's way round with two barriers or more (bends more than
   BEND_APART, 1.5 tiles, from a barrier's first bend start another) loses each one's Maekawa (by its own extra
   length, 4 dB less for a stone corner, 5 dB at least), the spread counted once; never louder than the whole way's
   one barrier, and a way of one barrier exactly as before. 0 (as it comes, until the user's ear test): as before.
   uwac_door_hear, raised 0: for a sound the way round did not raise (g: its gains, uwac_path's), through a shut
   door. gap 1 ("Sound under doors"): the straight line through a shut door's leaf (not a portcullis's) is heard from
   the slot under the leaf (at: the slot's point nearest the straight line, 0.04 tile over the floor, in the door's
   plane), at g; gap_level 1 4 dB less, 2 Gomperts' slot at 2 + 2 m (-21 / -19 / -24 dB, calc) where that is lower.
   way 1 ("Ways through doors"): the way finder may pass a shut door; that way's gain is the leaves' through times its
   bends (with gap: only those on either side of the slot, never louder than the whole way's one barrier) and the
   spread; used, the louder by band, where it is louder than g in some band; heard from the slot (gap) or the leaf's
   middle. The heard point is one the listener sees (else the first square of that way it sees). The way's shape is
   kept by the two ends' tiles and level_gen. raised 1: g is a placed way round's: with way, the louder of the two
   by band in g, and the door's place only where its way is the louder in the middle band. Returns UWAC_HEAR_SLOT
   (the point under the leaf: keep its height), UWAC_HEAR_LEAF (a point to be heard toward at the listener's height,
   as a way round's), or 0: not heard from the door (raised: g may be raised).
   uwac_materials: the materials table was read again (level_gen moves; so does uwac_tile_m's change). */
void uwac_bend_each(int on);
/* (2026-12-01, step 4.D(a)) uwac_soft_edge(1) (as it comes): "Soft shadow edge": behind a shut door with the slot in
   sight of the sound's middle, each of its 33 rays' points is tested against the door tile's jambs (no ray cast), so
   a sound going behind the jamb fades over its whole ball, from the lit side on; never louder than 0. 0: every point
   counted in sight until the middle went behind the jamb, then half the ball at once, as step 4 */
void uwac_soft_edge(int on);
/* (2026-12-01, step 4.D(b)) "Fade at the edge of hearing", for each sound (UwaReach, zeroed: none yet):
   uwac_way_walked: the walked tiles of the way from `from` to `to` (doors 1: the way that may pass shut doors), -1
   when none within the reach (uwac_way_reach, acoustics_way_max). uwac_reach_wait: 1 when a sound that is out has a
   way round again (raised, g not silent) but less than UWAC_REACH_IN tiles inside the reach: the caller takes the
   straight line's result instead, where that is silent (hysteresis). uwac_reach_probe, each probe: the result in
   *raised, g, at, *keep_y (fresh: the sound starts now, taken as it is); leaving the reach (silent now, a way before)
   the last way is put back in them, to be faded out. uwac_reach_fade, each frame (dt seconds): the gains' multiplier
   (1 none; 0 to 1 over UWAC_REACH_FADE_S, UWAC_REACH_FLOOR_DB down at its start, in dB). uwac_reach_fading: a fade
   is under way. */
typedef struct { int in, kept, raised, keep_y; float u, g[3], at[3]; } UwaReach;
/* (2026-12-01, step 5) the extra metres (over the straight line) of the way the last uwac_round_from or uwac_door_hear
   that gave a result handed out: the pulled way round a corner, or the way through a door (0: the straight line,
   through a door's leaf too) */
float uwac_heard_extra_m(void);
/* (step 5) 1: round a corner, uwac_heard_extra_m by the way made exact (its bends on the rock corners: a little more
   work once a pulled way), for the delay; 0 (as it comes): the pulled way's, as the levels use */
void uwac_way_exact(int on);
/* (2026-12-01) 1: round a corner the level by the way made exact as well (Distance fall at Physics); 0 as before */
void uwac_level_exact(int on);
#define UWAC_REACH_IN 1.0f         /* tiles */
#define UWAC_REACH_FADE_S 0.25f    /* seconds */
#define UWAC_REACH_FLOOR_DB 40.0f
float uwac_way_walked(const float from[3], const float to[3], int doors);
float uwac_way_reach(void);
int   uwac_reach_wait(const UwaReach *r, int raised, const float g[3], float walked);
void  uwac_reach_probe(UwaReach *r, int fresh, int *raised, float g[3], float at[3], int *keep_y);
float uwac_reach_fade(UwaReach *r, float dt);
int   uwac_reach_fading(const UwaReach *r);
enum { UWAC_HEAR_NONE, UWAC_HEAR_LEAF, UWAC_HEAR_SLOT };
int uwac_door_hear(const float from[3], const float to[3], float g[3], float at[3], int gap, int gap_level, int way, int raised);
void uwac_materials(void);

/* Task 6, footsteps by the floor: the preset of the floor under a point; -1 none (rock, outside the map, no level) */
int uwac_floor_mat(const float at[3]);

#endif

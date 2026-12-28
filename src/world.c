#include "world.h"
#include "models.h"
#include "rlog.h"
#include "itemphys.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

/* ---- (2026-12-06) items lying about as 3D meshes (MCP's plan, the user's wish: "real 3D items in the game world").
   A Wavefront OBJ per item from the blender art session: v x y z, f a b c ... (1-based, v/vt/vn forms taken),
   usemtl c_RRGGBB (the face's colour, the sprite's own palette, sRGB as models_palette gives). Units: one pixel of
   the 32 x 32 picture; -y is the side the sprite shows, laid face up. Flat: a normal per face from its winding
   (counter-clockwise seen from outside). Read once per item, kept for the run. ---- */
int world_items_3d = 0;
int world_items_tex = 1;        /* (2026-12-09) the plate set's textured meshes, where they and their pictures are */
int world_items_ptex = 0;       /* (2026-12-13, MCP prototype) the Esc row 3D item textures: an item's own texture (level.c
                                   level_item_ptex) on its NNN.obj's vt; Off by default: the c_RRGGBB colours as before */
int world_player_female = 0;    /* (2026-12-09) the player's sex, for their pictures (uwv_player_sex) */
float world_items_3d_size = 1.7f;
int world_items_3d_phys = 0;
char world_items_dir[600];
float world_items_eye[3] = {-1, 0, -1};   /* (2026-12-07) where the eye is (x < 0: unknown, every item a mesh) */
#define WORLD_ITEMS_NEAR 10.0f              /* tiles: items further than this from the eye drawn as their picture */
typedef struct {
    int ntri;
    float (*p)[3][3];   /* the triangles, model units */
    float (*c)[3];      /* their colours */
    float (*uv)[3][2];  /* (2026-12-09) a textured mesh's (NNN_tex.obj): each corner's vt (0..1, v up); NULL: flat */
    float lo[3], hi[3];
    IpModel model;            /* (the physics) its hull and boxes in the lying frame about the box's centre */
    IpShape shape;            /* and as a body at the size last drawn */
} ItemMesh;
/* [0]: the flat mesh NNN.obj, [1]: (2026-12-09) the textured one NNN_tex.obj (the male pictures), [2]: (MCP) the
   female pictures' own NNN_tex_f.obj (the female doll's outline differs too much to share one mesh) */
#define MESH_VOXELS 3
#define MESH_BLENDER 4   /* (2026-12-25) blender/NNN.obj, the weapons modelled in Blender, with blender/NNN.png where there is one */
static ItemMesh *item_mesh[5][0x140];
static signed char item_mesh_tried[5][0x140];
static time_t item_mesh_mtime[5][0x140], item_mesh_checked[5][0x140];   /* (a file replaced: that item read again) */
#define ITEM_MESH_MAX_TRI 4096
static void item_mesh_free(ItemMesh *im)
{
    if (im) free(im->p), free(im->c), free(im->uv), free(im);
}
static void item_mesh_path(char *path, size_t n, int k, int tex)
{
    snprintf(path, n, tex == MESH_BLENDER ? "%s/blender/%03d.obj" : tex == MESH_VOXELS ? "%s/%03d_vox.obj" : tex == 2 ? "%s/%03d_tex_f.obj" : tex ? "%s/%03d_tex.obj" : "%s/%03d.obj", world_items_dir, k);
}
static ItemMesh *item_mesh_read(int k, int tex)
{
    char path[700], line[512];
    FILE *f;
    float (*v)[3] = NULL, (*vt)[2] = NULL, col[3] = {1, 1, 1};
    int nv = 0, capv = 0, nvt = 0, capvt = 0;
    int fuv = 1;   /* (2026-12-13) a flat mesh: every corner so far had a good vt (its own texture possible) */
    ItemMesh *im;
    if (!world_items_dir[0]) return NULL;
    item_mesh_path(path, sizeof path, k, tex);
    if (!(f = fopen(path, "rb"))) return NULL;
    {
        struct stat st;
        item_mesh_mtime[tex][k] = stat(path, &st) ? 0 : st.st_mtime;
    }
    if (tex >= MESH_VOXELS) tex = 0;  /* (read as a flat mesh is: its colours, and a vt where it has one) */
    im = calloc(1, sizeof *im);
    if (!im) { fclose(f); return NULL; }
    im->p = malloc(sizeof *im->p * ITEM_MESH_MAX_TRI), im->c = malloc(sizeof *im->c * ITEM_MESH_MAX_TRI);
    if (tex) im->uv = malloc(sizeof *im->uv * ITEM_MESH_MAX_TRI);
    if (!im->p || !im->c || (tex && !im->uv)) goto bad;
    while (fgets(line, sizeof line, f)) {
        if (line[0] == 'v' && line[1] == ' ') {
            if (nv == capv) {
                float (*nvp)[3] = realloc(v, sizeof *v * (size_t)(capv = capv ? capv * 2 : 256));
                if (!nvp) goto bad;
                v = nvp;
            }
            if (sscanf(line + 2, "%f %f %f", &v[nv][0], &v[nv][1], &v[nv][2]) == 3) nv++;
        } else if (line[0] == 'v' && line[1] == 't' && line[2] == ' ') {   /* (a texture coordinate: u, v; 2026-12-13: a
                                                                                flat mesh's too, for its own texture) */
            if (!tex && !im->uv && !(im->uv = malloc(sizeof *im->uv * ITEM_MESH_MAX_TRI))) goto bad;
            if (nvt == capvt) {
                float (*np)[2] = realloc(vt, sizeof *vt * (size_t)(capvt = capvt ? capvt * 2 : 256));
                if (!np) goto bad;
                vt = np;
            }
            if (sscanf(line + 3, "%f %f", &vt[nvt][0], &vt[nvt][1]) == 2) nvt++;
        } else if (!strncmp(line, "usemtl c_", 9)) {
            unsigned rgb = (unsigned)strtoul(line + 9, NULL, 16);
            col[0] = (float)(rgb >> 16 & 255) / 255.0f, col[1] = (float)(rgb >> 8 & 255) / 255.0f, col[2] = (float)(rgb & 255) / 255.0f;
        } else if (line[0] == 'f' && line[1] == ' ') {
            int idx[64], tdx[64], ni = 0;
            char *s = line + 2;
            while (*s && ni < 64) {
                char *e;
                long a;
                while (*s == ' ' || *s == '\t') s++;
                a = strtol(s, &e, 10);
                if (e == s) break;
                if (a < 0) a = nv + 1 + a;   /* (negative: from the end) */
                if (a < 1 || a > nv) goto bad;
                idx[ni] = (int)a - 1, tdx[ni] = -1;
                s = e;
                if ((tex || (im->uv && fuv)) && *s == '/' && s[1] != '/') {   /* (2026-12-09) a/at: its texture coordinate */
                    long b = strtol(s + 1, &e, 10);
                    if (e != s + 1) {
                        if (b < 0) b = nvt + 1 + b;
                        if (b < 1 || b > nvt) { if (tex) goto bad; }   /* (a flat mesh: no texture, its colours) */
                        else tdx[ni] = (int)b - 1;
                    }
                }
                if (tex && tdx[ni] < 0) goto bad;   /* (a textured mesh: every corner has its vt) */
                if (!tex && tdx[ni] < 0) fuv = 0;   /* (2026-12-13: a flat mesh with a corner without: never textured) */
                ni++;
                while (*s && *s != ' ' && *s != '\t') s++;   /* (the /vt/vn part) */
            }
            for (int i = 1; i + 1 < ni; i++) {   /* a fan: the faces are flat quads and triangles */
                if (im->ntri >= ITEM_MESH_MAX_TRI) goto bad;
                memcpy(im->p[im->ntri][0], v[idx[0]], 12), memcpy(im->p[im->ntri][1], v[idx[i]], 12), memcpy(im->p[im->ntri][2], v[idx[i + 1]], 12);
                memcpy(im->c[im->ntri], col, 12);
                if (tex || (im->uv && fuv)) memcpy(im->uv[im->ntri][0], vt[tdx[0]], 8), memcpy(im->uv[im->ntri][1], vt[tdx[i]], 8), memcpy(im->uv[im->ntri][2], vt[tdx[i + 1]], 8);
                im->ntri++;
            }
        }
    }
    fclose(f), f = NULL;
    free(v), v = NULL;
    free(vt), vt = NULL;
    if (!im->ntri) goto bad;
    if (!tex && (!fuv || !im->uv)) free(im->uv), im->uv = NULL;   /* (a flat mesh without a vt on every corner: colours only) */
    memcpy(im->lo, im->p[0][0], 12), memcpy(im->hi, im->p[0][0], 12);
    for (int t = 0; t < im->ntri; t++)
        for (int j = 0; j < 3; j++)
            for (int a = 0; a < 3; a++) {
                if (im->p[t][j][a] < im->lo[a]) im->lo[a] = im->p[t][j][a];
                if (im->p[t][j][a] > im->hi[a]) im->hi[a] = im->p[t][j][a];
            }
    {   /* the shape (itemphys.h): the corners in the lying frame (as item_mesh_place: x across, -y up, -z along) */
        float (*pt)[3] = malloc(sizeof *pt * (size_t)im->ntri * 3);
        float cx = (im->lo[0] + im->hi[0]) * 0.5f, cy = (im->lo[1] + im->hi[1]) * 0.5f, cz = (im->lo[2] + im->hi[2]) * 0.5f;
        if (!pt) goto bad;
        for (int t = 0; t < im->ntri; t++)
            for (int j = 0; j < 3; j++)
                pt[t * 3 + j][0] = im->p[t][j][0] - cx, pt[t * 3 + j][1] = cy - im->p[t][j][1], pt[t * 3 + j][2] = -(im->p[t][j][2] - cz);
        ip_model_build((const float (*)[3])pt, im->ntri * 3, &im->model);
        free(pt);
    }
    return im;
bad:
    if (f) fclose(f);
    free(v), free(vt);
    item_mesh_free(im);
    RLOG_W("world", "item mesh %s unreadable or too large (over %d triangles%s): %s", path, ITEM_MESH_MAX_TRI,
           tex ? ", or a corner without its vt" : "", tex ? "its flat model or picture instead" : "the picture stays");
    return NULL;
}
/* item k's flat mesh (tex 0), textured one (tex 1) or female textured one (tex 2), NULL when it has none */
static ItemMesh *item_mesh_get(int k, int tex)
{
    if (k < 0 || k >= 0x140) return NULL;
    /* (MCP: one item's file replaced, that item read again, not the set) every 4 s or so its file's time looked at
       (2026-12-15 review) spread over 4 seconds by item number: all the kinds on a level are first read in one
       frame, and were then all looked at in one frame every 2 s */
    time_t now = time(NULL);
    if (item_mesh_tried[tex][k] && now - item_mesh_checked[tex][k] >= 2 && ((k + tex) & 3) == (int)(now & 3) && world_items_dir[0]) {
        char path[700];
        struct stat st;
        item_mesh_checked[tex][k] = now;
        item_mesh_path(path, sizeof path, k, tex);
        time_t mt = stat(path, &st) ? 0 : st.st_mtime;
        if (mt != item_mesh_mtime[tex][k]) {
            ip_forget(k);   /* (its bodies point at the old shape) */
            item_mesh_free(item_mesh[tex][k]), item_mesh[tex][k] = NULL;
            item_mesh_tried[tex][k] = 0, item_mesh_mtime[tex][k] = mt;
            RLOG_I("world", "item mesh %03d%s %s: read again", k, tex == 2 ? "_tex_f" : tex ? "_tex" : "", mt ? "changed" : "gone");
        }
    }
    if (!item_mesh_tried[tex][k]) item_mesh_tried[tex][k] = 1, item_mesh[tex][k] = item_mesh_read(k, tex), item_mesh_checked[tex][k] = now;
    return item_mesh[tex][k];
}
static ItemMesh *item_mesh_of(int k) { return item_mesh_get(k, world_items_3d == 3 ? MESH_BLENDER : world_items_3d == 2 ? MESH_VOXELS : 0); }
int world_item_mesh_any(void)
{
    for (int k = 0; k < 0x140; k++)
        if (item_mesh_of(k)) return 1;
    return world_items_3d < 2 && world_item_tex_any();
}
int world_item_tex_any(void)
{
    for (int i = 0; i < ITEX_N; i++)
        if (item_mesh_get(itex_item(i), 1) || item_mesh_get(itex_item(i), 2)) return 1;
    return 0;
}
/* (2026-12-06) the physics (itemphys.h): the level the bodies fall in */
static float phys_floor(void *ctx, float x, float z)
{
    if (x < 0 || z < 0 || x >= 64 || z >= 64) return 0;
    return level_floor_y((const Level *)ctx, x, z);
}
static int phys_solid(void *ctx, float x, float z)
{
    if (x < 0 || z < 0 || x >= 64 || z >= 64) return 1;
    return level_solid_at((const Level *)ctx, x, z);
}
void world_items_tick(float dt) { ip_tick(dt); }
void world_items_reset(void) { ip_reset(); }
/* (the pointer) object slot's 3D item (item: its model) as drawn this frame: the centre and reach of its body; 0 when the physics is
   off or it has none (then the pointer goes by the game's position alone, as without it) */
static unsigned item_mesh_frame[IP_SLOTS];   /* (the pointer) the frame each slot's mesh was last drawn in, + 1 */
int world_item_drawn(int slot, int item, float c[3], float *radius)
{
    /* (review) only as a mesh drawn this frame: a picture (far, or no room) is picked as a picture */
    if (!world_items_3d || !world_items_3d_phys || !ip_frame_no || item_mesh_frame[slot & (IP_SLOTS - 1)] != ip_frame_no + 1) return 0;
    return ip_drawn(slot, item, c, radius);
}

/* item k's mesh lying at pos (its lowest point on pos's height), turned by heading (eighths of a turn: along it the
   item's length), a model unit = one pixel of the 32 x 32 picture (half the original's); lit as the models' flat
   faces are (kind 1). With World items 3D physics on (and the view ticking it), as its body lies or flies instead
   (slot: the object's index). The vertex count, 0 when it has none or it does not fit. draw: 1 drawn; 0 near but no
   room (its body kept, posed, nothing drawn); -1 far from the eye (no body: (review) a level's every item settled
   together at once was too slow; it settles at once as it comes near, as at a level's load, not dropped) */
static unsigned item_far_frame[IP_SLOTS];
static short item_far_k[IP_SLOTS];
/* (2026-12-09) m, quality: a plate item with its textured mesh and all its pictures in m's atlas (the Esc row Textured
   plate set on) is drawn textured, the picture by the player's sex and the item's condition (the doll's: (quality >> 4)
   & 3), lit as a door's picture (kind 5.2: the walls' light, no wall relief; a texel's alpha under 128 cut away, scene.hlsl's
   discard and the shadow rays' test, as a door's); else its flat mesh as before. (MCP) The mesh follows the pictures drawn:
   a female player's, NNN_tex_f.obj with the _f_ pictures; a male's, NNN_tex.obj with the _m_ ones; a sex without its
   own set (e.g. 037: female only) the flat mesh, never the other sex's pictures. The body's hull is the drawn mesh's */
static int item_mesh_place(const Mesh *m, int k, int quality, int slot, const float pos[3], int heading, Vertex *out, int cap, int draw)
{
    ItemMesh *im = NULL;
    int ti = itex_index(k);
    float rect[4] = {0, 0, 0, 0};
    int sx = 0;
    if (world_items_3d == 1 && world_items_tex && m && ti >= 0 &&   /* (each sex on its own: a female with no _f_ set never borrows the male's, nor back) */
        (world_player_female ? m->itex_ok[ti][1] && (im = item_mesh_get(k, 2)) != NULL && (sx = 1)
                             : m->itex_ok[ti][0] && (im = item_mesh_get(k, 1)) != NULL)) {
        int c = (quality >> 4) & 3;
        rect[0] = m->itex_x[ti][sx][c], rect[1] = m->itex_y[ti][sx][c], rect[2] = m->itex_w[ti][sx][c], rect[3] = m->itex_h[ti][sx][c];
    } else {
        im = item_mesh_of(k);
        /* (2026-12-13, MCP prototype) the Esc row 3D item textures on: an item whose NNN.obj has a vt on every corner and
           whose own picture is in m's atlas (level.c level_item_ptex; never the plate set's 5) drawn with it, lit as the
           plate set's; Off, or either missing: its colours exactly as before */
        if ((world_items_3d == 3 || (world_items_3d == 1 && world_items_ptex)) && m && im && im->uv && m->ptex_ok[k])
            rect[0] = m->ptex_x[k], rect[1] = m->ptex_y[k], rect[2] = m->ptex_w[k], rect[3] = m->ptex_h[k];
    }
    const float s = SPRITE_SCALE * 0.5f * world_items_3d_size, lift = 0.002f;
    float a = (float)heading * 0.785398f, ca = cosf(a), sa = sinf(a);
    float cx, cy, cz, ytop, P[3] = {0, 0, 0}, R[9] = {0}, Pp[3] = {0, 0, 0}, Rp[9] = {0};
    int n = 0, phys;
    if (!im) return 0;
    phys = world_items_3d_phys && ip_frame_no && im->model.nh > 0;
    if (draw < 0) {
        item_far_frame[slot & (IP_SLOTS - 1)] = ip_frame_no, item_far_k[slot & (IP_SLOTS - 1)] = (short)k;
        return 0;
    }
    if (phys) {
        if (im->shape.s != s || im->shape.m != &im->model) ip_shape_init(&im->shape, &im->model, s);
        /* far last frame (or this): come into range, it lies settled */
        ip_settle_new = item_far_k[slot & (IP_SLOTS - 1)] == k && item_far_frame[slot & (IP_SLOTS - 1)] + 1 >= ip_frame_no;
        ip_pose(slot, k, pos, heading, &im->shape, P, R, Pp, Rp);
        ip_settle_new = 0;
    }
    if (draw <= 0 || im->ntri * 3 > cap) return 0;
    item_mesh_frame[slot & (IP_SLOTS - 1)] = ip_frame_no + 1;
    cx = (im->lo[0] + im->hi[0]) * 0.5f, cy = (im->lo[1] + im->hi[1]) * 0.5f, cz = (im->lo[2] + im->hi[2]) * 0.5f, ytop = im->hi[1];
    for (int t = 0; t < im->ntri; t++) {
        float w[3][3], wp[3][3], e1[3], e2[3], nrm[3], l;
        for (int j = 0; j < 3; j++) {
            if (phys) {   /* the body's frame: about the box's centre, the same lying axes */
                float L[3] = {(im->p[t][j][0] - cx) * s, (cy - im->p[t][j][1]) * s, -(im->p[t][j][2] - cz) * s}, r[3];
                ip_mv(R, L, r), w[j][0] = P[0] + r[0], w[j][1] = P[1] + r[1], w[j][2] = P[2] + r[2];
                ip_mv(Rp, L, r), wp[j][0] = Pp[0] + r[0], wp[j][1] = Pp[1] + r[1], wp[j][2] = Pp[2] + r[2];
                continue;
            }
            /* model (x, y, z) -> lying: x across, -y up (the sprite's side up), -z along (a proper turn, not a
               mirror: the winding and so the normals stay outward); then turned about the vertical by heading */
            float ax = (im->p[t][j][0] - cx) * s, up = (ytop - im->p[t][j][1]) * s, al = -(im->p[t][j][2] - cz) * s;
            w[j][0] = pos[0] + ax * ca + al * sa;
            w[j][1] = pos[1] + lift + up;
            w[j][2] = pos[2] - ax * sa + al * ca;
            memcpy(wp[j], w[j], 12);
        }
        for (int i = 0; i < 3; i++) e1[i] = w[1][i] - w[0][i], e2[i] = w[2][i] - w[0][i];
        nrm[0] = e1[1] * e2[2] - e1[2] * e2[1], nrm[1] = e1[2] * e2[0] - e1[0] * e2[2], nrm[2] = e1[0] * e2[1] - e1[1] * e2[0];
        l = sqrtf(nrm[0] * nrm[0] + nrm[1] * nrm[1] + nrm[2] * nrm[2]);
        if (l < 1e-12f) continue;
        nrm[0] /= l, nrm[1] /= l, nrm[2] /= l;
        for (int j = 0; j < 3; j++) {
            Vertex *vx = &out[n++];
            memset(vx, 0, sizeof *vx);
            memcpy(vx->pos, w[j], 12), memcpy(vx->prev, wp[j], 12), memcpy(vx->nrm, nrm, 12);
            if (im->uv && rect[2] > 0) {   /* (2026-12-09) textured: vt (0..1, v up) to texels of its picture; just past an edge (an exporter's 1.0000001) kept on it, not wrapped */
                float u = im->uv[t][j][0] * rect[2], vv = (1.0f - im->uv[t][j][1]) * rect[3];
                if (im->uv[t][j][0] >= -0.01f && im->uv[t][j][0] <= 1.01f) u = u < 0 ? 0 : u > rect[2] - 0.001f ? rect[2] - 0.001f : u;
                if (im->uv[t][j][1] >= -0.01f && im->uv[t][j][1] <= 1.01f) vv = vv < 0 ? 0 : vv > rect[3] - 0.001f ? rect[3] - 0.001f : vv;
                vx->uv[0] = u, vx->uv[1] = vv;
                memcpy(vx->rect, rect, 16);
                vx->color[0] = vx->color[1] = vx->color[2] = 1;
                vx->color[3] = 5.2f;   /* a door's picture's light (scene.hlsl: 4.5-5.5): no wall relief read at its rows */
                continue;
            }
            memcpy(vx->color, im->c[t], 12);
            vx->color[3] = 1;   /* lit as the walls: the models' flat faces (world_model_quads' kind_flat) */
        }
    }
    return n;
}

/* object numbers (item ids): 0x40-0x7F creatures, 0x140-0x15F doors and 3D things, 0x160-0x17F wall
 * decorations, switches and special things, 0x180-0x1FF traps and triggers (invisible) */
bool world_item_shown(const Object *o) {
    int id = o->item;
    /* (item 0 is the hand axe, a thing like any other: `id == 0` here hid level 1's at 26,12 and two more; a tile's
     * list never holds an unused object. work\soundudit.py, 2026-11-15) */
    if (id >= 0x140) return false;
    if (id >= 0x40 && id < 0x80) return false; /* creatures: drawn from their own animations (to come) */
    if ((o->flags >> 5) & 1) return false;     /* invisible */
    return true;
}

/* a wall decoration's picture (its sprite cell, TMOBJ.GR from TMOBJ_CELL), or -1: writing 0x166 = 20 + flags
 * & 7, gravestone 0x165 = 28 + flags & 1 */
int world_decal_cell(const Object *o) {
    if ((o->flags >> 5) & 1) return -1;
    if (o->item == 0x166) return TMOBJ_CELL + 20 + (o->flags & 7);
    if (o->item == 0x165) return TMOBJ_CELL + 28 + (o->flags & 1);
    if (o->item >= 0x170 && o->item <= 0x17F) return TMFLAT_CELL + (o->item & 15); /* switches: TMFLAT.GR */
    return -1;
}

/* where it hangs: the original draws it as a 3D model at the object's position turned by its heading (DRAWOBJ.C
 * do_rect), and the level data has the heading name the wall: 0 the north wall (+z), 2 east (+x), 4 south, 6 west
 * (every writing in LEV.ARK: work\writings.py), the picture facing into the room. On that wall, just off it, at
 * the object's place along it; a diagonal heading (a diagonal wall, a gravestone standing free) at its position */
void world_decal_place(const Level *lv, int tx, int tz, const Object *o, float c[3], float nrm[3]) {
    world_object_pos(lv, tx, tz, o, c);
    const float off = 0.045f; /* in front of the stones' relief (0.035) */
    float a = o->heading * 0.785398f, dx = sinf(a), dz = cosf(a); /* towards the wall it hangs on */
    nrm[0] = -dx, nrm[1] = 0, nrm[2] = -dz;
    if (dx > 0.7f) c[0] = tx + 1 - off, nrm[0] = -1, nrm[2] = 0;
    else if (dx < -0.7f) c[0] = tx + off, nrm[0] = 1, nrm[2] = 0;
    else if (dz > 0.7f) c[2] = tz + 1 - off, nrm[0] = 0, nrm[2] = -1;
    else if (dz < -0.7f) c[2] = tz + off, nrm[0] = 0, nrm[2] = 1;
}

void world_object_pos(const Level *lv, int tx, int tz, const Object *o, float pos[3]) {
    pos[0] = (float)tx + ((float)o->x + 0.5f) / 8.0f;
    pos[2] = (float)tz + ((float)o->y + 0.5f) / 8.0f;
    pos[1] = (float)o->z / 32.0f; /* 0-127: the floor of height h is at 8h, the ceiling at 128 */
    /* On a slope the game sets a creature down at the tile's base height (AI.C move_mobile: SET_Z(to->height << 3);
     * CRITTIME.C's placements), up to a step under the slope's surface; the original's renderer has no depth test, so
     * the picture shows all the same, where our depth-tested floor would bury it (a slug on level 1's ramps vanished
     * while it moved; the user, 2026-11-13). So a thing under the floor's surface stands on it (presentation only). */
    if (lv) {
        float fy = level_floor_y(lv, pos[0], pos[2]);
        if (pos[1] < fy && fy < level_ceil_y()) pos[1] = fy;
    }
}

/* a card: its bottom middle at pos, the picture k of the atlas, s tiles a pixel; kind 3 lit, 4 glowing. An object
   picture (k < 512) at its place in the atlas (Mesh.sprite_x / sprite_y: a big one beside the doors), else its cell */
static int card(const Mesh *m, Vertex *out, const float pos[3], int k, int w, int h, float s, float kind) {
    float rect[4] = {(float)(k % 32 * 32), (float)(1024 + k / 32 * 32), (float)w, (float)h};
    if (m && k >= 0 && k < 512) rect[0] = (float)m->sprite_x[k], rect[1] = (float)m->sprite_y[k];
    float hw = w * s * 0.5f, ht = h * s;
    static const float CX[6] = {-1, 1, 1, -1, 1, -1}, CY[6] = {0, 0, 1, 0, 1, 1};
    for (int i = 0; i < 6; i++) {
        Vertex *v = &out[i];
        memset(v, 0, sizeof *v);
        memcpy(v->pos, pos, 12), memcpy(v->prev, pos, 12);
        v->nrm[0] = CX[i] * hw, v->nrm[1] = CY[i] * ht, v->nrm[2] = 0;
        v->uv[0] = CX[i] > 0 ? (float)w - 0.001f : 0.0f, v->uv[1] = CY[i] > 0 ? 0.0f : (float)h - 0.001f;
        memcpy(v->rect, rect, 16);
        v->color[0] = v->color[1] = v->color[2] = 1, v->color[3] = kind;
    }
    return 6;
}

/* an animated object's frame (ANIMO.GR, at ANIMO_CELL) standing at pos: 6 vertices, 0 when there is no picture */
int world_animo_card(const Mesh *m, int frame, const float pos[3], Vertex *out, bool glow) {
    if (frame < 0 || frame >= 64 || !m->animo_w[frame]) return 0;
    /* glow: self-lit (kind 4, as a burning torch on a wall): sparks, explosions, spell effects */
    int d = MAX(m->animo_div[frame], 1);
    int n = card(m, out, pos, ANIMO_CELL + frame, m->animo_w[frame] * d, m->animo_h[frame] * d, SPRITE_SCALE / (float)d, glow ? 4 : 3);
    if (m->animo_div[frame])   /* redrawn: on the shelves, not in its cell */
        for (int i = 0; i < n; i++) out[i].rect[0] = m->animo_x[frame], out[i].rect[1] = m->animo_y[frame];
    return n;
}

int world_item_card(const Mesh *m, int item, const float pos[3], Vertex *out) {
    if (item < 0 || item >= MAX_SPRITES || !m->sprite_w[item]) return 0;
    return card(m, out, pos, item, m->sprite_w[item], m->sprite_h[item], sprite_unit(m, item), 3);
}

/* a world quad: corners a, b (bottom) and their tops at height top; u along a -> b in texels, v from the top */
static int quad(Vertex *out, const float a[3], const float b[3], float top_a, float top_b, float u0, float u1, float v_top, float v_bot,
                const float rect[4], const float nrm[3]) {
    float p[4][3] = {{a[0], a[1], a[2]}, {b[0], b[1], b[2]}, {b[0], top_b, b[2]}, {a[0], top_a, a[2]}};
    float uv[4][2] = {{u0, v_bot}, {u1, v_bot}, {u1, v_top}, {u0, v_top}};
    static const int T[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; i++) {
        Vertex *v = &out[i];
        memset(v, 0, sizeof *v);
        memcpy(v->pos, p[T[i]], 12), memcpy(v->prev, p[T[i]], 12);
        memcpy(v->uv, uv[T[i]], 8), memcpy(v->rect, rect, 16), memcpy(v->nrm, nrm, 12);
        v->color[0] = v->color[1] = v->color[2] = 1, v->color[3] = 5;
    }
    return 6;
}

void world_door_span(const Level *lv, const Door *d, float *y0, float *y1) {
    const Tile *t = &lv->tile[d->tz * 64 + d->tx];
    *y0 = t->height * STEP;
    *y1 = MIN(*y0 + 1.0f, level_ceil_y());
}

/* any quad: corners p[4] in order round it, their texel coordinates uv[4], the normal n; kind 1 lit like the level
 * (with its normal map), 5 a door's (seen from either side, see-through where the picture is) */
static int quad4(Vertex *out, float p[4][3], const float uv[4][2], const float rect[4], const float n[3], float kind) {
    static const int T[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; i++) {
        Vertex *v = &out[i];
        memset(v, 0, sizeof *v);
        memcpy(v->pos, p[T[i]], 12), memcpy(v->prev, p[T[i]], 12);
        memcpy(v->uv, uv[T[i]], 8), memcpy(v->rect, rect, 16), memcpy(v->nrm, n, 12);
        v->color[0] = v->color[1] = v->color[2] = 1, v->color[3] = kind;
    }
    return 6;
}

/* A door in its frame. The original's frame is its model 1 (UW.EXE, tools\models.py): a slab across the tile with
 * an opening half a tile wide and 13/16 high, the wall's texture on its faces and a flat colour inside the opening,
 * only 1/32 of a tile thick. Ours keeps its opening (the door picture's opaque part, the same size) and gives the
 * slab depth (DOOR_FRAME_DEPTH) with stone reveals, and the door a thickness, swung on its hinge (a portcullis
 * rises). Pictures only: what blocks and what is pointed at are game.c's, as before. */
/* door picture pic's place in the atlas: ours on the shelves, else the original's cell; how many times its detail */
static float door_rect(const Mesh *m, int pic, float r[4]) {
    int d = m->door_div[pic];
    if (d) r[0] = m->door_x[pic], r[1] = m->door_y[pic];
    else d = 1, r[0] = (float)(pic * 32), r[1] = DOOR_ROW;
    r[2] = (float)(32 * d), r[3] = (float)(64 * d);
    return (float)d;
}
#define DOOR_FRAME_DEPTH 0.125f
#define DOOR_THICK 0.04f
int world_door_quads(const Level *lv, const Mesh *m, const Door *d, Vertex *out, int cap) {
    if (cap < 14 * 6) return 0;
    const Tile *t = &lv->tile[d->tz * 64 + d->tx];
    float cx = d->tx + 0.5f, cz = d->tz + 0.5f, y0, y1, ceil = level_ceil_y();
    world_door_span(lv, d, &y0, &y1);
    bool spans_x = d->heading == 0 || d->heading == 4;
    /* al: across the passage (the door's width); nr: along the passage */
    float al[3] = {spans_x ? 1.0f : 0.0f, 0, spans_x ? 0.0f : 1.0f}, nr[3] = {spans_x ? 0.0f : 1.0f, 0, spans_x ? 1.0f : 0.0f};
    int wt = lv->walls[t->wall % 48];
    float wrect[4] = {(float)(wt % 16 * 64), (float)(wt / 16 * 64), 64, 64};
    float hw = DOOR_WIDTH * 0.5f, f = DOOR_FRAME_DEPTH * 0.5f;
    int k = d->item & 7, n = 0;
    int pic = k < 6 ? lv->doors[k] : (k == 6 ? 12 : -1); /* 0x146 a portcullis, 0x147 a secret door (the wall) */
    bool has_pic = pic >= 0 && pic < 16 && m->door_w[pic];
    /* the opening: the door picture's opaque part (DOORS.GR leaves its top 12-13 rows and a side column clear) */
    float lx = -hw, rx = hw, ytop = y1;
    if (has_pic) {
        lx = -hw + m->door_l[pic] / 32.0f * DOOR_WIDTH, rx = -hw + m->door_r[pic] / 32.0f * DOOR_WIDTH;
        ytop = y1 - m->door_top[pic] / 64.0f * (y1 - y0);
    }
    ytop = MIN(ytop, ceil);
#define PT(P, s, tt, y) (P)[0] = cx + al[0] * (s) + nr[0] * (tt), (P)[1] = (y), (P)[2] = cz + al[2] * (s) + nr[2] * (tt)
    /* the frame: front (-f) and back (+f) faces beside and above the opening, the wall's texture as on the walls
     * (u: texels across, v: from the ceiling down) */
    for (int side = 0; side < 2; side++) {
        float tt = side ? f : -f, nn[3] = {side ? nr[0] : -nr[0], 0, side ? nr[2] : -nr[2]};
        float box[3][4] = {{-0.5f, lx, y0, ceil}, {rx, 0.5f, y0, ceil}, {lx, rx, ytop, ceil}};
        for (int b = 0; b < 3; b++) {
            float s0 = box[b][0], s1 = box[b][1], ya = box[b][2], yb = box[b][3];
            if (s1 - s0 < 1e-4f || yb - ya < 1e-4f) continue;
            float p[4][3], uv[4][2] = {{s0 * 64, (ceil - ya) * 64}, {s1 * 64, (ceil - ya) * 64}, {s1 * 64, (ceil - yb) * 64}, {s0 * 64, (ceil - yb) * 64}};
            PT(p[0], s0, tt, ya), PT(p[1], s1, tt, ya), PT(p[2], s1, tt, yb), PT(p[3], s0, tt, yb);
            n += quad4(out + n, p, uv, wrect, nn, 1);
        }
    }
    /* the reveals inside the opening: its two sides and the lintel's underside (stone, the wall's texture) */
    {
        float p[4][3], u0 = -f * 64, u1 = f * 64;
        float uv[4][2] = {{u0, (ceil - y0) * 64}, {u1, (ceil - y0) * 64}, {u1, (ceil - ytop) * 64}, {u0, (ceil - ytop) * 64}};
        float nl[3] = {al[0], 0, al[2]}, nrr[3] = {-al[0], 0, -al[2]}, nd[3] = {0, -1, 0};
        PT(p[0], lx, -f, y0), PT(p[1], lx, f, y0), PT(p[2], lx, f, ytop), PT(p[3], lx, -f, ytop);
        n += quad4(out + n, p, uv, wrect, nl, 1);
        PT(p[0], rx, -f, y0), PT(p[1], rx, f, y0), PT(p[2], rx, f, ytop), PT(p[3], rx, -f, ytop);
        n += quad4(out + n, p, uv, wrect, nrr, 1);
        if (ceil > ytop + 1e-3f) {
            float uvl[4][2] = {{lx * 64, u0 + 32}, {rx * 64, u0 + 32}, {rx * 64, u1 + 32}, {lx * 64, u1 + 32}};
            PT(p[0], lx, -f, ytop), PT(p[1], rx, -f, ytop), PT(p[2], rx, f, ytop), PT(p[3], lx, f, ytop);
            n += quad4(out + n, p, uvl, wrect, nd, 1);
        }
    }
    /* the door: a board DOOR_THICK thick filling the opening, turned about its hinge toward +nr by open x 90
     * degrees; a portcullis rises into the frame instead. Every door picture has its hinges at its right (the rx
     * edge): the board runs from there (s' 0) to the lx edge (s' W). */
    float rect[4], tu0, tu1, tv0, tv1, dv = 1;
    if (has_pic) dv = door_rect(m, pic, rect), tu0 = m->door_l[pic] * dv, tu1 = m->door_r[pic] * dv, tv0 = m->door_top[pic] * dv, tv1 = rect[3] - 0.001f;
    else memcpy(rect, wrect, 16), tu0 = lx * 64, tu1 = rx * 64, tv0 = (ceil - ytop) * 64, tv1 = (ceil - y0) * 64;
    bool portcullis = k == 6;
    float th = portcullis ? 0.02f : DOOR_THICK, W = rx - lx, a = portcullis ? 0.0f : d->open * 1.9634954f;   /* (112.5 degrees open, as the model's leaf below) */
    float lift = portcullis ? d->open * (ytop - y0) * 0.95f : 0.0f, ya = y0 + lift, yb = ytop + lift;
    float u[3] = {-al[0] * cosf(a) + nr[0] * sinf(a), 0, -al[2] * cosf(a) + nr[2] * sinf(a)}; /* along the board */
    float w[3] = {al[0] * sinf(a) + nr[0] * cosf(a), 0, al[2] * sinf(a) + nr[2] * cosf(a)};   /* through it */
    float H[3];
    PT(H, rx, th * 0.5f, 0);
#define DP(P, s, tt, y) (P)[0] = H[0] + u[0] * (s) + w[0] * (tt), (P)[1] = (y), (P)[2] = H[2] + u[2] * (s) + w[2] * (tt)
    {
        float t0 = tu0;
        tu0 = tu1, tu1 = t0; /* s' 0 is the picture's right edge */
        float p[4][3], uv[4][2] = {{tu0, tv1}, {tu1, tv1}, {tu1, tv0}, {tu0, tv0}};
        float nb[3] = {-w[0], 0, -w[2]}, nf[3] = {w[0], 0, w[2]};
        DP(p[0], 0, -th, ya), DP(p[1], W, -th, ya), DP(p[2], W, -th, yb), DP(p[3], 0, -th, yb);
        n += quad4(out + n, p, uv, rect, nb, 5);
        DP(p[0], 0, 0, ya), DP(p[1], W, 0, ya), DP(p[2], W, 0, yb), DP(p[3], 0, 0, yb);
        n += quad4(out + n, p, uv, rect, nf, 5);
        if (!portcullis) { /* its edges: a column and a row of the picture drawn out across the board's thickness, in
                              from its border: the outermost columns are its dark outline, the lock plate and moss, which
                              drew the edge as a streaky grey-green band (the user). The free (lock) edge a quarter of
                              the width in, past the lock plate: planks, the iron bands wrapping round; the hinge edge
                              and the top three texels in */
            float ce = tu1 + (tu0 - tu1) * 0.25f, ch = tu0 - 3.5f * dv, rt = tv0 + 3.5f * dv; /* (tu0 > tu1 now) */
            float uve[4][2] = {{ce, tv1}, {ce, tv1}, {ce, tv0}, {ce, tv0}}, uvh[4][2] = {{ch, tv1}, {ch, tv1}, {ch, tv0}, {ch, tv0}};
            float uvt[4][2] = {{tu0, rt}, {tu1, rt}, {tu1, rt}, {tu0, rt}};
            float ne[3] = {u[0], 0, u[2]}, nh[3] = {-u[0], 0, -u[2]}, nt[3] = {0, 1, 0};
            DP(p[0], W, -th, ya), DP(p[1], W, 0, ya), DP(p[2], W, 0, yb), DP(p[3], W, -th, yb);
            n += quad4(out + n, p, uve, rect, ne, 5);
            DP(p[0], 0, -th, ya), DP(p[1], 0, 0, ya), DP(p[2], 0, 0, yb), DP(p[3], 0, -th, yb);
            n += quad4(out + n, p, uvh, rect, nh, 5);
            DP(p[0], 0, -th, yb), DP(p[1], W, -th, yb), DP(p[2], W, 0, yb), DP(p[3], 0, 0, yb);
            n += quad4(out + n, p, uvt, rect, nt, 5);
        }
    }
#undef DP
#undef PT
    return n;
}

int world_door_quads_flat(const Level *lv, const Mesh *m, const Door *d, Vertex *out, int cap);
int world_door_quads_flat(const Level *lv, const Mesh *m, const Door *d, Vertex *out, int cap) {
    if (cap < 24) return 0;
    const Tile *t = &lv->tile[d->tz * 64 + d->tx];
    float cx = d->tx + 0.5f, cz = d->tz + 0.5f, y0, y1, ceil = level_ceil_y();
    world_door_span(lv, d, &y0, &y1);
    bool spans_x = d->heading == 0 || d->heading == 4;
    /* along: the unit vector across the passage (the door's width); nrm: along the passage */
    float al[3] = {spans_x ? 1.0f : 0.0f, 0, spans_x ? 0.0f : 1.0f}, nrm[3] = {spans_x ? 0.0f : 1.0f, 0, spans_x ? 1.0f : 0.0f};
    float wrect[4] = {(float)(t->wall % 16 * 64), (float)(t->wall / 16 * 64), 64, 64};
    int wt = lv->walls[t->wall % 48];
    wrect[0] = (float)(wt % 16 * 64), wrect[1] = (float)(wt / 16 * 64);
    int n = 0;
    float hw = DOOR_WIDTH * 0.5f;
#define AT(s, P) P[0] = cx + al[0] * (s), P[1] = y0, P[2] = cz + al[2] * (s)
    float p0[3], p1[3];
    int k = d->item & 7;
    int pic = k < 6 ? lv->doors[k] : (k == 6 ? 12 : -1); /* 0x146 a portcullis, 0x147 a secret door (the wall) */
    /* the opening is the door picture's opaque part (DOORS.GR leaves its top 12-13 rows and a side column
     * see-through): the frame comes in to it, so nothing shows through round a shut door */
    float lx = -hw, rx = hw, ytop = y1;
    if (pic >= 0 && pic < 16 && m->door_w[pic]) {
        lx = -hw + m->door_l[pic] / 32.0f * DOOR_WIDTH, rx = -hw + m->door_r[pic] / 32.0f * DOOR_WIDTH;
        ytop = y1 - m->door_top[pic] / 64.0f * (y1 - y0);
    }
    /* the frame: the wall's texture beside the opening, and above it up to the ceiling */
    AT(-0.5f, p0), AT(lx, p1);
    n += quad(out + n, p0, p1, ceil, ceil, -0.5f * 64, lx * 64, 0, (ceil - y0) * 64, wrect, nrm);
    AT(rx, p0), AT(0.5f, p1);
    n += quad(out + n, p0, p1, ceil, ceil, rx * 64, 0.5f * 64, 0, (ceil - y0) * 64, wrect, nrm);
    if (ceil > ytop + 1e-3f) {
        AT(lx, p0), AT(rx, p1);
        p0[1] = p1[1] = ytop;
        n += quad(out + n, p0, p1, ceil, ceil, lx * 64, rx * 64, 0, (ceil - ytop) * 64, wrect, nrm);
    }
    /* the door: swung on its hinge (the -hw side) toward +nrm by open x 90 degrees */
    float rect[4];
    bool has_pic = pic >= 0 && pic < 16 && m->door_w[pic];
    if (has_pic) door_rect(m, pic, rect);
    else memcpy(rect, wrect, 16);
    float a = d->open * 1.9634954f, hinge[3], tip[3];   /* (112.5 degrees open) */
    AT(-hw, hinge);
    tip[0] = hinge[0] + (al[0] * cosf(a) + nrm[0] * sinf(a)) * DOOR_WIDTH;
    tip[2] = hinge[2] + (al[2] * cosf(a) + nrm[2] * sinf(a)) * DOOR_WIDTH;
    tip[1] = y0;
    float dn[3] = {-(al[2] * cosf(a) + nrm[2] * sinf(a)), 0, al[0] * cosf(a) + nrm[0] * sinf(a)};
    if (has_pic) n += quad(out + n, hinge, tip, y1, y1, 0, rect[2], 0, rect[3] - 0.001f, rect, dn);
    else n += quad(out + n, hinge, tip, y1, y1, -hw * 64, hw * 64, (ceil - y1) * 64, (ceil - y0) * 64, rect, dn);
#undef AT
    return n;
}

int world_creature_card(const Mesh *m, int k, int fr, const float pos[3], Vertex *out) {
    return world_creature_card_mv(m, k, fr, pos, pos, out);
}
int world_creature_card_mv(const Mesh *m, int k, int fr, const float pos[3], const float prev[3], Vertex *out) {
    if (k < 0 || k >= 64 || !m->crit[k].loaded || fr < 0 || fr >= m->crit[k].nframes) return 0;
    int w = m->crit[k].w[fr], h = m->crit[k].h[fr], dv = m->crit[k].div > 1 ? m->crit[k].div : 1;
    /* (2026-12-15) the new art: its picture dv times the frame's size in the atlas, the card the frame's own size */
    float rect[4] = {(float)m->crit[k].fx[fr], (float)m->crit[k].fy[fr], (float)(w * dv), (float)(h * dv)};
    float s = CREATURE_SCALE, hx = m->crit[k].hx[fr], hy = m->crit[k].hy[fr];
    /* the corners round the hotspot: x from -hx to w - hx, y from -(h - 1 - hy) (below the feet) to hy + 1 */
    float x0 = -hx * s, x1 = (w - hx) * s, y0 = -(h - 1 - hy) * s, y1 = (hy + 1) * s;
    static const int CX[6] = {0, 1, 1, 0, 1, 0}, CY[6] = {0, 0, 1, 0, 1, 1};
    for (int i = 0; i < 6; i++) {
        Vertex *v = &out[i];
        memset(v, 0, sizeof *v);
        memcpy(v->pos, pos, 12), memcpy(v->prev, prev, 12);
        v->nrm[0] = CX[i] ? x1 : x0, v->nrm[1] = CY[i] ? y1 : y0;
        v->uv[0] = CX[i] ? (float)(w * dv) - 0.001f : 0.0f, v->uv[1] = CY[i] ? 0.0f : (float)(h * dv) - 0.001f;
        memcpy(v->rect, rect, 16);
        v->color[0] = v->color[1] = v->color[2] = 1, v->color[3] = 3;
    }
    return 6;
}

int world_glow_things = 1;
/* the sprouting grass (0xC1): blades drawn at several depths of one upright picture, so all but the nearest threw their
   shadows from the air (the user). Kind 3.22: lit as any object, no shadow */
#define ITEM_GRASS 0xC1
/* a thing of metal lying in the world: weapons (not the cudgel), mail and plate, crowns, rings, coins, keys (scene.hlsl's
   kind 3.15: it shines and mirrors, the Esc row Wet stone and metal) */
static bool world_item_metal(int id) {
    if (id < 0x0F) return id != 7;
    if (id >= 0x20 && id <= 0x2E) return (id - 0x20) % 3 != 0;
    return (id >= 0x30 && id <= 0x32) || (id >= 0x36 && id <= 0x3B) || id == 0xA0 || (id >= 0x101 && id <= 0x10E);
}
int world_sprites(const Level *lv, const Mesh *m, const Light *l, int nl, Vertex *out, int cap) {
    int n = 0, left = 0, fell_back = 0;
    static const Level *warned_lv;
    ip_world((void *)lv, phys_floor, phys_solid);
    /* (2026-12-07, the user saw no items at all with World items 3D on: the meshes, ~100 vertices each against a
       card's 6, used the room up partway through the level and every item after got nothing) the room kept: 6 for
       every card still to come (the items, the wall decorations, the wall torches), so a mesh never takes another's */
    for (int t = 0; t < 64 * 64; t++)
        for (int i = lv->tile[t].first_object, guard = 0; i > 0 && i < 1024 && guard < 1024; i = lv->obj[i].next, guard++) {
            const Object *o = &lv->obj[i];
            int cell = world_decal_cell(o);
            if ((world_item_shown(o) && o->item < MAX_SPRITES && m->sprite_w[o->item]) || (cell >= 0 && cell < 512 && m->sprite_w[cell])) left++;
        }
    left += nl;
    for (int tz = 0; tz < 64; tz++)
        for (int tx = 0; tx < 64; tx++) {
            int i = lv->tile[tz * 64 + tx].first_object, guard = 0;
            while (i > 0 && i < 1024 && guard++ < 1024) {
                const Object *o = &lv->obj[i];
                if (world_item_shown(o) && o->item < MAX_SPRITES && m->sprite_w[o->item] && left > 0) left--;   /* (this one's own) */
                /* an arrow or a bolt (0x11, 0x12) is a 3D model in the original (render type 2: world_model_quads) */
                if (world_item_shown(o) && o->item != 0x11 && o->item != 0x12 && o->item < MAX_SPRITES && m->sprite_w[o->item] && n + 6 <= cap) {
                    /* do_obj: the rune stones 0xE8-0xFF all draw as the one rune stone (ITEM_RUNESTONE 0xE0) in the
                     * world; their own letters are the inventory's pictures */
                    int pic = (o->item & 0x1E0) == 0xE0 && (o->item & 0x18) && m->sprite_w[0xE0] ? 0xE0 : o->item;
                    float pos[3];
                    world_object_pos(lv, tx, tz, o, pos);
                    /* what burns glows (self-lit, kind 4): a lit lantern, torch, candle or taper (0x94-0x97), a campfire */
                    bool glow = (o->item >= 0x94 && o->item <= 0x97) || o->item == 0x12A || o->item == 0xAD;   /* the ankh (0xAD): a holy gold glow (the user) */
                    /* a glowing rock (0x129) and an orb (0x117) glow of themselves too (the user, 2026-11-17; the Esc row
                       Glowing stones: world_glow_things) */
                    if (world_glow_things && (o->item == 0x129 || o->item == 0x117)) glow = true;
                    /* glass (ale, the potions, water, port, wine 0x0BA-0x0BF, an oil flask 0x12D): light through it,
                       tinted (the shadow rays, kind 3.3) */
                    bool glass = (o->item >= 0x0BA && o->item <= 0x0BF) || o->item == 0x12D;
                    /* (2026-12-06) its 3D mesh lying there, when the row World items 3D is on and it has one (not what
                       glows: the light's card stays). Room kept for its own card and every card after it */
                    if (world_items_3d && !glow && o->item != 0xAD) {
                        /* (2026-12-07) as a mesh within WORLD_ITEMS_NEAR tiles of the eye; further its picture (small
                           and dark there), its body kept all the same (it does not fall again as the eye comes near) */
                        float ex = pos[0] - world_items_eye[0], ez = pos[2] - world_items_eye[2];
                        int near = world_items_eye[0] < 0 || ex * ex + ez * ez < WORLD_ITEMS_NEAR * WORLD_ITEMS_NEAR;
                        int room = cap - n - 6 - 6 * left;
                        int mv = item_mesh_place(m, pic, o->quality, i, pos, o->heading, out + n, room, !near ? -1 : room > 0);
                        if (mv) { n += mv; i = o->next; continue; }
                        if (near && item_mesh_of(pic)) fell_back++;   /* (it has a mesh: no room for it) */
                    }
                    n += card(m, out + n, pos, pic, m->sprite_w[pic], m->sprite_h[pic], sprite_unit(m, pic), glow ? 4 : glass ? 3.3f : o->item == ITEM_GRASS ? 3.22f : world_item_metal(o->item) ? 3.15f : 3);
                    for (int k = n - 6; k < n; k++) out[k].nrm[1] -= sprite_sink(m, pic);
                    if (o->item == 0xAD)   /* the ankh's picture brighter, gold (its pixels are dark) */
                        for (int k = n - 6; k < n; k++) out[k].color[0] = 2.2f, out[k].color[1] = 1.9f, out[k].color[2] = 1.1f;
                }
                i = o->next;
            }
        }
    /* the wall decorations: flat on the wall they touch */
    for (int tz = 0; tz < 64; tz++)
        for (int tx = 0; tx < 64; tx++)
            for (int i = lv->tile[tz * 64 + tx].first_object, guard = 0; i > 0 && i < 1024 && guard < 1024; i = lv->obj[i].next, guard++) {
                const Object *o = &lv->obj[i];
                int cell = world_decal_cell(o);
                if (cell < 0 || cell >= 512 || !m->sprite_w[cell] || n + 6 > cap) continue;
                float c[3], nrm[3];
                world_decal_place(lv, tx, tz, o, c, nrm);
                float px = DECAL_SCALE / (float)MAX(m->sprite_div[cell], 1), w = m->sprite_w[cell] * px, h = m->sprite_h[cell] * px;
                float r[3] = {-nrm[2], 0, nrm[0]}; /* right, as seen by someone facing the wall */
                float a[3] = {c[0] - r[0] * w * 0.5f, c[1] - h * 0.5f, c[2] - r[2] * w * 0.5f};
                float b[3] = {c[0] + r[0] * w * 0.5f, c[1] - h * 0.5f, c[2] + r[2] * w * 0.5f};
                float rect[4] = {(float)m->sprite_x[cell], (float)m->sprite_y[cell], (float)m->sprite_w[cell], (float)m->sprite_h[cell]};
                n += quad(out + n, a, b, c[1] + h * 0.5f, c[1] + h * 0.5f, 0, m->sprite_w[cell] - 0.001f, 0, m->sprite_h[cell] - 0.001f, rect, nrm);
            }
    /* the burning torches on the walls: the lit torch picture (0x95) below the flame's light */
    const int lit_torch = 0x95; /* "a_lit torch" (strings block 4: 0x94 is the lit lantern) */
    for (int k = 0; k < nl; k++) {
        if (l[k].kind != LIGHT_WALL_TORCH || !m->sprite_w[lit_torch] || n + 6 > cap) continue;
        /* only a torch hung on a wall has a facing (lights.c); the burning things' lights (a blow's spark, an
           explosion, an ankh, a lantern lying lit) flicker as LIGHT_WALL_TORCH too but are drawn by themselves */
        if (l[k].facing[0] == 0.0f && l[k].facing[1] == 0.0f) continue;
        /* (2026-12-15 review) sprite_unit, not SPRITE_SCALE: a higher-detail torch picture stays the original's size */
        float s = sprite_unit(m, lit_torch) * 1.6f, pos[3] = {l[k].pos[0], l[k].pos[1] - m->sprite_h[lit_torch] * s * 0.8f, l[k].pos[2]};
        n += card(m, out + n, pos, lit_torch, m->sprite_w[lit_torch], m->sprite_h[lit_torch], s, 4);
    }
    if (fell_back && warned_lv != lv)
        warned_lv = lv, RLOG_W("world", "world items 3D: %d items drawn as pictures, no room for their meshes (%d vertices)", fell_back, cap);
    return n;
}
/* (2026-12-07, MCP: so it cannot stay silent) how many item meshes (NNN.obj) the folder has */
int world_items_count(void)
{
    char path[700];
    struct stat st;
    int got = 0;
    if (!world_items_dir[0]) return 0;
    for (int k = 0; k < 0x140; k++) {
        snprintf(path, sizeof path, "%s/%03d.obj", world_items_dir, k);
        if (!stat(path, &st)) got++;
    }
    return got;
}

/* ---- the original's 3D models (models.h) ---- */

/* the colour of a texture: its first pixel (DRAWOBJ.C's do_rect for flag 0x20 models: seg009_38C's first byte),
 * from our atlas, RGB 0..1 */
static void atlas_colour(const Mesh *m, const float rect[4], float rgb[3]) {
    int x = (int)rect[0], y = (int)rect[1];
    if (!m->atlas || x < 0 || y < 0 || x >= ATLAS_SIZE || y >= m->atlas_h) { rgb[0] = rgb[1] = rgb[2] = 0.5f; return; }
    const u8 *p = m->atlas + ((size_t)y * ATLAS_SIZE + (size_t)x) * 4;
    rgb[0] = p[0] / 255.0f, rgb[1] = p[1] / 255.0f, rgb[2] = p[2] / 255.0f;
}
static void wall_rect(const Level *lv, const Tile *t, float r[4]) {
    int wt = lv->walls[t->wall % 48];
    r[0] = (float)(wt % 16 * 64), r[1] = (float)(wt / 16 * 64), r[2] = 64, r[3] = 64;
}
static void inst_init(ModelInst *mi, int model, const float pos[3], float turn) {
    memset(mi, 0, sizeof *mi);
    mi->model = model;
    memcpy(mi->pos, pos, 12);
    mi->turn = turn;
    mi->var0_rgb[0] = -1;
    mi->kind_tex = 5, mi->kind_flat = 1;
    const unsigned char *cols = models_cols(model);
    for (int i = 0; i < MCOL_NCOLS(cols[0]) && i < 3; i++) mi->vars[i] = cols[1 + i];
}

/* the keyhole's pixels: the clear ones at the lock (the free side's first KEY_X columns) that no way leads from to the
 * picture's edge without crossing drawn ones, in a patch of at most KEY_MAX (a gap between planks is a longer one) */
#define KEY_X 7
#define KEY_MAX 24
static void leaf_keyhole(const bool on[64][32], bool key[64][32]) {
    bool seen[64][32] = {0};
    memset(key, 0, 64 * 32 * sizeof(bool));
    for (int s = 0; s < 64 * 32; s++) {
        short q[64 * 32];
        int n = 0;
        bool in = true;
        if (on[s / 32][s % 32] || seen[s / 32][s % 32]) continue;
        q[n++] = (short)s, seen[s / 32][s % 32] = true;
        for (int i = 0; i < n; i++) {
            static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
            int x = q[i] % 32, y = q[i] / 32;
            if (x >= KEY_X) in = false;
            for (int k = 0; k < 4; k++) {
                int a = x + DX[k], b = y + DY[k];
                if (a < 0 || b < 0 || a >= 32 || b >= 64) { in = false; continue; }
                if (!on[b][a] && !seen[b][a]) seen[b][a] = true, q[n++] = (short)(b * 32 + a);
            }
        }
        if (in && n <= KEY_MAX) for (int i = 0; i < n; i++) key[q[i] / 32][q[i] % 32] = true;
    }
}
/* Locate the six-pixel cross from the picture, independent of its height. */
static bool leaf_cross(const bool key[64][32], int *cx, int *cy) {
    int n = 0, x = 0, y = 0;
    for (int j = 0; j < 64; j++) for (int i = 0; i < KEY_X; i++)
        if (key[j][i]) { if (!n) x = i, y = j; n++; }
    *cx = x; *cy = y;
    return n == 6 && y < 61 && x > 0 && key[y+1][x-1] && key[y+1][x] && key[y+1][x+1]
           && key[y+2][x] && key[y+3][x];
}
/* The leaf as a solid. The original's (model 14) is its picture twice, 1/32 of a tile apart, and a box's flat edge round
 * them: the pictures are cut out (a clear column at a side, gaps between planks, hinges that stand out), so the edge
 * stood free of the wood, with the far picture showing between. Here the picture's drawn part fills the opening, and
 * each border of it, the gaps' and the keyhole's too, has a side as deep as the leaf, in the picture's own wood or iron
 * from a pixel in (its border is a dark outline); the keyhole's are plain dark (the plate's bright steel in so small a
 * hole looked like bits of metal in it: the user). An open leaf turns on its corner, which put its hinge side out through
 * the far face of the frame (from lo to hi along the passage, axis ax): it is moved in to that face. v: the placed model's 36 vertices, taken over; DOOR_VERTS at most */
#define LEAF_W 32
#define LEAF_H 64
#define LEAF_TOP 12   /* (the opening's top in the picture: 13/16 of a tile) */
typedef struct { float o[3], u[3], v[3], w[3]; } LeafAt;   /* a corner, a picture pixel across and down, through the leaf */
static bool leaf_at(const Vertex *v, float div, LeafAt *a) {
    float o[2][3];
    for (int s = 0; s < 2; s++) {
        const Vertex *p = v + s * 6;
        float u1 = (p[1].uv[0] - p[0].uv[0]) / div, v1 = (p[1].uv[1] - p[0].uv[1]) / div;
        float u2 = (p[2].uv[0] - p[0].uv[0]) / div, v2 = (p[2].uv[1] - p[0].uv[1]) / div, det = u1 * v2 - u2 * v1;
        if (fabsf(det) < 1e-3f) return false;
        for (int c = 0; c < 3; c++) {
            float e1 = p[1].pos[c] - p[0].pos[c], e2 = p[2].pos[c] - p[0].pos[c];
            a->u[c] = (e1 * v2 - e2 * v1) / det, a->v[c] = (e2 * u1 - e1 * u2) / det;
            o[s][c] = p[0].pos[c] - a->u[c] * p[0].uv[0] / div - a->v[c] * p[0].uv[1] / div;
        }
    }
    for (int c = 0; c < 3; c++) a->o[c] = o[0][c], a->w[c] = o[1][c] - o[0][c];
    return true;
}
static int leaf_solid(const Mesh *m, const float rect[4], int ax, float lo, float hi, Vertex *v, int nv, int cap) {
    bool on[LEAF_H][LEAF_W], key[LEAF_H][LEAF_W];
    int l = LEAF_W, r = 0, t = LEAF_H, b = 0, n = 0;
    float div = rect[2] / LEAF_W;
    LeafAt a;
    if (nv != 36 || !m->atlas || !leaf_at(v, div, &a)) return nv;
    for (int y = 0; y < LEAF_H; y++)
        for (int x = 0; x < LEAF_W; x++) {
            size_t px = (size_t)(rect[0] + ((float)x + 0.5f) * div), py = (size_t)(rect[1] + ((float)y + 0.5f) * div);
            on[y][x] = m->atlas[(py * ATLAS_SIZE + px) * 4 + 3] > 127;
            if (on[y][x]) l = MIN(l, x), r = MAX(r, x + 1), t = MIN(t, y), b = MAX(b, y + 1);
        }
    if (r <= l || b <= t) return nv;
    leaf_keyhole(on, key);
    /* Original 005 has a single opaque texel suspended in the cross.
     * Open only this pattern, keeping the source picture intact. */
    for (int y = 1; y < LEAF_H - 2; y++) for (int x = 1; x < KEY_X - 1; x++) {
        if (on[y][x] && key[y-1][x] && key[y+1][x] && key[y+2][x] &&
            key[y][x-1] && key[y][x+1]) {
            on[y][x] = false;
            key[y][x] = true;
        }
    }
    int cx, cy;
    bool cross = leaf_cross(key, &cx, &cy);
    float h0 = a.o[ax] + a.u[ax] * LEAF_W, h1 = h0 + a.w[ax];   /* (the hinge side's two corners; pixel 0 is the free side) */
    if (a.o[ax] + a.w[ax] * 0.5f > (lo + hi) * 0.5f) a.o[ax] += MAX(0, lo - MIN(h0, h1));
    else a.o[ax] -= MAX(0, MAX(h0, h1) - hi);
    float su = (float)LEAF_W / (float)(r - l), sv = (float)(LEAF_H - LEAF_TOP) / (float)(b - t);
    /* the place of picture pixel corner (x, y), at the near (0) or far (1) face */
#define LP(P, x, y, s) for (int c_ = 0; c_ < 3; c_++) (P)[c_] = a.o[c_] + a.u[c_] * ((float)((x) - l) * su) + a.v[c_] * (LEAF_TOP + (float)((y) - t) * sv) + a.w[c_] * (float)(s)
    float p[4][3], wl = sqrtf(a.w[0] * a.w[0] + a.w[1] * a.w[1] + a.w[2] * a.w[2]);
    if (wl < 1e-5f) return nv;
    /* One closed surface. Each face is the same grid with the five
     * cells of the cross omitted. Each boundary edge sweeps through
     * the leaf, so a welded export has no T-junctions or internal caps. */
    if (cross && cx-1 > l && cx+2 < r && cy > t && cy+4 < b) {
        static const int dx[4] = {0,1,1,0}, dy[4] = {1,1,0,0};
        static const int nx[4] = {0,1,0,-1}, ny[4] = {1,0,-1,0};
        static const float none[4], blank[4][2];
        const float lip = div > 1 ? 0.375f : 0;
        const float depth = lip ? 0.12f : 0;
        const float x[6] = {l,cx-1,cx,cx+1,cx+2,r}, y[6] = {t,cy,cy+1,cy+2,cy+4,b};
        const float offset[6] = {0,-lip,-lip,lip,lip,0};
        /* 40 face quads, 20 outside, 12 inside and optionally 24 bevels. */
        if (cap < (lip ? 576 : 432)) return nv;
#define CUT(X,Y) (((X)==2 && (Y)>=1 && (Y)<=3) || ((Y)==2 && (X)>=1 && (X)<=3))
        for (int row = 0; row < 5; row++) for (int col = 0; col < 5; col++) {
            if (CUT(col,row)) continue;
            float face[2][4][3];
            for (int side = 0; side < 2; side++) {
                float uv[4][2], normal[3];
                for (int c = 0; c < 3; c++) normal[c] = (side ? 1 : -1) * a.w[c] / wl;
                for (int j = 0; j < 4; j++) {
                    int ix = col + dx[j], iy = row + dy[j], at = side ? 3-j : j;
                    float u = x[ix] + offset[ix], w = y[iy] + offset[iy];
                    LP(face[side][j], u, w, side);
                    memcpy(p[at], face[side][j], sizeof p[at]);
                    uv[at][0] = u * div;
                    uv[at][1] = w * div;
                }
                n += quad4(v+n, p, uv, rect, normal, 5);
            }
            for (int j = 0; j < 4; j++) {
                int u = col + nx[j], w = row + ny[j], next = (j+1)%4;
                bool inner = CUT(u,w);
                if (!inner && u >= 0 && u < 5 && w >= 0 && w < 5) continue;
                float axis[3], length = 0;
                for (int c = 0; c < 3; c++) {
                    axis[c] = nx[j]*su*a.u[c] + ny[j]*sv*a.v[c];
                    length += axis[c]*axis[c];
                }
                length = sqrtf(length);
                for (int c = 0; c < 3; c++) axis[c] /= length;
                float ring[2][4][3];
                memcpy(ring, face, sizeof ring);
                if (inner && lip) {
                    for (int side = 0; side < 2; side++) {
                        float sign = side ? -1 : 1, normal[3];
                        float slope = lip * length / (depth * wl);
                        for (int c = 0; c < 3; c++)
                            normal[c] = (axis[c] - sign*slope*a.w[c]/wl)/sqrtf(1+slope*slope);
                        for (int end = 0; end < 2; end++) {
                            int k = end == side ? next : j;
                            memcpy(p[end], ring[side][k], sizeof p[end]);
                            LP(ring[side][k], x[col+dx[k]], y[row+dy[k]], side+sign*depth);
                            memcpy(p[3-end], ring[side][k], sizeof p[end]);
                        }
                        quad4(v+n, p, blank, none, normal, 1);
                        for (int q = 0; q < 6; q++) {
                            float tone = (q == 0 || q == 1 || q == 3) ? 0.51f : 0.20f;
                            v[n+q].color[0] = v[n+q].color[1] = tone;
                            v[n+q].color[2] = tone * 1.04f;
                        }
                        n += 6;
                    }
                }
                memcpy(p[0],ring[0][next],sizeof p[0]);
                memcpy(p[1],ring[0][j],sizeof p[1]);
                memcpy(p[2],ring[1][j],sizeof p[2]);
                memcpy(p[3],ring[1][next],sizeof p[3]);
                if (inner) {
                    quad4(v+n,p,blank,none,axis,1);
                    for (int q = 0; q < 6; q++) for (int c = 0; c < 3; c++) v[n+q].color[c] = 0.015f;
                    n += 6;
                } else {
                    float uv[4][2];
                    for (int q = 0; q < 4; q++) {
                        int k = q == 0 || q == 3 ? next : j;
                        float d = q < 2 ? 1.05f : 1.95f;
                        int ix = col+dx[k], iy = row+dy[k];
                        uv[q][0] = (x[ix]+offset[ix]-nx[j]*d)*div;
                        uv[q][1] = (y[iy]+offset[iy]-ny[j]*d)*div;
                        /* Grain runs across the solid top cap. Rotate a strip
                         * of the unbroken middle board clear of both straps. */
                        if (ny[j] < 0 && t == 13 && !on[32][15]) {
                            uv[q][0] = (10.0f+d)*div;
                            uv[q][1] = (30.0f + 20.0f*(x[ix]+offset[ix]-l)/(r-l))*div;
                        }
                    }
                    n += quad4(v+n,p,uv,rect,axis,5);
                }
            }
        }
#undef CUT
        return n;
    }
    /* Split both faces at changes in the key silhouette. An empty span
     * emits no triangles, even for picking and rays that ignore alpha.
     */
    float y0 = (float)t;
    for (int y = t, next; y < b; y = next) {
        next = y + 1;
        while (next < b && !memcmp(key[y], key[next], KEY_X * sizeof(bool))) next++;
        float y1 = (float)next;
        for (int x = l; x < r;) {
            if (key[y][x]) { x++; continue; }
            int start = x++;
            while (x < r && !key[y][x]) x++;
            float x0 = start, x1 = x;
            float u0 = x0 * div, u1 = x1 * div, v0 = y0 * div, v1 = y1 * div;
            float uv[4][2] = {{u0, v1}, {u1, v1}, {u1, v0}, {u0, v0}};
            if (n + 12 > cap) return n;
            for (int s = 0; s < 2; s++) {
                float k = (s ? 1.0f : -1.0f) / wl, nn[3] = {a.w[0]*k, a.w[1]*k, a.w[2]*k};
                LP(p[0], x0, y1, s); LP(p[1], x1, y1, s);
                LP(p[2], x1, y0, s); LP(p[3], x0, y0, s);
                n += quad4(v + n, p, uv, rect, nn, 5);
            }
        }
        y0 = y1;
    }
    /* the sides: along each line between two columns (way 0) or two rows (1), a run of pixels drawn on one side only */
#define ON(line, i) ((line) >= 0 && (line) < across && (way ? on[line][i] : on[i][line]))
    for (int way = 0; way < 2; way++) {
        int across = way ? LEAF_H : LEAF_W, along = way ? LEAF_W : LEAF_H;
        const float *dir = way ? a.v : a.u;
        float dl = sqrtf(dir[0] * dir[0] + dir[1] * dir[1] + dir[2] * dir[2]);
        for (int q = 0; q <= across; q++)
            for (int i = 0; i < along; ) {
                int back = ON(q - 1, i), front = ON(q, i), i0 = i++;
                if (back == front) continue;
                int in = front ? 1 : -1, first = front ? q : q - 1;   /* (first: the run's own line of pixels) */
                /* a pixel in, two wide, where that much is drawn: 0-2 lines more past the first */
                /* (beside the keyhole, 3: the picture's row above it, or the hole is on the leaf's edge as a notch) */
#define KEYED(i) (!way && first + in * 3 >= 0 && first + in * 3 < across && (key[i][first + in] || key[i][first + in * 2] || key[i][first + in * 3]))
#define DEEP(i) (KEYED(i) ? 3 : !ON(first + in, i) ? 0 : ON(first + in * 2, i) ? 2 : 1)
                int deep = DEEP(i0);
                while (i < along && ON(q - 1, i) == back && ON(q, i) == front && DEEP(i) == deep) i++;
                int above = deep == 3 ? MAX(0, i0 - 1) : -1;
#undef DEEP
#undef KEYED
                if (n + 6 > cap) return n;
                float c0 = ((float)(first + in * (deep > 0)) + (front ? 0.02f : 0.98f)) * div, c1 = c0 + (float)in * (deep > 1 ? 1.96f : 0.96f) * div;
                float e0 = i0 * div + 0.001f, e1 = i * div - 0.001f;
                if (above >= 0) e0 = ((float)above + 0.1f) * div, e1 = ((float)above + 0.5f) * div;
                float k = -(float)in / dl, nn[3] = {dir[0] * k, dir[1] * k, dir[2] * k};
                float uv[4][2] = {{c0, e0}, {c1, e0}, {c1, e1}, {c0, e1}};
                if (way) for (int j = 0; j < 4; j++) { float x = uv[j][0]; uv[j][0] = uv[j][1], uv[j][1] = x; }
                for (int j = 0; j < 4; j++) {
                    int e = j < 2 ? i0 : i, far = j == 1 || j == 2;
                    LP(p[j], way ? e : q, way ? q : e, far);
                }
                int hole = front ? q - 1 : q;   /* (the clear side's line) */
                if (hole >= 0 && hole < across && (way ? key[hole][i0] : key[i0][hole])) {
                    static const float none[4];
                    quad4(v + n, p, uv, none, nn, 1);
                    for (int j = 0; j < 6; j++) v[n+j].color[0] = v[n+j].color[1] = v[n+j].color[2] = 0.015f;
                    n += 6;
                } else n += quad4(v + n, p, uv, rect, nn, 5);
            }
    }
#undef ON
#undef LP
    return n;
}
/* the frame's faces inside the opening, one flat colour in the original: the wall's own stone, a pixel of it as big as on
 * the wall */
static void frame_stone(Vertex *v, int nv, const float wrect[4], float ceil) {
    for (int i = 0; i < nv; i++) {
        if (v[i].rect[2] > 0) continue;
        const float *p = v[i].pos;
        bool level = fabsf(v[i].nrm[1]) > 0.5f, x = fabsf(v[i].nrm[0]) > 0.5f;
        v[i].uv[0] = (level || !x ? p[0] - floorf(p[0]) : p[2] - floorf(p[2])) * 64;
        v[i].uv[1] = level ? (p[2] - floorf(p[2])) * 64 : (ceil - p[1]) * 64;
        memcpy(v[i].rect, wrect, 16);
        v[i].color[0] = v[i].color[1] = v[i].color[2] = 1, v[i].color[3] = 5;
    }
}

int world_door_model_quads(const Level *lv, const Mesh *m, const Door *d, const Object *o, Vertex *out, int cap) {
    if (!models_ready()) return 0;
    const Tile *t = &lv->tile[d->tz * 64 + d->tx];
    int k = d->item & 7, steps = o->flags & 7;
    bool portcullis = k == 6, secret = k == 7, moving = o->item == 0x1CF;
    float pos[3], wrect[4], ceil = level_ceil_y(), turn = (float)d->heading / 8.0f;
    world_object_pos(lv, d->tx, d->tz, o, pos);
    /* do_door: an open door's object stands 0x18 higher (OpenDoor's SET_Z + 0x18); the drawing takes it off again
     * (objyloc -= 0xC0), a moving door's always; a portcullis is raised by its steps instead */
    if (!portcullis && (steps || moving)) pos[1] -= 0.75f;
    wall_rect(lv, t, wrect);
    int n = 0, ax = d->heading == 0 || d->heading == 4 ? 2 : 0;   /* (ax: along the passage) */
    float lo = 1e9f, hi = -1e9f;
    /* the frame: model 1, the wall's texture, its colour the texture's own; variable 3 the open steps (the portcullis
     * counts as open: its bars are the opening); the delta point reaches the ceiling from 0xD0 up */
    {
        /* a portcullis's object rises 0x30 a step as it opens (its leaf drawn there); do_door draws the frame at
         * oldz = objyloc - steps * 0x30, where the door stands shut, and its delta from that (h = 0x400 - oldz - 0xD0):
         * the frame drawn at the object's height lifted the whole wall with the bars (the user's save, 2026-11-13) */
        float fpos[3] = { pos[0], pos[1], pos[2] };
        if (portcullis) fpos[1] -= (float)steps * 0.1875f;
        ModelInst mi;
        inst_init(&mi, 1, fpos, turn);
        memcpy(mi.rect, wrect, 16);
        atlas_colour(m, wrect, mi.var0_rgb);
        mi.vars[3] = portcullis ? steps + 1 : (d->open > 0.001f ? 1 : 0);   /* do_door: Clk(3) = steps + 1 for a portcullis */
        mi.delta_y = ceil - fpos[1] - 0.8125f;
        /* do_door's texture height for the lintel: (cTmDm^2 >> 8) x h - 1, h = 0x400 - objyloc - 0xD0 (the way from the
           opening's top to the ceiling, 0x100 a tile): the texture runs h / 0x100 times down it, hung from the ceiling
           as the walls' are (it was the whole texture squeezed into the strip); BE restores the full height for the posts */
        mi.tex_vscale = mi.delta_y > 0.001f ? mi.delta_y : 0.001f;
        n += models_place(&mi, out + n, cap - n);
        frame_stone(out, n, wrect, ceil);
        for (int i = 0; i < n; i++) lo = MIN(lo, out[i].pos[ax]), hi = MAX(hi, out[i].pos[ax]);
    }
    /* the leaf */
    {
        ModelInst mi;
        int model = portcullis ? 12 : secret ? 15 : 14;
        bool pictured = false;
        inst_init(&mi, model, pos, turn);
        mi.vars[3] = portcullis ? steps + 1 : (d->open > 0.001f ? 1 : 0);
        if (portcullis) {
            /* raised by its steps (0 to 4, USEITEMS.C's moveDoor): variable 5 the steps, the delta point the bars'
             * height left, 0xD0 less 0x30 a step. The steps are the object's own (do_door: OBJ_FLAGS & 7), which
             * EFFECT.C's do_animobj counts up a frame at a time as it raises the object 6 a frame: our own swing
             * timer (d->open) ran ahead of the object's height, so a rising portcullis was stubs at once, carried
             * up bare (the user, 2026-11-15: "when they go up the bars are not rendered") */
            int st = steps > 4 ? 4 : steps;
            mi.vars[5] = st;
            mi.delta_y = 0.8125f - 0.1875f * (float)st;
        } else {
            /* swung on its hinge by dir sixteenths of a turn: the steps toward the side its door-dir bit says, as
             * do_door's Clk(5) = dir << 12. An open swing door rests at 5 steps, 112.5 degrees (USEITEMS.C moveDoor's
             * len 5; EFFECT.C adds a step a frame), not 4 (90 degrees, the portcullis's count): ours stood 22.5
             * degrees off the leaf the original's pick knows, so from the side away from its swing the leaf seen
             * could not be pointed at (the user, 2026-11-16: "cannot target the door from one side") */
            int doordir = (o->flags >> 4) & 1;
            float dir = d->open * 5.0f * (doordir ? 1.0f : -1.0f);
            mi.vars[5] = (int)(dir * 4096.0f);
            if (secret) { memcpy(mi.rect, wrect, 16); atlas_colour(m, wrect, mi.var0_rgb); }
            else {
                int pic = k < 6 ? lv->doors[k] : -1;
                if (pic >= 0 && pic < 16 && m->door_w[pic]) door_rect(m, pic, mi.rect), pictured = true;
                else memcpy(mi.rect, wrect, 16);
            }
        }
        int nv = models_place(&mi, out + n, cap - n);
        n += pictured ? leaf_solid(m, mi.rect, ax, lo, hi, out + n, nv, cap - n) : nv;
    }
    return n;
}

static void floor_rect_of(int i, float r[4]) { r[0] = (float)(i % 32 * 32), r[1] = (float)(896 + i / 32 * 32), r[2] = r[3] = 32; }

int world_model_boxes(const Level *lv, int *item, float (*lo)[3], float (*hi)[3], int cap) {
    static Vertex v[4096];
    int n = 0;
    if (!models_ready()) return 0;
    for (int t = 0; t < 64 * 64 && n < cap; t++)
        for (int i = lv->tile[t].first_object, guard = 0; i > 0 && i < 1024 && guard < 1024 && n < cap; i = lv->obj[i].next, guard++) {
            const Object *o = &lv->obj[i];
            if (o->item < 0x150 || o->item > 0x16C || ((o->flags >> 5) & 1)) continue;   /* (0x16D-0x16F: wall panels) */
            if (o->item == 0x165 || o->item == 0x166) continue;                         /* gravestones, writings: decals */
            int model = models_for_item(o->item);
            if (model < 0 || model == 16 || model == 17) continue;                      /* (16, 17: the lever and switch plates) */
            float pos[3];
            ModelInst mi;
            world_object_pos(lv, t % 64, t / 64, o, pos);
            inst_init(&mi, model, pos, (float)o->heading / 8.0f);
            if (models_cols(model)[0] & MCOL_DELTA) mi.delta_y = level_ceil_y() - pos[1];
            int nv = models_place(&mi, v, 4096);
            if (nv < 3) continue;
            for (int k = 0; k < 3; k++) lo[n][k] = hi[n][k] = v[0].pos[k];
            for (int j = 1; j < nv; j++)
                for (int k = 0; k < 3; k++) {
                    if (v[j].pos[k] < lo[n][k]) lo[n][k] = v[j].pos[k];
                    if (v[j].pos[k] > hi[n][k]) hi[n][k] = v[j].pos[k];
                }
            item[n++] = o->item;
        }
    return n;
}
int world_model_quads(const Level *lv, const Mesh *m, Vertex *out, int cap) {
    static const int rect_flagcol[2] = {0xE4, 0x66};
    int n = 0;
    if (!models_ready()) return 0;
    for (int t = 0; t < 64 * 64; t++)
        for (int i = lv->tile[t].first_object, guard = 0; i > 0 && i < 1024 && guard < 1024; i = lv->obj[i].next, guard++) {
            const Object *o = &lv->obj[i];
            /* an arrow or a bolt lying about or in flight (0x11, 0x12; COMOBJ.DAT render type 2): do_obj takes
             * item & 0x3F - 0x10 into rect_sub as for 0x151 / 0x152, model 8 (we drew the inventory's picture) */
            int arrow = o->item == 0x11 || o->item == 0x12;
            if ((!arrow && (o->item < 0x150 || o->item > 0x16F)) || ((o->flags >> 5) & 1)) continue;
            if (o->item == 0x165 || o->item == 0x166) continue;    /* gravestones and writings: our decals (world_decal_cell) */
            int model = arrow ? models_for_item(0x140 + o->item) : models_for_item(o->item);
            /* the special wall panels (0x16D, 0x16E, 0x16F; DRAWOBJ.C do_obj's type 3, not minor 3): model 0x16 with the
             * level's wall texture number `owner` (txtwal(0, sqmod, 4, owner); do_rect(0x16, o, -1, owner)). rect_sub
             * has no model for them, so we drew none: the archway pictures at the foot of the stairs between the
             * levels were missing (the user, 2026-11-15: "it teleports me to the second level but there is no door or
             * anything here"; level 1's 7,34 and 27,20, owner 47 = texture 137, the dark arch) */
            int panel = o->item >= 0x16D && o->item <= 0x16F;   /* (0x16D too: level 9's 112, render type 3) */
            if (panel) model = 0x16;
            if (model < 0) continue;
            const unsigned char *cols = models_cols(model);
            int oflags = o->flags & 0xF;
            float pos[3];
            world_object_pos(lv, t % 64, t / 64, o, pos);
            if (model == 16 || model == 17 || panel) {
                /* the tmap lever and switch plates (0x161, 0x162): one face on the wall's base plane, under our stones'
                 * relief (0.035), which showed it as slivers through the mortar (the user, 2026-11-13: level 1's levers
                 * at 56-59,45). Moved off the wall into the room as the decals are (world_decal_place's 0.045);
                 * presentation only */
                float a = o->heading * 0.785398f;
                pos[0] -= sinf(a) * 0.045f, pos[2] -= cosf(a) * 0.045f;
            }
            ModelInst mi;
            /* every model turned by the object's heading (DRAWOBJ.C do_rect, heading -1: head from OBJ_HEADING
             * whatever the flags; 0x40 adds only the pitch and fine heading of an untextured model). A bridge (flags
             * 0x11) drawn unturned sat an eighth of a tile off its tile (the user, 2026-11-13: level 1's high bridge) */
            inst_init(&mi, model, pos, (float)o->heading / 8.0f);
            if (cols[0] & MCOL_DELTA) mi.delta_y = level_ceil_y() - pos[1];
            if (panel) {
                int wt = lv->walls[o->owner % 48];
                mi.rect[0] = (float)(wt % 16 * 64), mi.rect[1] = (float)(wt / 16 * 64), mi.rect[2] = 64, mi.rect[3] = 64;
            } else if (cols[0] & MCOL_TEXTURED) {
                int first = cols[3], count = (first >> 5) + 1;
                if (model == 2 && oflags >= count) {
                    /* the bridge over water: the level's floor texture oflags - count (do_rect's txtflr) */
                    floor_rect_of(lv->floors[(oflags - count) % 10], mi.rect);
                } else {
                    int q = (first & 0x1F) + oflags % count, cell = TMOBJ_CELL + q;
                    if (q < 32 && cell < 512 && m->sprite_w[cell]) {
                        mi.rect[0] = (float)m->sprite_x[cell], mi.rect[1] = (float)m->sprite_y[cell];
                        mi.rect[2] = m->sprite_w[cell], mi.rect[3] = m->sprite_h[cell];
                    }
                }
                if (model == 2) mi.vars[11] = rect_flagcol[oflags & 1];
            }
            if ((cols[0] & MCOL_TEXCOL) && mi.rect[2] > 0) atlas_colour(m, mi.rect, mi.var0_rgb);
            n += models_place(&mi, out + n, cap - n);
            if (n + 3 > cap) return n;
        }
    return n;
}

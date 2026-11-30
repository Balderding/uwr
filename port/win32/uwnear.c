/* uwnear.c: the sound close to you and at your feet (uwnear.h; 2026-11-29, work\steps\RESEARCH-distance.md and
   RESEARCH-binaural.md). Presentation only: when and how loud the game plays a sound stays the game's.

   Threads: uwnear_set / uwnear_feet_path come from the game's side (whole ints and a path, read by the audio's side
   as they are); uwnear_start / _stop from uwst_init and release_all; uwnear_dry / _close / _head from uwsteam.c's
   block(), the audio's side alone, which owns the voices' filter states below. */
#define WIN32_LEAN_AND_MEAN
#include "uwos.h"   /* windows.h on Windows (GetProcAddress) */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "phonon.h"
#include "uwsteam.h"
#include "uwnear.h"
#include "rlog.h"

#define NV UWST_VOICES
#define MAXF 1024            /* the longest block (UWST_FRAME is 512) */
#define DLY 128              /* D's delay line (0.67 ms is 32 frames at 48 kHz) */
#define PI_F 3.14159265f

/* the rows (uwaudio.c tune_read): C, D's dial 0-9, E, F */
static volatile LONG close_on = 1, nf_level = 3, feet_head_on = 1, feet_lower_on = 1;
static char feet_path[800];
static int rate = 48000;
/* E: the feet's head (NULL: none of its own; shared: it is the chosen head itself, not ours to release) */
static IPLHRTF feet_hrtf;
static int feet_shared;
static __typeof__(iplHRTFRelease) *p_release;

/* a biquad (direct form I) */
typedef struct { float b0, b1, b2, a1, a2; } Biq;
typedef struct { float x1, x2, y1, y2; } BiqS;
static Biq shelf;            /* F: -4 dB above 3 kHz (RBJ high shelf, S = 1) */
static float lp_a;           /* D: the one-pole low pass at 1 kHz, twice over (a 2nd-order Linkwitz-Riley low band) */
static int dly_n = 32;       /* D: 0.67 ms in frames */

static struct {
    float cg;                /* C: the gain at the end of the last block */
    BiqS sh;                 /* F's memory */
    float lp1, lp2;          /* D's low band's memory */
    float ring[DLY];         /* D's delay */
    int at;
    float ng, guard;         /* D: its gain at the end of the last block; the clip guard's share (1 none) */
    float in[MAXF];          /* D: this block's sound itself, as uwnear_dry had it (before C) */
    int n, have;
} V[NV];

void uwnear_set(int c, int nf, int fh, int fl)
{
    InterlockedExchange(&close_on, c != 0);
    InterlockedExchange(&nf_level, nf < 0 ? 0 : nf > 9 ? 9 : nf);
    InterlockedExchange(&feet_head_on, fh != 0);
    InterlockedExchange(&feet_lower_on, fl != 0);
}
void uwnear_feet_path(const char *p) { snprintf(feet_path, sizeof feet_path, "%s", p ? p : ""); }

float uwnear_fall(float d, float range)
{
    float g, f0 = 0.75f * range;
    if (range < 1.0f) range = 1.0f;
    if (d >= range) return 0;
    g = d <= 1.0f ? 1.0f : powf(d, -0.75f);
    if (d > f0 && range > f0) g *= 0.5f * (1.0f + cosf(PI_F * (d - f0) / (range - f0)));
    return g;
}

float uwnear_close_gain(float d)
{
    float g = 1.0f / (d > 1.0f / 3.0f ? d : 1.0f / 3.0f);
    return g < 1.0f ? 1.0f : g > 3.0f ? 3.0f : g;
}

/* the filters for the rate */
void uwnear_rate(int r)
{
    float A = powf(10.0f, -4.0f / 40.0f), w = 2.0f * PI_F * 3000.0f / (float)r, c = cosf(w), s = sinf(w);
    float al = s / 2.0f * sqrtf(2.0f), sa = 2.0f * sqrtf(A) * al;
    float a0 = (A + 1) - (A - 1) * c + sa;
    rate = r > 0 ? r : 48000;
    shelf.b0 = A * ((A + 1) + (A - 1) * c + sa) / a0;
    shelf.b1 = -2.0f * A * ((A - 1) + (A + 1) * c) / a0;
    shelf.b2 = A * ((A + 1) + (A - 1) * c - sa) / a0;
    shelf.a1 = 2.0f * ((A - 1) - (A + 1) * c) / a0;
    shelf.a2 = ((A + 1) - (A - 1) * c - sa) / a0;
    lp_a = 1.0f - expf(-2.0f * PI_F * 1000.0f / (float)rate);
    dly_n = (int)(0.00066667f * (float)rate + 0.5f);
    if (dly_n < 1) dly_n = 1;
    if (dly_n > DLY - 1) dly_n = DLY - 1;
}

/* the last part of a path, its case ignored (the same head under another folder's spelling) */
static int same_file(const char *a, const char *b)
{
    const char *x = a, *y = b;
    for (const char *p = a; *p; p++) if (*p == '/' || *p == '\\') x = p + 1;
    for (const char *p = b; *p; p++) if (*p == '/' || *p == '\\') y = p + 1;
    for (; *x && *y; x++, y++) {
        int cx = *x >= 'A' && *x <= 'Z' ? *x + 32 : *x, cy = *y >= 'A' && *y <= 'Z' ? *y + 32 : *y;
        if (cx != cy) return 0;
    }
    return *x == *y;
}

void uwnear_start(void *dll, void *ctx, int r, int frame, const char *main_head, void *main_hrtf)
{
    __typeof__(iplHRTFCreate) *p_create;
    (void)frame;
    uwnear_rate(r);
    memset(V, 0, sizeof V);
    feet_hrtf = NULL, feet_shared = 0;
    if (!feet_path[0] || !dll || !ctx) return;
    if (main_head && main_head[0] && same_file(main_head, feet_path)) {   /* the chosen head is KEMAR's already */
        feet_hrtf = (IPLHRTF)main_hrtf, feet_shared = 1;
        return;
    }
    *(FARPROC *)&p_create = GetProcAddress((HMODULE)dll, "iplHRTFCreate");
    *(FARPROC *)&p_release = GetProcAddress((HMODULE)dll, "iplHRTFRelease");
    if (!p_create || !p_release) return;
    {
        IPLAudioSettings au = {r, frame};
        IPLHRTFSettings hs;
        IPLerror e;
        memset(&hs, 0, sizeof hs);
        hs.type = IPL_HRTFTYPE_SOFA, hs.sofaFileName = feet_path, hs.volume = 1.0f, hs.normType = IPL_HRTFNORMTYPE_RMS;   /* (as uwst_init's SOFA head) */
        if ((e = p_create((IPLContext)ctx, &au, &hs, &feet_hrtf)) != IPL_STATUS_SUCCESS) {
            RLOG_W("steam", "the feet's head %s could not be read (%d): the feet keep the chosen head", feet_path, (int)e);
            feet_hrtf = NULL;
        } else RLOG_I("steam", "the feet's head: %s", feet_path);
    }
}

void uwnear_stop(void)
{
    if (feet_hrtf && !feet_shared && p_release) p_release(&feet_hrtf);
    feet_hrtf = NULL, feet_shared = 0;
}

void *uwnear_head(void *main_hrtf, int feet)
{
    return feet && feet_head_on && feet_hrtf ? (void *)feet_hrtf : main_hrtf;
}

void uwnear_dry(int v, int fresh, int hrtf, int rel, int feet, float dist, float tile_m, float *mono, int n)
{
    (void)tile_m;
    if (v < 0 || v >= NV || n <= 0) return;
    if (n > MAXF) n = MAXF;
    if (fresh) {
        memset(&V[v].sh, 0, sizeof V[v].sh), V[v].lp1 = V[v].lp2 = 0, memset(V[v].ring, 0, sizeof V[v].ring), V[v].at = 0;
        V[v].ng = -1, V[v].guard = 1;
    }
    memcpy(V[v].in, mono, sizeof(float) * (size_t)n), V[v].n = n, V[v].have = 1;   /* (D's input: before C) */
    {   /* C: the sound itself louder inside a tile (the echoes are fed from the voice's own samples: untouched) */
        float t = close_on && !rel ? uwnear_close_gain(dist) : 1.0f, g0 = fresh ? t : V[v].cg, dg = (t - g0) / (float)n;
        if (t != 1.0f || g0 != 1.0f)
            for (int k = 0; k < n; k++) mono[k] *= g0 + dg * (float)k;
        V[v].cg = t;
    }
    if (feet && hrtf && feet_lower_on) {   /* F: the torso's shadow, less treble reads lower */
        BiqS *s = &V[v].sh;
        for (int k = 0; k < n; k++) {
            float x = mono[k], y = shelf.b0 * x + shelf.b1 * s->x1 + shelf.b2 * s->x2 - shelf.a1 * s->y1 - shelf.a2 * s->y2;
            s->x2 = s->x1, s->x1 = x, s->y2 = s->y1, s->y1 = y, mono[k] = y;
        }
        if (fabsf(s->y1) < 1e-20f) s->y1 = 0;   /* (no denormals in the tail) */
        if (fabsf(s->y2) < 1e-20f) s->y2 = 0;
    }
}

void uwnear_close(int v, float right, float metres, float *L, float *R, int n)
{
    float t, g0, dg, gl, gr, pk0 = 0, pkn = 0, pkin = 0, cap, k_g;
    static float nf[MAXF];
    if (v < 0 || v >= NV || n <= 0 || !V[v].have) return;
    V[v].have = 0;
    if (n > V[v].n) n = V[v].n;
    /* (the low band's memory to 0 once it is that small: fed exact zeros, a one-pole stays a denormal for good, slow
       on some processors, and nothing here sets flush-to-zero) */
    if (fabsf(V[v].lp1) < 1e-20f) V[v].lp1 = 0;
    if (fabsf(V[v].lp2) < 1e-20f) V[v].lp2 = 0;
    /* Resonance Audio's near field: under 1 m, gain 1 / max(d, 0.1) - 1 (0 to 9), times the dial / 9 */
    t = metres > 0 && metres < 1.0f && nf_level > 0 ? (1.0f / (metres > 0.1f ? metres : 0.1f) - 1.0f) * (float)nf_level / 9.0f : 0;
    g0 = V[v].ng < 0 ? t : V[v].ng, V[v].ng = t;
    if (t <= 0 && g0 <= 0) {   /* (far: the filters' memory still kept going, so a sound coming close starts clean) */
        for (int k = 0; k < n; k++) {
            float x = V[v].in[k];
            V[v].lp1 += lp_a * (x - V[v].lp1), V[v].lp2 += lp_a * (V[v].lp1 - V[v].lp2);
            V[v].ring[V[v].at] = x + V[v].lp2, V[v].at = (V[v].at + 1) % DLY;
        }
        return;
    }
    dg = (t - g0) / (float)n;
    right = right < -1 ? -1 : right > 1 ? 1 : right;
    gl = sqrtf(0.5f * (1.0f - right)), gr = sqrtf(0.5f * (1.0f + right));   /* (the near ear gets most) */
    for (int k = 0; k < n; k++) {
        float x = V[v].in[k], y;
        V[v].lp1 += lp_a * (x - V[v].lp1), V[v].lp2 += lp_a * (V[v].lp1 - V[v].lp2);
        V[v].ring[V[v].at] = x + V[v].lp2;   /* the low band +6 dB: the high band once, the low twice */
        y = V[v].ring[(V[v].at - dly_n + DLY) % DLY];   /* 0.67 ms late: the HRTF's mean delay */
        V[v].at = (V[v].at + 1) % DLY;
        nf[k] = y * (g0 + dg * (float)k);
        if (fabsf(nf[k]) > pkn) pkn = fabsf(nf[k]);
        if (fabsf(L[k]) > pk0) pk0 = fabsf(L[k]);
        if (fabsf(R[k]) > pk0) pk0 = fabsf(R[k]);
        if (fabsf(x) > pkin) pkin = fabsf(x);
    }
    /* the clip guard: the near field may lift the voice's peak by 6 dB at most (over its ears' peak, or its own
       sound's half when the HRTF left both ears low), and never past full scale; quick down, slowly back up */
    cap = 2.0f * (pk0 > 0.5f * pkin ? pk0 : 0.5f * pkin);
    if (cap > 1.0f) cap = 1.0f;
    k_g = pkn > 1e-9f ? (cap - pk0) / pkn : 1.0f;
    k_g = k_g < 0 ? 0 : k_g > 1 ? 1 : k_g;
    if (k_g > V[v].guard) k_g = V[v].guard + 0.05f < k_g ? V[v].guard + 0.05f : k_g;
    {
        float a = V[v].guard > k_g ? k_g : V[v].guard, da = (k_g - a) / (float)n;   /* (down at once, from the block's start) */
        for (int k = 0; k < n; k++) {
            float s = nf[k] * (a + da * (float)k);
            L[k] += s * gl, R[k] += s * gr;
        }
    }
    V[v].guard = k_g;
}

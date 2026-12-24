/* settings_kinds.h: the kinds of setting in settings_list.h, and the one way each is read, stepped and shown. Shared by the
 * renderer (src/uwview.c), the front end (uwfront.c) and the sound (uwaudio.c). */
#ifndef SETTINGS_KINDS_H
#define SETTINGS_KINDS_H
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SK_SWITCH, SK_CHOICE, SK_LADDER, SK_NUM, SK_KIND = 7, SK_RESTART = 8 };
enum { PRESET_NO, PRESET_ALL, PRESET_LAST, PRESET_DEFAULT };                  /* a row's part in its tab's presets */

/* the renderer's rows: one number for both sides (uwv_option's id, and the row's in the menu) */
enum {
    MO_VIEW = 1600,
#define SL_VIEW(id, ...) id,
#define SL_VIEWOWN(id, ...) id,
#include "settings_list.h"
    MO_VIEW_END,
    MO_VIEW_LOGLEVEL = 1900     /* no row: the renderer's log level (step: the level + 1) */
};

typedef struct {
    const char *key;
    int kind;
    float lo, hi, step, dflt;
    const char *shown;
    float times;
    const char *names, *kept;
} SetSpec;

/* the i-th word of "a|b|c" into out; 0 when there is none */
static inline int set_word(const char *list, int i, char *out, size_t n)
{
    const char *e;
    while (i > 0 && (list = strchr(list, '|')) != NULL) list++, i--;
    if (!list || !*list) { if (n) out[0] = 0; return 0; }
    e = strchr(list, '|');
    snprintf(out, n, "%.*s", (int)(e ? e - list : (ptrdiff_t)strlen(list)), list);
    return 1;
}
/* what the i-th word kept means: its number, or its place when it is a word */
static inline float set_kept_value(const SetSpec *s, int i)
{
    char w[32];
    set_word(s->kept, i, w, sizeof w);
    return (w[0] >= '0' && w[0] <= '9') || w[0] == '-' ? (float)atof(w) : (float)i;
}
static inline int set_count(const SetSpec *s)
{
    int n = 1;
    for (const char *p = s->kept; (p = strchr(p, '|')) != NULL; p++) n++;
    return n;
}
/* a choice's place: the word with this value, else the nearest below it */
static inline int set_place(const SetSpec *s, float v)
{
    int at = -1;
    float best = 0;
    for (int i = 0, n = set_count(s); i < n; i++) {
        float x = set_kept_value(s, i);
        if (x == v) return i;
        if (x < v && (at < 0 || x > best)) at = i, best = x;
    }
    return at < 0 ? 0 : at;
}
/* v inside the setting's range */
static inline float set_clamp(const SetSpec *s, float v)
{
    if (s->kept[0]) return set_kept_value(s, set_place(s, v));
    return v < s->lo ? s->lo : v > s->hi ? s->hi : v;
}
/* a value as settings.txt holds it: a word of kept, or a number; anything else is the default */
static inline float set_read(const SetSpec *s, const char *text)
{
    char w[32], *end;
    float v;
    for (int i = 0; s->kept[0] && set_word(s->kept, i, w, sizeof w); i++) {
        const char *a = w, *b = text;
        while (*a && (*a | 32) == (*b | 32)) a++, b++;
        if (!*a && !*b) return set_kept_value(s, i);
    }
    v = strtof(text, &end);
    if (end == text) return s->dflt;
    if ((s->kind & SK_KIND) == SK_SWITCH) return v != 0;
    return set_clamp(s, v);
}
/* and written there */
static inline void set_write(const SetSpec *s, float v, char *out, size_t n)
{
    if (s->kept[0]) set_word(s->kept, set_place(s, v), out, n);
    else snprintf(out, n, "%.6g", (double)v);
}
/* one step up or down */
static inline float set_stepped(const SetSpec *s, float v, int step)
{
    int kind = s->kind & SK_KIND, up = step > 0 ? 1 : -1;
    if (kind == SK_SWITCH) return v == 0;
    if (s->kept[0]) {
        int n = set_count(s), i = set_place(s, v) + up;
        if (kind == SK_LADDER) i = i < 0 ? 0 : i > n - 1 ? n - 1 : i;
        return set_kept_value(s, (i + n) % n);
    }
    v = s->dflt + roundf((v + (float)up * s->step - s->dflt) / s->step) * s->step;   /* (counted from the default) */
    if (kind == SK_CHOICE) return v > s->hi ? s->lo : v < s->lo ? s->hi : v;
    return set_clamp(s, v);
}
/* a value as the menu shows it */
static inline void set_text(const SetSpec *s, float v, char *out, size_t n)
{
    double x = (double)v * (double)s->times;
    if (s->kept[0]) { set_word(s->names, set_place(s, v), out, n); return; }
    for (const char *p = s->names; p && *p; p = strchr(p, '|') ? strchr(p, '|') + 1 : NULL) {
        char *end;
        if (fabs(strtod(p, &end) - x) < 1e-4 && *end == '=') { set_word(end + 1, 0, out, n); return; }
    }
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wformat-nonliteral"
#pragma clang diagnostic ignored "-Wformat-security"
    if (strstr(s->shown, "%d")) snprintf(out, n, s->shown, (int)floor(x + 0.5));
    else snprintf(out, n, s->shown, x);
#pragma clang diagnostic pop
}

/* a key's default, from the list; the keys it has not are the caller's mistake (0) */
static inline float set_default(const char *key)
{
    static const struct { const char *key; float dflt; } D[] = {
#define SL_VIEW(id, key, kind, lo, hi, step, dflt, ...) {key, dflt},
#define SL_DIAL(name, key, kind, lo, hi, step, dflt, ...) {key, dflt},
#include "settings_list.h"
    };
    for (size_t i = 0; i < sizeof D / sizeof D[0]; i++) if (!strcmp(D[i].key, key)) return D[i].dflt;
    fprintf(stderr, "settings_list.h has no key %s\n", key);
    return 0;
}
#endif

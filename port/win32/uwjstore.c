/* uwjstore.c: the conversation journal's store (uwjstore.h). Pure C; the caller locks it (uwjournal.c) and gives the
   log function. The file (SAVE0\UWRJRNL.DAT, copied into the save slots with the rest of SAVE0) is a header line and
   length-prefixed records, so any byte of the game's text goes through as it is:
     UWRJRNL 1\n
     talks <n>\n
     talk <cnv> <level> <day> <who bytes> <text bytes>\n<who><text>\n      (n times, oldest first)
     end\n
   Read whole and checked whole: anything out of place (a short file, a wrong count or kind, a length past the end)
   gives an empty journal and -1, never a crash. */
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "uwjstore.h"

#define UWJ_FILE_MAX (64u * 1024u * 1024u)   /* a file past this is not ours (the limit is 2 MB of text) */

static void say(const UwjStore *s, const char *fmt, const char *a, long b)
{
    char m[200];
    if (!s->log) return;
    snprintf(m, sizeof m, fmt, a ? a : "", b);
    s->log(m);
}

void uwj_init(UwjStore *s, size_t limit, void (*log)(const char *msg))
{
    memset(s, 0, sizeof *s);
    s->limit = limit ? limit : UWJ_LIMIT;
    s->log = log;
}

void uwj_clear(UwjStore *s)
{
    for (int i = 0; i < s->n; i++) free(s->t[i].text);
    free(s->t);
    s->t = NULL, s->n = s->cap = 0, s->bytes = 0, s->open = 0, s->full_said = 0;
}
void uwj_free(UwjStore *s) { uwj_clear(s); }

/* talk i taken out (its text freed), the later ones moved down */
static void drop(UwjStore *s, int i)
{
    s->bytes -= s->t[i].len;
    free(s->t[i].text);
    memmove(s->t + i, s->t + i + 1, (size_t)(s->n - i - 1) * sizeof *s->t);
    s->n--;
}

static int push(UwjStore *s)
{
    if (s->n == s->cap) {
        int c = s->cap ? s->cap * 2 : 16;
        UwjTalk *t = realloc(s->t, (size_t)c * sizeof *t);
        if (!t) return 0;
        s->t = t, s->cap = c;
    }
    memset(&s->t[s->n], 0, sizeof s->t[s->n]);
    s->n++;
    return 1;
}

void uwj_end(UwjStore *s)
{
    if (s->open && s->n && s->t[s->n - 1].len == 0) drop(s, s->n - 1);   /* (nothing said: not kept) */
    s->open = 0;
}

void uwj_begin(UwjStore *s, int cnv, int level, int day)
{
    uwj_end(s);
    if (!push(s)) { say(s, "journal: out of memory: this talk is not kept%s", NULL, 0); return; }
    UwjTalk *t = &s->t[s->n - 1];
    t->cnv = cnv, t->level = level, t->day = day;
    s->open = 1, s->full_said = 0;
}

void uwj_who(UwjStore *s, const char *name)
{
    if (!s->open || !s->n) return;
    UwjTalk *t = &s->t[s->n - 1];
    size_t i = 0;
    for (; name && name[i] && i + 1 < sizeof t->who; i++) t->who[i] = (unsigned char)name[i] < 32 ? ' ' : name[i];
    t->who[i] = 0;
}

/* one clean line (no escape, no control byte, not empty) added to the open talk; the oldest talks dropped to keep
   under the limit */
static void add(UwjStore *s, int kind, const char *txt, size_t len)
{
    if (!s->open || !s->n || !len) return;
    size_t need = len + 2;
    while (s->bytes + need > s->limit && s->n > 1) {
        char m[120];
        snprintf(m, sizeof m, "journal: over %zu bytes: the oldest talk (with \"%s\") dropped", s->limit, s->t[0].who);
        if (s->log) s->log(m);
        drop(s, 0);
    }
    if (s->bytes + need > s->limit) {   /* (this talk alone is that long: the rest of it not kept) */
        if (!s->full_said) s->full_said = 1, say(s, "journal: one talk over the limit: its rest is not kept%s", NULL, 0);
        return;
    }
    UwjTalk *t = &s->t[s->n - 1];
    if (t->len + need + 1 > t->cap) {
        size_t c = t->cap ? t->cap : 256;
        while (c < t->len + need + 1) c *= 2;
        char *p = realloc(t->text, c);
        if (!p) { say(s, "journal: out of memory: a line not kept%s", NULL, 0); return; }
        t->text = p, t->cap = c;
    }
    t->text[t->len++] = (char)kind;
    memcpy(t->text + t->len, txt, len);
    t->len += len;
    t->text[t->len++] = '\n';
    t->text[t->len] = 0;
    s->bytes += need;
}

/* raw's text with the escapes (a backslash and the byte after it) taken out, cut at its newlines, each line trimmed */
static void lines_of(UwjStore *s, int kind, const char *raw)
{
    char b[2048];
    size_t k = 0;
    for (const char *p = raw;; p++) {
        if (*p == '\\' && p[1]) { p++; continue; }
        if (*p == '\n' || !*p || k == sizeof b - 1) {
            size_t a = 0, e = k;
            while (a < e && b[a] == ' ') a++;
            while (e > a && b[e - 1] == ' ') e--;
            add(s, kind, b + a, e - a);
            k = 0;
            if (!*p) break;
            if (*p != '\n') k = 0, b[k++] = (unsigned char)*p < 32 ? ' ' : *p;   /* (a line past b: goes on as another) */
            continue;
        }
        b[k++] = (unsigned char)*p < 32 ? ' ' : *p;
    }
}

void uwj_line(UwjStore *s, int kind, const char *raw) { if (raw) lines_of(s, kind, raw); }

void uwj_piece(UwjStore *s, const char *raw)
{
    if (!raw) return;
    int kind = UWJ_NPC;
    const char *p = raw;
    while (p[0] == '\\' && (p[1] == 'P' || p[1] == 'p' || p[1] == 'm')) p += 2;   /* (the waits: npc_say's \P) */
    if (p[0] == '\\' && p[1] == '1') kind = UWJ_PLAYER;      /* play_say */
    else if (p[0] == '\\' && p[1] == '2') kind = UWJ_NARR;   /* print */
    lines_of(s, kind, raw);
}

/* ---- the file ---- */
int uwj_write(const UwjStore *s, FILE *f)
{
    int n = 0;
    for (int i = 0; i < s->n; i++) n += s->t[i].len > 0;
    if (fputs(UWJ_MAGIC, f) < 0 || fprintf(f, "talks %d\n", n) < 0) return -1;
    for (int i = 0; i < s->n; i++) {
        const UwjTalk *t = &s->t[i];
        size_t wl = strlen(t->who);
        if (!t->len) continue;
        if (fprintf(f, "talk %d %d %d %zu %zu\n", t->cnv, t->level, t->day, wl, t->len) < 0) return -1;
        if (fwrite(t->who, 1, wl, f) != wl || fwrite(t->text, 1, t->len, f) != t->len || fputc('\n', f) == EOF) return -1;
    }
    if (fputs("end\n", f) < 0) return -1;
    return ferror(f) ? -1 : 0;
}

/* the reader over the file's bytes */
typedef struct { const char *p, *e; } Rd;
static int lit(Rd *r, const char *w)
{
    size_t n = strlen(w);
    if ((size_t)(r->e - r->p) < n || memcmp(r->p, w, n)) return 0;
    r->p += n;
    return 1;
}
static int num(Rd *r, long lo, long hi, long *v)
{
    int neg = 0, digits = 0;
    long x = 0;
    if (r->p < r->e && *r->p == '-') neg = 1, r->p++;
    while (r->p < r->e && *r->p >= '0' && *r->p <= '9' && digits < 10) x = x * 10 + (*r->p++ - '0'), digits++;
    if (!digits || (r->p < r->e && *r->p >= '0' && *r->p <= '9')) return 0;
    if (neg) x = -x;
    if (x < lo || x > hi) return 0;
    *v = x;
    return 1;
}
static int text_ok(const char *t, size_t n)
{
    size_t i = 0;
    while (i < n) {
        char k = t[i];
        if (k != UWJ_NPC && k != UWJ_PLAYER && k != UWJ_NARR && k != UWJ_TYPED) return 0;
        const char *nl = memchr(t + i, '\n', n - i);
        if (!nl || nl == t + i + 1) return 0;   /* (every line ends; none is empty) */
        if (memchr(t + i, 0, (size_t)(nl - (t + i)))) return 0;
        i = (size_t)(nl - t) + 1;
    }
    return 1;
}
static int parse(UwjStore *s, const char *buf, size_t len)
{
    Rd r = {buf, buf + len};
    long n, cnv, lev, day, wl, tl;
    if (!lit(&r, UWJ_MAGIC) || !lit(&r, "talks ") || !num(&r, 0, 1000000, &n) || !lit(&r, "\n")) return 0;
    for (long i = 0; i < n; i++) {
        if (!lit(&r, "talk ") || !num(&r, -1000000, 1000000, &cnv) || !lit(&r, " ") || !num(&r, -1000, 1000, &lev) ||
            !lit(&r, " ") || !num(&r, -1, 100000000, &day) || !lit(&r, " ") || !num(&r, 0, UWJ_NAME - 1, &wl) ||
            !lit(&r, " ") || !num(&r, 2, (long)UWJ_FILE_MAX, &tl) || !lit(&r, "\n"))
            return 0;
        if ((size_t)(r.e - r.p) < (size_t)wl + (size_t)tl + 1) return 0;
        for (long k = 0; k < wl; k++) if ((unsigned char)r.p[k] < 32) return 0;
        if (!text_ok(r.p + wl, (size_t)tl) || r.p[wl + tl] != '\n') return 0;
        if (!push(s)) return 0;
        UwjTalk *t = &s->t[s->n - 1];
        t->cnv = (int)cnv, t->level = (int)lev, t->day = (int)day;
        memcpy(t->who, r.p, (size_t)wl), t->who[wl] = 0;
        if (!(t->text = malloc((size_t)tl + 1))) return 0;
        memcpy(t->text, r.p + wl, (size_t)tl), t->text[tl] = 0;
        t->len = (size_t)tl, t->cap = (size_t)tl + 1;
        s->bytes += t->len;
        r.p += wl + tl + 1;
    }
    return lit(&r, "end\n") && r.p == r.e;
}

int uwj_read(UwjStore *s, FILE *f)
{
    size_t cap = 64 * 1024, len = 0;
    char *buf = malloc(cap);
    uwj_clear(s);
    if (!buf) { say(s, "journal: out of memory reading the file%s", NULL, 0); return -1; }
    for (;;) {
        if (len == cap) {
            if (cap >= UWJ_FILE_MAX) { free(buf); say(s, "journal: the file is over %s%ld bytes: not a journal", "", (long)UWJ_FILE_MAX); return -1; }
            char *b = realloc(buf, cap * 2);
            if (!b) { free(buf); say(s, "journal: out of memory reading the file%s", NULL, 0); return -1; }
            buf = b, cap *= 2;
        }
        size_t got = fread(buf + len, 1, cap - len, f);
        len += got;
        if (!got) break;
    }
    int ok = !ferror(f) && parse(s, buf, len);
    free(buf);
    if (!ok) { uwj_clear(s); return -1; }
    while (s->bytes > s->limit && s->n > 0) {   /* (a file made with a larger limit: its oldest talks go) */
        say(s, "journal: the file is over the limit: the oldest talk (with \"%s\") dropped", s->t[0].who, 0), drop(s, 0);
    }
    return 0;
}

int uwj_save_path(const UwjStore *s, const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    int bad = uwj_write(s, f);
    if (fclose(f) != 0) bad = -1;
    return bad ? 0 : 1;
}

int uwj_load_path(UwjStore *s, const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        int missing = errno == ENOENT;
        uwj_clear(s);
        return missing ? 0 : -1;
    }
    int r = uwj_read(s, f);
    fclose(f);
    return r ? -1 : 1;
}

int uwj_equal(const UwjStore *a, const UwjStore *b)
{
    int i = 0, j = 0;
    for (;;) {   /* (talks with no text are never written: not counted) */
        while (i < a->n && !a->t[i].len) i++;
        while (j < b->n && !b->t[j].len) j++;
        if (i == a->n || j == b->n) return i == a->n && j == b->n;
        const UwjTalk *x = &a->t[i++], *y = &b->t[j++];
        if (x->cnv != y->cnv || x->level != y->level || x->day != y->day || strcmp(x->who, y->who) || x->len != y->len ||
            memcmp(x->text, y->text, x->len))
            return 0;
    }
}

/* ---- the pages ---- */
static int same(const UwjTalk *t, const char *who, int cnv) { return t->cnv == cnv && !strcmp(t->who, who); }

int uwj_people(const UwjStore *s, UwjPerson *out, int max)
{
    int m = 0;
    for (int i = s->n - 1; i >= 0; i--) {
        const UwjTalk *t = &s->t[i];
        int k;
        if (!t->len) continue;
        for (k = 0; k < m; k++) if (out[k].cnv == t->cnv && !strcmp(out[k].who, t->who)) break;
        if (k < m) { out[k].talks++; continue; }
        if (m == max) continue;   /* (the list full: the talks of those in it still counted) */
        snprintf(out[m].who, sizeof out[m].who, "%s", t->who);
        out[m].cnv = t->cnv, out[m].talks = 1, out[m].level = t->level, out[m].day = t->day, out[m].last = i;
        m++;
    }
    return m;
}

size_t uwj_person_text(const UwjStore *s, const char *who, int cnv, char *out, size_t n)
{
    size_t k = 0;
    int newest = -1, all = 0, at = 0;
    if (!n) return 0;
    out[0] = 0;
    for (int i = 0; i < s->n; i++) if (s->t[i].len && same(&s->t[i], who, cnv)) newest = i, all++;
#define PUT(c) do { if (k + 1 < n) out[k++] = (char)(c); } while (0)
    for (int i = 0; i < s->n; i++) {
        const UwjTalk *t = &s->t[i];
        char h[96];
        if (!t->len || !same(t, who, cnv)) continue;
        at++;
        if (all > 1) snprintf(h, sizeof h, "Talk %d of %d: level %d, day %d", at, all, t->level, t->day + 1);
        else snprintf(h, sizeof h, "Level %d, day %d", t->level, t->day + 1);
        PUT(i == newest ? 5 : 1);
        for (const char *c = h; *c; c++) PUT(*c);
        PUT('\n');
        for (size_t j = 0; j < t->len; j++) {
            char c = t->text[j];
            if (j == 0 || t->text[j - 1] == '\n') {
                PUT(c == UWJ_PLAYER || c == UWJ_TYPED ? 3 : c == UWJ_NARR ? 4 : 2);
                continue;
            }
            PUT(c);
        }
    }
#undef PUT
    out[k] = 0;
    return k;
}

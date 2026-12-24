/* settings_test.c: every setting of port/win32/settings_list.h, as settings_kinds.h reads, steps and shows it: the default
   is a value it can have, is kept and read back the same, has a text, and one step up and one down (or down and up) from it
   end at it again; the whole range can be stepped through; no key is there twice. uwr.py test builds and runs it. */
#include "settings_kinds.h"

static const SetSpec S[] = {
#define SL_VIEW(id, key, kind, lo, hi, step, dflt, shown, times, names, kept, ...) {key, kind, lo, hi, step, dflt, shown, times, names, kept},
#define SL_DIAL(name, key, kind, lo, hi, step, dflt, shown, times, names, ...) {key, kind, lo, hi, step, dflt, shown, times, names, ""},
#include "settings_list.h"
};
static int bad;
static void check(int ok, const SetSpec *s, const char *what, float v)
{
    if (!ok) printf("FAIL %s: %s (%g)\n", s->key, what, (double)v), bad++;
}
static int near(float a, float b) { return fabsf(a - b) < 1e-4f; }

int main(void)
{
    int n = (int)(sizeof S / sizeof S[0]);
    for (int i = 0; i < n; i++) {
        const SetSpec *s = &S[i];
        char t[128], w[64], u[128];
        float d = s->dflt, v;
        for (int k = 0; k < i; k++) check(strcmp(S[k].key, s->key) != 0, s, "its key is there twice", 0);
        check(near(set_clamp(s, d), d), s, "the default is out of its range", d);
        set_write(s, d, w, sizeof w), check(near(set_read(s, w), d), s, "the default is not read back as written", set_read(s, w));
        set_text(s, d, t, sizeof t), check(t[0] != 0, s, "the default has no text", d);
        check(near(set_read(s, "nonsense"), d), s, "a word it does not know is not the default", set_read(s, "nonsense"));
        for (int dir = -1; dir <= 1; dir += 2) {
            v = set_stepped(s, d, dir);
            if (near(v, d)) continue;   /* (the end of its range) */
            set_text(s, v, u, sizeof u), check(strcmp(t, u) != 0, s, "another value with the default's text", v);
            if (near(set_clamp(s, d + (float)dir * s->step), d + (float)dir * s->step))
                check(near(set_stepped(s, v, -dir), d), s, "a step and one back is not the default", set_stepped(s, v, -dir));
        }
        check(!near(set_stepped(s, d, 1), d) || !near(set_stepped(s, d, -1), d), s, "it cannot be changed", d);
        v = d;
        for (int k = 0; k < 3000; k++) {
            float x = set_stepped(s, v, 1);
            if (near(x, v)) break;
            check(near(set_clamp(s, x), x), s, "a step left its range", x);
            v = x;
            if (near(v, d)) break;
            if (k == 2999) check(0, s, "its steps never end", v);
        }
    }
    printf("settings_test: %d settings, %d failed\n", n, bad);
    return bad != 0;
}

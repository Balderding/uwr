/* keycard_test.c (2026-12-04): the key card (port\win32\keycard.h) and auto-run (port\win32\autorun.h, and through
   port\win32\uwinput.c itself) on the processor: work\PLAN-keycard.md pass marks (a), (b), (c) and (d). No game files,
   no window, no GPU.
     clang -std=c17 -O1 -Wall -I port\win32 -o build\tmp\keycard_test.exe tests\keycard_test.c port\win32\uwinput.c && build\tmp\keycard_test.exe
   (a) Off = today: with the rows Off (uwi_cmd_off) F12 and Num Lock reach the game as any key without a command does
       (a GAME press held till its release), and auto-run never starts;
   (b) the card's lines come from the binding table: a rebind changes the card's text, "none" for no key, the
       defaults put it back; the six groups in order; within KC_MAX;
   (c) the auto-run state machine: on / off, and every stop event (autorun.h alone, and uwinput.c's own stops);
   (d) auto-run sends the game exactly what the held forward key sends (0x2D; 0x11 with a run key held).
   Prints FAIL lines; exit 0 when all pass. */
#include <stdio.h>
#include <string.h>
#include "uwinput.h"
#include "keycard.h"
#include "autorun.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf(" FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* the game's bytes and our_action calls, as uwinput_test records them */
typedef struct { char fn; int a, b; } Call;
static Call calls[256];
static int ncalls;
static void rec(char fn, int a, int b) { if (ncalls < 256) calls[ncalls].fn = fn, calls[ncalls].a = a, calls[ncalls].b = b; ncalls++; }
static void f_key(int code, int down) { rec('K', code, down); }
static void f_ours(int a, int down) { rec('O', a, down); }
static int f_take(int k, int code, int down, int x, int y) { (void)k, (void)code, (void)down, (void)x, (void)y; return 1; }
static int f_none(int k, int code, int down, int x, int y) { (void)k, (void)code, (void)down, (void)x, (void)y; return 0; }
static const UwiOut out = { f_key, 0, f_take, f_take, f_none, f_take, f_none, f_ours };

static UwiState play(void)
{
    UwiState s;
    memset(&s, 0, sizeof s);
    s.screen = UWI_PS_GAME, s.focused = 1, s.display_ours = 1, s.full_live = 1, s.mouse_look_enh = 1;
    return s;
}
static void reset(void) { uwi_init(&out); ncalls = 0; }
static int count(char fn, int a, int b) { int n = 0; for (int i = 0; i < ncalls && i < 256; i++) n += calls[i].fn == fn && calls[i].a == a && calls[i].b == b; return n; }
static void tap(UwiState *s, int c) { uwi_key(s, c, 1, 0), uwi_key(s, c, 0, 0); }

/* a plain key namer (the card's keys as "Shift + 3F"): the card's text must follow the table, not the names */
static void kt(int key, int shift, char *o, size_t n)
{
    snprintf(o, n, "%s%X", shift == 1 ? "Shift + " : shift == 2 ? "Ctrl + " : shift == 3 ? "Ctrl + Alt + " : "", key);
}
static int cmd(const char *id) { return kc_find(id); }

static void mark_b(void)
{
    KcCard c;
    char t0[4096], t1[4096], t2[4096];
    uwi_cmd_defaults();
    kc_build(&c, kt, NULL);
    kc_text(&c, t0, sizeof t0);
    CHECK(strstr(t0, "Walk forward\t11 / 148\n") != NULL, "(b) the default card: Walk forward W / Up (11 / 148)");
    CHECK(strstr(t0, "Auto-run on / off\t45\n") != NULL, "(b) the default card: Auto-run Num Lock (45)");
    CHECK(strstr(t0, "This key card\t58\n") != NULL, "(b) the default card: the card's own key F12 (58)");
    CHECK(strstr(t0, "Quick save\tShift + 3F\n") != NULL, "(b) the default card: Quick save Shift+F5");
    CHECK(strstr(t0, "#Screens\nMap\t32\nInventory\t17 / F\nCharacter page\t33\nConversation journal\t14\n") != NULL,
          "(b) the default card: Screens with the journal on T (14)");
    CHECK(strncmp(c.foot, "58: ", 4) == 0, "(b) the foot names the card's key: %s", c.foot);
    CHECK(c.n <= KC_MAX && c.n >= 30, "(b) %d lines (30..%d)", c.n, KC_MAX);
    {   /* the six groups, in order, each with an entry */
        static const char *const G[] = {"#Moving", "#Fighting and magic", "#Looking and using", "#Screens", "#Saving", "#Menu"};
        int g = 0;
        for (int i = 0; i < c.n; i++)
            if (c.line[i][0] == '#') {
                CHECK(g < 6 && !strcmp(c.line[i], G[g]), "(b) group %d is %s", g, c.line[i]);
                CHECK(i + 1 < c.n && c.line[i + 1][0] != '#', "(b) %s has entries", c.line[i]);
                g++;
            }
        CHECK(g == 6, "(b) six groups (%d)", g);
    }
    /* the rebind: Walk forward on Insert (0x152); the card says so and no longer names W */
    int w = cmd("walk");
    CHECK(w >= 0, "(b) the walk command is in the table");
    uwi_cmd_set(w, 0x152, 0, 0);
    kc_build(&c, kt, NULL);
    kc_text(&c, t1, sizeof t1);
    CHECK(strcmp(t0, t1) != 0, "(b) a rebind changes the card's text");
    CHECK(strstr(t1, "Walk forward\t152 / 148\n") != NULL, "(b) the rebound key on the card");
    /* a key taken from another command: uwi_cmd_set moves F12 to Auto-run, the card's own line says none */
    uwi_cmd_set(cmd("autorun"), 0x58, 0, 0);
    kc_build(&c, kt, NULL);
    kc_text(&c, t1, sizeof t1);
    CHECK(strstr(t1, "Auto-run on / off\t58\n") != NULL && strstr(t1, "This key card\tnone\n") != NULL,
          "(b) a key moved to another command: the card shows both");
    CHECK(strncmp(c.foot, "Change any key", 14) == 0, "(b) the foot without a card key: %s", c.foot);
    uwi_cmd_defaults();
    kc_build(&c, kt, NULL);
    kc_text(&c, t2, sizeof t2);
    CHECK(!strcmp(t0, t2), "(b) the default keys give the default card again");
}

static int hide_quick(const char *id) { return strcmp(id, "quicksave") && strcmp(id, "quickload"); }
static void card_hidden(void)
{
    KcCard c;
    char t[4096];
    uwi_cmd_defaults();
    kc_build(&c, kt, hide_quick);
    kc_text(&c, t, sizeof t);
    CHECK(!strstr(t, "Quick save") && !strstr(t, "Quick load") && strstr(t, "Save page"), "(b) a row Off: its lines left out");
}

/* (c) the state machine alone */
static void mark_c_alone(void)
{
    for (int ev = AR_EV_MOVE_KEY; ev < AR_EV_COUNT; ev++) {
        ArState a = {0, 0, -1};
        CHECK(ar_event(&a, AR_EV_TOGGLE, 1) && a.on, "(c) toggle on (before %s)", ar_event_name(ev));
        CHECK(ar_event(&a, ev, 1) && !a.on && a.last == ev, "(c) %s stops it", ar_event_name(ev));
        CHECK(!ar_event(&a, ev, 1) && !a.on, "(c) %s again: nothing", ar_event_name(ev));
    }
    ArState a = {0, 0, -1};
    ar_event(&a, AR_EV_TOGGLE, 1);
    CHECK(ar_event(&a, AR_EV_TOGGLE, 1) && !a.on, "(c) toggle off");
    CHECK(!ar_event(&a, AR_EV_TOGGLE, 0) && !a.on, "(c) not in play: the toggle does not start it");
    ar_enable(&a, 0);
    CHECK(!ar_event(&a, AR_EV_TOGGLE, 1) && !a.on, "(c) the row Off: the toggle does nothing");
    ar_enable(&a, 1);
    CHECK(ar_event(&a, AR_EV_TOGGLE, 1) && a.on, "(c) the row On again: it starts");
    /* ar_stop_of: each state over the play names its stop; plain play none */
    CHECK(ar_stop_of(AR_PS_GAME, 0, 0, 0, 0, 1, 1, 1, 0) == -1, "(c) plain play: no stop");
    CHECK(ar_stop_of(AR_PS_GAME, 1, 0, 0, 0, 1, 1, 1, 0) == AR_EV_MENU, "(c) the menu");
    CHECK(ar_stop_of(AR_PS_GAME, 0, 1, 0, 0, 1, 1, 1, 0) == AR_EV_SETTINGS, "(c) the settings screen");
    CHECK(ar_stop_of(AR_PS_MAP, 0, 0, 0, 0, 1, 1, 1, 0) == AR_EV_MAP, "(c) the map");
    CHECK(ar_stop_of(AR_PS_GAME, 0, 0, 1, 0, 1, 1, 1, 0) == AR_EV_PANEL, "(c) the inventory");
    CHECK(ar_stop_of(AR_PS_CONV, 0, 0, 0, 0, 1, 1, 1, 0) == AR_EV_CONV, "(c) a conversation (its screen)");
    CHECK(ar_stop_of(AR_PS_GAME, 0, 0, 0, 1, 1, 1, 1, 0) == AR_EV_CONV, "(c) a conversation (its pieces) or the options panel");
    CHECK(ar_stop_of(AR_PS_GAME, 0, 0, 0, 0, 0, 1, 1, 0) == AR_EV_FOCUS, "(c) the focus lost");
    CHECK(ar_stop_of(AR_PS_DEATH, 0, 0, 0, 0, 1, 1, 1, 0) == AR_EV_DEATH, "(c) death");
    CHECK(ar_stop_of(6, 0, 0, 0, 0, 1, 1, 1, 0) == AR_EV_SCREEN, "(c) a cutscene");
    CHECK(ar_stop_of(AR_PS_GAME, 0, 0, 0, 0, 1, 0, 1, 0) == AR_EV_SCREEN, "(c) the original's display");
    /* (2026-12-04, review) mouse-look's enhancement off, a replay */
    CHECK(ar_stop_of(AR_PS_GAME, 0, 0, 0, 0, 1, 1, 0, 0) == AR_EV_LOOK_OFF, "(c) mouse-look off");
    CHECK(ar_stop_of(AR_PS_GAME, 0, 0, 0, 0, 1, 1, 1, 1) == AR_EV_REPLAY, "(c) a replay");
    CHECK(ar_stop_of(AR_PS_GAME, 0, 0, 0, 0, 1, 1, 0, 1) == AR_EV_REPLAY, "(c) a replay with mouse-look off");
}

/* (c) through uwinput.c: on with its key, then each stop lets the forward key go (one 0x2D release) */
static void on(UwiState *s)
{
    reset();
    *s = play();
    tap(s, 0x45);
}
static void stopped(const char *what)
{
    CHECK(!uwi_autorun() && count('K', 0x2D, 1) == 1 && count('K', 0x2D, 0) == 1, "(c) %s stops auto-run, the forward key let go once", what);
}
static void mark_c_input(void)
{
    UwiState s;
    on(&s);
    CHECK(uwi_autorun() && count('K', 0x2D, 1) == 1 && count('K', 0x2D, 0) == 0 && count('O', UWI_A_AUTORUN, 1) == 1,
          "(c) Num Lock: auto-run on, the forward key down and held, our_action told");
    tap(&s, 0x45);
    stopped("its key again");
    static const struct { int key; const char *what; int code; } MK[] = {
        {0x1F, "S (back)", 0x1F}, {0x150, "Down (back)", 0x1F}, {0x1E, "A (step left)", 0x1E}, {0x20, "D (step right)", 0x20}};
    for (int k = 0; k < 4; k++) {
        on(&s);
        uwi_key(&s, MK[k].key, 1, 0);
        stopped(MK[k].what);
        CHECK(count('K', MK[k].code, 1) == 1, "(c) %s still does its own move", MK[k].what);
        uwi_key(&s, MK[k].key, 0, 0);
    }
    /* W (or Up) pressed while it runs: auto-run ends, the forward key goes on held by W till W is let go */
    for (int k = 0; k < 2; k++) {
        int key = k ? 0x148 : 0x11;
        on(&s);
        uwi_key(&s, key, 1, 0);
        CHECK(!uwi_autorun() && count('K', 0x2D, 1) == 1 && count('K', 0x2D, 0) == 0, "(c) %s takes the forward key over", k ? "Up" : "W");
        uwi_key(&s, key, 0, 0);
        stopped(k ? "Up" : "W");
    }
    on(&s); s.menu = 1, s.full_live = 0; uwi_state(&s); stopped("the menu");
    on(&s); s.settings = 1; uwi_state(&s); stopped("the settings screen");
    on(&s); s.screen = UWI_PS_MAP; uwi_state(&s); stopped("the map");
    on(&s); s.panel = 1; uwi_state(&s); stopped("the inventory");
    on(&s); s.screen = UWI_PS_CONV; uwi_state(&s); stopped("a conversation");
    on(&s); s.options_panel = 1; uwi_state(&s); stopped("a conversation's pieces / the options panel");
    on(&s); s.focused = 0; uwi_state(&s); stopped("the focus lost (state)");
    on(&s); uwi_release_all(); stopped("the focus lost (uwi_release_all)");
    on(&s); s.screen = UWI_PS_DEATH; uwi_state(&s); stopped("death");
    on(&s); s.screen = UWI_PS_CUT_FULL; uwi_state(&s); stopped("a cutscene");
    on(&s); s.mouse_look_enh = 0; uwi_state(&s); stopped("mouse-look off (2026-12-04, review)");
    on(&s); s.replaying = 1; uwi_state(&s); stopped("a replay (2026-12-04, review)");
    on(&s); uwi_autorun_stop(AR_EV_LEVEL); stopped("a new level");
    on(&s); uwi_autorun_stop(AR_EV_LOAD); stopped("a game loaded");
    on(&s); uwi_cmd_off(UWI_A_AUTORUN, 1); stopped("the row turned Off");
    uwi_cmd_off(UWI_A_AUTORUN, 0);
    /* nothing else stops it: other keys, the mouse-look's state, turning */
    on(&s);
    tap(&s, 0x14B), tap(&s, 0x2E), tap(&s, 0x149);
    uwi_state(&s);
    CHECK(uwi_autorun() && count('K', 0x2D, 0) == 0, "(c) turning, fight mode, looking up: still on");
    /* a release with no press seen, a stop twice: one release only */
    uwi_autorun_stop(AR_EV_LEVEL), uwi_autorun_stop(AR_EV_LEVEL);
    stopped("a stop twice");
}

/* (a) Off = today: F12 and Num Lock with their rows Off are any key with no command: a GAME press, held till its
   release (uwi_state does not take it back), no our_action; auto-run never starts */
static void mark_a(void)
{
    static const struct { int key, a; } K[] = {{0x58, UWI_A_KEYCARD}, {0x45, UWI_A_AUTORUN}};
    for (int k = 0; k < 2; k++) {
        reset();
        uwi_cmd_off(K[k].a, 1);
        UwiState s = play();
        uwi_key(&s, K[k].key, 1, 0);
        uwi_state(&s);
        CHECK(ncalls == 1 && count('K', K[k].key, 1) == 1, "(a) Off: %X goes to the game, held", K[k].key);
        uwi_key(&s, K[k].key, 0, 0);
        CHECK(ncalls == 2 && count('K', K[k].key, 0) == 1, "(a) Off: %X's release to the game", K[k].key);
        CHECK(!uwi_autorun() && count('K', 0x2D, 1) == 0, "(a) Off: no walking");
        /* the same as a key with no command and no meaning today (Scroll Lock 0x46) */
        int before = ncalls;
        tap(&s, 0x46);
        CHECK(ncalls == before + 2 && count('K', 0x46, 1) == 1 && count('K', 0x46, 0) == 1, "(a) a free key behaves alike");
        uwi_cmd_off(K[k].a, 0);
        /* On: ours */
        reset();
        s = play();
        uwi_key(&s, K[k].key, 1, 0);
        CHECK(count('O', K[k].a, 1) == 1 && count('K', K[k].key, 1) == 0, "(a) On: %X is ours", K[k].key);
        uwi_key(&s, K[k].key, 0, 0);
        uwi_autorun_stop(AR_EV_LEVEL);
    }
    /* the two new commands took no key from another: no conflict at their shipped keys */
    uwi_cmd_defaults();
    CHECK(uwi_cmd_conflict(cmd("keycard"), 0x58, 0) < 0, "(a) F12 was free");
    CHECK(uwi_cmd_conflict(cmd("autorun"), 0x45, 0) < 0, "(a) Num Lock was free");
}

/* (d) the bytes of auto-run on then off equal those of W held then let go; with Shift (the run) held, the same */
static void mark_d(void)
{
    for (int run = 0; run < 2; run++) {
        Call a[16], b[16];
        int na, nb;
        UwiState s;
        reset(), s = play();
        if (run) uwi_key(&s, 0x2A, 1, 0);
        uwi_key(&s, 0x11, 1, 0), uwi_key(&s, 0x11, 0, 0);
        if (run) uwi_key(&s, 0x2A, 0, 0);
        nb = 0;
        for (int i = 0; i < ncalls && nb < 16; i++) if (calls[i].fn == 'K') b[nb++] = calls[i];
        reset(), s = play();
        if (run) uwi_key(&s, 0x2A, 1, 0);
        tap(&s, 0x45), tap(&s, 0x45);
        if (run) uwi_key(&s, 0x2A, 0, 0);
        na = 0;
        for (int i = 0; i < ncalls && na < 16; i++) if (calls[i].fn == 'K') a[na++] = calls[i];
        int same = na == nb && na == 2;
        for (int i = 0; same && i < na; i++) same = a[i].a == b[i].a && a[i].b == b[i].b;
        CHECK(same && a[0].a == (run ? 0x11 : 0x2D), "(d) %s: auto-run's bytes are W's", run ? "running" : "walking");
    }
    /* Shift pressed and let go while it runs: the run follows, as with W held */
    UwiState s;
    reset(), s = play();
    tap(&s, 0x45);
    uwi_key(&s, 0x2A, 1, 0), uwi_key(&s, 0x2A, 0, 0);
    CHECK(ncalls >= 6 && calls[0].fn == 'K' && calls[0].a == 0x2D && count('K', 0x11, 1) == 1 && count('K', 0x11, 0) == 1 &&
          count('K', 0x2D, 1) == 2, "(d) Shift during auto-run: walk -> run -> walk, as with W held");
    uwi_autorun_stop(AR_EV_LEVEL);
}

int main(void)
{
    uwi_init(&out);
    mark_a();
    mark_b();
    card_hidden();
    mark_c_alone();
    mark_c_input();
    mark_d();
    printf("keycard_test: %d checks, %d failed\n", checks, fails);
    if (!fails) printf("PASS\n");
    return fails != 0;
}

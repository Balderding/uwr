/* autorun.h (2026-12-04): the auto-run key's rules (work\PLAN-keycard.md; the Keys tab's "Auto-run", the Esc menu's
   Game row "Auto-run key"). Pure: no I/O, so tests\keycard_test.c checks them on the processor. uwinput.c keeps one
   ArState: while ar.on, its walk_update counts a third forward key held (w_held's bit 4), so the game is sent exactly
   what a held W / Up sends (0x2D, the port's walk; 0x11 while a run key is held), through the same function.

   It goes on and off with its key, and stops by itself on anything that ends plain walking: another movement key,
   any menu or screen over the play, the focus lost, a new level, death, a game loaded, the row turned Off,
   mouse-look's enhancement off, a replay. */
#ifndef AUTORUN_H
#define AUTORUN_H

/* the events that stop it (AR_EV_TOGGLE flips it) */
enum { AR_EV_TOGGLE = 0, AR_EV_MOVE_KEY, AR_EV_MENU, AR_EV_SETTINGS, AR_EV_MAP, AR_EV_PANEL, AR_EV_CONV, AR_EV_FOCUS,
       AR_EV_LEVEL, AR_EV_DEATH, AR_EV_LOAD, AR_EV_SCREEN, AR_EV_OFF,
       AR_EV_LOOK_OFF, AR_EV_REPLAY,   /* (2026-12-04, review: mouse-look's enhancement off, a replay playing) */
       AR_EV_COUNT };

typedef struct {
    int on;        /* walking forward by itself now */
    int disabled;  /* the Esc row Auto-run key Off: the toggle does nothing */
    int last;      /* the event that last stopped it (AR_EV_*), -1 none yet (the log's) */
} ArState;

/* the screens (screen.h's PS_*, uwinput.h's UWI_PS_*; repeated so this stays alone) */
enum { AR_PS_GAME = 2, AR_PS_MAP = 3, AR_PS_CONV = 4, AR_PS_DEATH = 7 };

/* an event: the toggle (only where it may start: play is the caller's word, in_play) or a stop. Returns 1 when on
   changed */
static inline int ar_event(ArState *a, int ev, int in_play)
{
    int was;
    if (!a) return 0;
    was = a->on;
    if (ev == AR_EV_TOGGLE) {
        if (a->on) a->on = 0, a->last = AR_EV_TOGGLE;
        else if (!a->disabled && in_play) a->on = 1;
    } else if (ev == AR_EV_OFF) {
        a->disabled = 1;
        if (a->on) a->on = 0, a->last = ev;
    } else if (a->on) a->on = 0, a->last = ev;
    return a->on != was;
}

/* the Esc row Auto-run key: On lets the toggle work again; Off stops it and keeps it from starting */
static inline void ar_enable(ArState *a, int on)
{
    if (!a) return;
    if (on) a->disabled = 0;
    else ar_event(a, AR_EV_OFF, 0);
}

/* the window's state each frame (uwinput.c's UwiState, its fields given one by one so this stays alone): the stop it
   calls for, -1 none. The order only names the first reason */
static inline int ar_stop_of(int screen, int menu, int settings, int panel, int options_panel, int focused, int display_ours,
                             int mouse_look_enh, int replaying)
{
    if (settings) return AR_EV_SETTINGS;
    if (menu) return AR_EV_MENU;
    if (screen == AR_PS_DEATH) return AR_EV_DEATH;
    if (screen == AR_PS_MAP) return AR_EV_MAP;
    if (screen == AR_PS_CONV || options_panel) return AR_EV_CONV;   /* (the original's options panel too: it takes every key) */
    if (screen != AR_PS_GAME || !display_ours) return AR_EV_SCREEN;
    /* (2026-12-04, review: as uwi_look_wanted. Our display turns mouse-look's enhancement on with the rest, so it is not
       expected off there; a replay's input is the recording's, never a walk of ours) */
    if (replaying) return AR_EV_REPLAY;
    if (!mouse_look_enh) return AR_EV_LOOK_OFF;
    if (panel) return AR_EV_PANEL;
    if (!focused) return AR_EV_FOCUS;
    return -1;
}

/* the word for the log */
static inline const char *ar_event_name(int ev)
{
    static const char *const N[AR_EV_COUNT] = {"its key", "a movement key", "the menu", "the settings screen", "the map",
        "the inventory", "a conversation", "the focus lost", "a new level", "death", "a game loaded", "the screen left play",
        "the row turned Off", "mouse-look off", "a replay"};
    return ev >= 0 && ev < AR_EV_COUNT ? N[ev] : "?";
}
#endif

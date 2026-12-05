/* quicksave.h (2026-12-04): the quick save and quick load keys' rules (work\PLAN-quicksave.md; the Keys tab's
   "Quick save" and "Quick load", the Esc menu's Game row "Quick save keys"). Pure: no I/O, so tests\quicksave_test.c
   checks them on the processor. uwfront.c's our_action asks qs_decide before it queues the game's own save or load
   (uwinv.c's UWI_OP_SAVE / UWI_OP_LOAD, as the save and load pages do), and uwinv.c asks again on the game's thread
   (in the air, dead) at the moment of the save.

   The one hard rule: a quick save never writes a slot the player did not pick. The slot it uses is the last one the
   game's own DoSaveRest (GAMEWRAP.C) saved to or restored from with success in this run, whoever asked it (our save
   and load pages, the original's options panel, the quick keys themselves); with none yet, nothing is saved. */
#ifndef QUICKSAVE_H
#define QUICKSAVE_H
#include <stdio.h>

/* the screens (screen.h's PS_*, uwinput.h's UWI_PS_*; repeated so this stays alone) */
enum { QS_PS_BOOT = 0, QS_PS_MENU, QS_PS_GAME, QS_PS_MAP, QS_PS_CONV, QS_PS_CUT_WINDOW, QS_PS_CUT_FULL, QS_PS_DEATH,
       QS_PS_ENDING, QS_PS_CHARGEN, QS_PS_TEXT };

/* what qs_decide says: QS_GO, or why not */
enum { QS_GO = 0, QS_OFF, QS_NO_SLOT, QS_NO_MENU, QS_SCREEN, QS_IN_AIR, QS_DEAD, QS_EMPTY,
       QS_BUSY };   /* (2026-12-04, review: not qs_decide's; the game's command ring was full, nothing queued) */

typedef struct {
    int on;          /* the Esc row Quick save keys */
    int menu_ok;     /* our save page could open here now (uwfront.c's F5 test) and no menu or settings screen is up */
    int screen;      /* QS_PS_*: the game's screen now */
    int conv;        /* a conversation's pieces are shown (uwconv.c uwc_shown) */
    int in_air;      /* the game's thread: PN.acc[2] or PN.vel[2] non-zero (PHYSICS.C: in the air the player only turns) */
    int dead;        /* the game's thread: the player has no hit points left */
    int slot_used;   /* load: the remembered slot still holds a game (SAVEn\DESC) */
} QsState;

/* the remembered slot: 0 none, else 1..4 */
typedef struct { int slot; } QsMem;

/* DoSaveRest's outcome (its message number msg, string 0xA0 + msg): a save that succeeded (5) or a restore that did
   (2) makes slot the remembered one; a failure (1 no game there, 3 restore failed, 4 save failed) leaves it */
static inline void qs_remember(QsMem *m, int restore, int slot, int msg)
{
    if (!m || slot < 1 || slot > 4) return;
    if ((restore && msg == 2) || (!restore && msg == 5)) m->slot = slot;
}

/* may the quick save (load 0) or quick load (load 1) go ahead now: QS_GO, or the reason it may not. The order: the
   switch, then where we are (nothing is said about a slot over a conversation), then the slot */
static inline int qs_decide(const QsMem *m, int load, const QsState *s)
{
    if (!s || !s->on) return QS_OFF;
    if (s->screen != QS_PS_GAME || s->conv) return QS_SCREEN;
    if (!s->menu_ok) return QS_NO_MENU;
    if (s->dead) return QS_DEAD;
    if (s->in_air && !load) return QS_IN_AIR;   /* (a load mid-fall is what our load page does too: the save holds no motion) */
    if (!m || m->slot < 1 || m->slot > 4) return QS_NO_SLOT;
    if (load && !s->slot_used) return QS_EMPTY;
    return QS_GO;
}

/* the message for a refusal (never empty for one; QS_OFF: none, the keys do nothing then) */
static inline const char *qs_why_text(int why, int load)
{
    switch (why) {
    case QS_NO_SLOT: return load ? "Quick load: load or save a game once from the menu first (F9 or F5); the quick keys then use that slot."
                                 : "Quick save: save once from the menu first (F5); the quick keys then use that slot.";
    case QS_NO_MENU: return load ? "Quick load: not now (the game cannot be loaded here)." : "Quick save: not now (the game cannot be saved here).";
    case QS_SCREEN: return load ? "Quick load: only in play, not here." : "Quick save: only in play, not here.";
    case QS_IN_AIR: return "Quick save: not while falling or jumping.";
    case QS_DEAD: return load ? "Quick load: not now." : "Quick save: not now.";
    case QS_EMPTY: return "Quick load: that slot holds no saved game any more.";
    case QS_BUSY: return load ? "Quick load: busy, try again." : "Quick save: busy, try again.";
    default: return "";
    }
}

/* "Quick saved: Slot II - Level 3, 12-04 18:22" (or "Quick loaded: ..."), with a newline for the message box */
static inline void qs_done_text(char *out, size_t n, int load, int slot, const char *desc)
{
    static const char *const SL[4] = {"Slot I", "Slot II", "Slot III", "Slot IV"};
    if (!out || !n) return;
    snprintf(out, n, "%s: %s - %s\n", load ? "Quick loaded" : "Quick saved", slot >= 1 && slot <= 4 ? SL[slot - 1] : "?",
             desc && desc[0] ? desc : "(no name)");
}
#endif

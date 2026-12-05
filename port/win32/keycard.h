/* keycard.h (2026-12-04): the key card's lines (work\PLAN-keycard.md; the Esc menu's Game row "Key card", the Keys
   tab's "Key card" command). The card is made each time from the LIVE key table: uwinput.c's commands and the keys
   the player has given them now (uwi_cmd_get(i, 0, ...), what the Keys tab shows), so it is right after any change
   there. Only uwinput.h's functions are used (plain C), so tests\keycard_test.c checks the card on the processor with
   uwinput.c linked. uwfront.c builds it while the card shows and hands the lines to the renderer (uwv_keycard).

   A line is "#Heading" or "label\tkeys": the keys of the entry's commands joined by " / " (a command with no key
   is left out; none at all: "none"). An entry whose commands are all missing from the table, or hidden by the
   caller (a row Off), is left out. */
#ifndef KEYCARD_H
#define KEYCARD_H
#include <stdio.h>
#include <string.h>
#include "uwinput.h"

#define KC_MAX 48     /* lines at most (6 headings and the entries) */
#define KC_LINE 112

typedef struct {
    int n;
    char line[KC_MAX][KC_LINE];
    char foot[KC_LINE];   /* how to show or hide the card, and where keys change */
} KcCard;

/* the card's entries, in its six groups. ids: the commands (uwinput.c CMD's id) whose keys the entry shows */
typedef struct { const char *label; const char *ids[3]; } KcEntry;
static const KcEntry KC_ENTRIES[] = {
    {"#Moving", {0}},
    {"Walk forward", {"walk", "walk2"}},
    {"Walk back", {"back", "back2"}},
    {"Step left / right", {"left", "right"}},
    {"Turn left / right", {"turnleft", "turnright"}},
    {"Run (hold)", {"run"}},
    {"Jump", {"jump"}},
    {"Auto-run on / off", {"autorun"}},
    {"#Fighting and magic", {0}},
    {"Fight mode (then left click)", {"fight"}},
    {"Cast the spell", {"cast"}},
    {"Rune bag", {"runes"}},
    {"Cast the runes on the shelf", {"runecast"}},
    {"Take the last rune off", {"runeoff"}},
    {"#Looking and using", {0}},
    {"Use (talk, open, take)", {"use"}},
    {"Look", {"look"}},
    {"Look up / down", {"lookup", "lookdown"}},
    {"Look straight ahead", {"centre"}},
    {"Track", {"track"}},
    {"Sleep", {"sleep"}},
    {"#Screens", {0}},
    {"Map", {"map"}},
    {"Inventory", {"inventory", "tab"}},
    {"Character page", {"character"}},
    {"Conversation journal", {"journal"}},
    {"#Saving", {0}},
    {"Save page", {"save"}},
    {"Load page", {"load"}},
    {"Quick save", {"quicksave"}},
    {"Quick load", {"quickload"}},
    {"#Menu", {0}},
    {"Esc menu", {"esc", "menu2"}},
    {"Settings screen", {"settings"}},
    {"Screenshot", {"shot"}},
    {"This key card", {"keycard"}},
};
#define KC_NENTRIES ((int)(sizeof KC_ENTRIES / sizeof KC_ENTRIES[0]))

/* the command with this id, -1 none */
static inline int kc_find(const char *id)
{
    for (int i = 0; i < uwi_cmd_count(); i++)
        if (uwi_cmd_label(i)[0] != '#' && !strcmp(uwi_cmd_id(i), id)) return i;
    return -1;
}

/* the card now. keytext: a key and its modifier as the Keys tab names them (uwfront.c key_text); shown: 0 for a
   command id the card must leave out now (its row Off), NULL every one */
static inline void kc_build(KcCard *c, void (*keytext)(int key, int shift, char *out, size_t n), int (*shown)(const char *id))
{
    if (!c) return;
    c->n = 0, c->foot[0] = 0;
    for (int e = 0; e < KC_NENTRIES && c->n < KC_MAX; e++) {
        const KcEntry *E = &KC_ENTRIES[e];
        if (E->label[0] == '#') {   /* a heading: kept only when an entry follows it (dropped below if none did) */
            if (c->n > 0 && c->line[c->n - 1][0] == '#') c->n--;
            snprintf(c->line[c->n++], KC_LINE, "%s", E->label);
            continue;
        }
        char keys[80] = "";
        int any = 0;
        for (int k = 0; k < 3 && E->ids[k]; k++) {
            int i = kc_find(E->ids[k]), key, sh;
            char t[48];
            if (i < 0 || (shown && !shown(E->ids[k]))) continue;
            any = 1;
            uwi_cmd_get(i, 0, &key, &sh);
            if (!key) continue;
            keytext(key, sh, t, sizeof t);
            if (keys[0]) strncat(keys, " / ", sizeof keys - strlen(keys) - 1);
            strncat(keys, t, sizeof keys - strlen(keys) - 1);
        }
        if (!any) continue;
        snprintf(c->line[c->n++], KC_LINE, "%s\t%s", E->label, keys[0] ? keys : "none");
    }
    if (c->n > 0 && c->line[c->n - 1][0] == '#') c->n--;
    {
        int i = kc_find("keycard"), key = 0, sh = 0;
        char t[48] = "";
        if (i >= 0) uwi_cmd_get(i, 0, &key, &sh);
        if (key) keytext(key, sh, t, sizeof t);
        snprintf(c->foot, KC_LINE, "%s%sChange any key: Esc menu, Keys tab.", t, t[0] ? ": show or hide this card.  " : "");
    }
}

/* the card as one text (the tests compare it whole) */
static inline void kc_text(const KcCard *c, char *out, size_t n)
{
    size_t o = 0;
    if (!out || !n) return;
    out[0] = 0;
    for (int i = 0; c && i < c->n && o + 1 < n; i++) {
        int w = snprintf(out + o, n - o, "%s\n", c->line[i]);
        if (w < 0) break;
        o += (size_t)w;
    }
    if (c && o + 1 < n) snprintf(out + o, n - o, "%s\n", c->foot);
}
#endif

/* uwjournal.h (2026-12-04): the conversation journal's glue (uwjournal.c): the row's switch, the hooks that feed it,
   the save's hooks, and what our page reads. No game header and no Windows one. */
#ifndef UWJOURNAL_H
#define UWJOURNAL_H
#include <stddef.h>
#include "uwjstore.h"

#define UWJ_FILE "UWRJRNL.DAT"          /* in SAVE0 beside the game's own files, copied into each slot with them */

void port_journal_set(int on);          /* the Esc menu's row (settings.txt journal) */
int port_journal_on(void);

/* the conversation (uwconvrec.c's hooks, the game's thread) */
void port_conv_where(int level, int day);   /* CONVERSE.C strt_converse: PlayerLevel, game_clock / CONV_DAY */
void uwj_rec_begin(int cnv);
void uwj_rec_who(const char *name);
void uwj_rec_piece(const char *raw);    /* a piece printed in the NPC's scroll */
void uwj_rec_typed(const char *typed);  /* babl_ask's answer */
void uwj_rec_end(void);

/* the save (GAMEWRAP.C, BABL.C; dir the game's DOS path "SAVE0\\") */
void port_journal_new(void);
void port_journal_save(const char *dir);
void port_journal_load(const char *dir);

/* our page (the window's thread): copies taken under the lock */
unsigned uwj_ui_serial(void);
int uwj_ui_people(UwjPerson *out, int max);
size_t uwj_ui_text(const char *who, int cnv, char *out, size_t n);
#endif

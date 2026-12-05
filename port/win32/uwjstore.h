/* uwjstore.h: the conversation journal's store (uwjstore.c), pure C: no game header, no Windows one, no logger (the
   caller's log function), so that tests\uwjournal_test.c builds it alone. The glue (uwjournal.c) keeps one store,
   feeds it from the conversation hooks (uwconvrec.c) and reads and writes it with the save (GAMEWRAP.C).

   A talk is one conversation: who (its name as get_name gave it), the conversation (cnv_id), the level and the
   in-game day it began on, and its lines in order. A line is a kind byte and the text with the original's escapes
   taken out:
     UWJ_NPC   what the other said (npc_say)       UWJ_PLAYER  the answer the player chose (play_say: "\1...")
     UWJ_NARR  narration (print: "\2...")          UWJ_TYPED   what the player typed (babl_ask)
   The talk's text holds them as "<kind><text>\n" one after another. */
#ifndef UWJSTORE_H
#define UWJSTORE_H
#include <stddef.h>
#include <stdio.h>

enum { UWJ_NPC = 'N', UWJ_PLAYER = 'P', UWJ_NARR = 'T', UWJ_TYPED = 'A' };
#define UWJ_NAME 40                     /* strt_converse's name[0x28] */
#define UWJ_LIMIT (2u * 1024u * 1024u)  /* the text kept at most: past it the oldest talks go */
#define UWJ_MAGIC "UWRJRNL 1\n"

typedef struct {
    char who[UWJ_NAME];
    int cnv, level, day;
    char *text;                         /* "<kind><text>\n" ..., len bytes (no terminator counted; one kept after) */
    size_t len, cap;
} UwjTalk;

typedef struct {
    UwjTalk *t;                         /* oldest first */
    int n, cap;
    size_t bytes;                       /* the text of all talks: what the limit counts */
    size_t limit;
    int open;                           /* the last talk is still going (uwj_begin, no uwj_end yet) */
    int full_said;                      /* the open talk alone reached the limit: said once */
    void (*log)(const char *msg);       /* NULL: nothing said */
} UwjStore;

void uwj_init(UwjStore *s, size_t limit, void (*log)(const char *msg));
void uwj_clear(UwjStore *s);            /* every talk gone, the memory freed */
void uwj_free(UwjStore *s);
/* a conversation begins (the one before it ended first) */
void uwj_begin(UwjStore *s, int cnv, int level, int day);
void uwj_who(UwjStore *s, const char *name);
/* a piece printed in the NPC's scroll as scroll_print got it (escapes kept, '\n' in it): its kind from its first
   colour escape (\1 the player's answer, \2 narration, else the other's), cut into lines at its newlines */
void uwj_piece(UwjStore *s, const char *raw);
void uwj_line(UwjStore *s, int kind, const char *raw);   /* one line of a given kind (escapes taken out too) */
void uwj_end(UwjStore *s);              /* a talk with no line is dropped */

/* the file: 0 written / read; -1 a write failed, or the file is not a journal (the store left empty) */
int uwj_write(const UwjStore *s, FILE *f);
int uwj_read(UwjStore *s, FILE *f);
/* by path: save 1 written, 0 failed. load: 1 read, 0 no file (empty), -1 not a journal (empty) */
int uwj_save_path(const UwjStore *s, const char *path);
int uwj_load_path(UwjStore *s, const char *path);
int uwj_equal(const UwjStore *a, const UwjStore *b);

/* the people talked to: one for each who and conversation, the newest talk first */
typedef struct { char who[UWJ_NAME]; int cnv, talks, level, day, last; } UwjPerson;
int uwj_people(const UwjStore *s, UwjPerson *out, int max);
/* every talk with one of them, oldest first, for the reader page (src\menu_draw.c md_page): paragraphs ended by '\n',
   each beginning with its kind for the page: 1 a talk's heading, 5 the newest talk's heading (the page opens there),
   2 the other's words, 3 the player's, 4 narration. Returns the length (out cut short at n - 1) */
size_t uwj_person_text(const UwjStore *s, const char *who, int cnv, char *out, size_t n);
#endif

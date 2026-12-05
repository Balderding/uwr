/* uwjournal.c (2026-12-04): the conversation journal (the Esc menu's row Conversation journal, settings.txt journal;
   the key T opens its page, uwfront.c). One store (uwjstore.c) behind a spin lock: the conversation hooks
   (uwconvrec.c, from the original's CONVERSE.C and SCROLLIO.C) and the save's (GAMEWRAP.C, BABL.C) add to it and
   write and read it on the game's thread; our menu reads it on the window's. It only records: nothing here changes
   what the game does.

   Kept with the save as Map what I saw's SAVE0\UWRMAP.DAT and the hunters' SAVE0\UWNEW.DAT are: SaveGame writes
   SAVE0\UWRJRNL.DAT just before it copies every file of SAVE0 into SAVEn (port_journal_save); RestoreGame reads it
   after it has copied SAVEn back into SAVE0 (port_journal_load: no file, an empty journal; a bad one, empty and a log
   line); init_babl, which starts a new game's SAVE0 (and runs once at the program's start), empties it
   (port_journal_new).

   Off (or a replay: rp_request 2): no hook records, no file is written or read; the journal in memory is emptied at a
   new game or a load as ever, so turning it On later starts clean. */
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "rlog.h"
#include "uwjstore.h"
#include "uwjournal.h"

int plat_resolve(const char *dospath, int mode, char *out, size_t outsz);   /* the runtime's platform/plat.h */
extern int16_t rp_request;              /* 2: a replay: its files are the recording's, nothing of ours */

static UwjStore J;
static int made;
static atomic_flag lk = ATOMIC_FLAG_INIT;
static int on = 1;                      /* the row (uwfront.c sets it from settings.txt at the start, and when stepped) */
static int where_level, where_day;      /* port_conv_where: the place of the conversation about to begin */
static unsigned serial;                 /* counts the changes the page shows (uwj_ui_serial) */

static void lock(void) { while (atomic_flag_test_and_set_explicit(&lk, memory_order_acquire)) ; }
static void unlock(void) { atomic_flag_clear_explicit(&lk, memory_order_release); }
static void jlog(const char *m) { RLOG_W("journal", "%s", m); }
static void make(void) { if (!made) uwj_init(&J, UWJ_LIMIT, jlog), made = 1; }
static int live(void) { return on && rp_request != 2; }

void port_journal_set(int v) { on = v != 0; }
int port_journal_on(void) { return on; }

/* ---- from the conversation (game thread) ---- */
void port_conv_where(int level, int day) { where_level = level, where_day = day; }
void uwj_rec_begin(int cnv)
{
    if (!live()) return;
    lock();
    make();
    uwj_begin(&J, cnv, where_level, where_day);
    serial++;
    unlock();
}
void uwj_rec_who(const char *name)
{
    if (!live()) return;
    lock();
    uwj_who(&J, name);
    unlock();
}
void uwj_rec_piece(const char *raw)
{
    if (!live()) return;
    lock();
    uwj_piece(&J, raw);
    serial++;
    unlock();
}
void uwj_rec_typed(const char *typed)
{
    if (!live() || !typed || !typed[0]) return;
    lock();
    uwj_line(&J, UWJ_TYPED, typed);
    serial++;
    unlock();
}
void uwj_rec_end(void)
{
    if (!live()) return;
    lock();
    uwj_end(&J);
    serial++;
    unlock();
}

/* ---- with the save (game thread) ---- */
static int path_of(const char *dir, int create, char *out, size_t n)
{
    char dos[80];
    snprintf(dos, sizeof dos, "%s" UWJ_FILE, dir);
    return plat_resolve(dos, create ? 2 /* PLAT_CREATE */ : 0 /* PLAT_READ */, out, n) == 0;
}
void port_journal_new(void)
{
    lock();
    make();
    uwj_clear(&J);
    serial++;
    unlock();
}
void port_journal_save(const char *dir)
{
    char path[1200];
    if (!live()) {   /* (Off: no file written) */
        /* (2026-12-04, review: Off = today in the saves too. RestoreGame copied the slot's whole folder into SAVE0,
           a journal saved with the row On with it; left there, SaveGame's copy_dir would carry it into the new slot.
           SAVE0's working copy only (dir is SaveGame's HomeDir), removed just before that copy; never a slot's own) */
        if (path_of(dir, 0, path, sizeof path) && remove(path) == 0) RLOG_I("journal", "Off: %s not carried into this save", path);
        return;
    }
    if (!path_of(dir, 1, path, sizeof path)) { RLOG_W("journal", "no path for %s%s: the journal is not saved", dir, UWJ_FILE); return; }
    lock();
    make();
    uwj_end(&J);   /* (a save inside a conversation cannot happen; a talk left open is closed here all the same) */
    int ok = uwj_save_path(&J, path) == 1;
    int n = J.n;
    size_t b = J.bytes;
    unlock();
    if (ok) RLOG_I("journal", "saved %d talks (%zu bytes) to %s", n, b, path);
    else RLOG_E("journal", "cannot write %s: the journal is not in this save", path);
}
void port_journal_load(const char *dir)
{
    char path[1200];
    lock();
    make();
    uwj_clear(&J);
    serial++;
    unlock();
    if (!live()) return;   /* (Off: nothing read) */
    if (!path_of(dir, 0, path, sizeof path)) { RLOG_I("journal", "no journal in this save: an empty one"); return; }
    lock();
    int r = uwj_load_path(&J, path);
    int n = J.n;
    serial++;
    unlock();
    if (r > 0) RLOG_I("journal", "loaded %d talks from %s", n, path);
    else if (r == 0) RLOG_I("journal", "no journal in this save (%s): an empty one", path);
    else RLOG_W("journal", "%s is not a journal this version can read (cut short or damaged): an empty one", path);
}
/* ---- for our page (window thread) ---- */
unsigned uwj_ui_serial(void)
{
    lock();
    unsigned s = serial;
    unlock();
    return s;
}
int uwj_ui_people(UwjPerson *out, int max)
{
    lock();
    make();
    int n = uwj_people(&J, out, max);
    unlock();
    return n;
}
size_t uwj_ui_text(const char *who, int cnv, char *out, size_t n)
{
    lock();
    make();
    size_t k = uwj_person_text(&J, who, cnv, out, n);
    unlock();
    return k;
}

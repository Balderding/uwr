/* uwjournal_test.c (2026-12-04): the conversation journal's store (port\win32\uwjstore.c) and its save glue
   (port\win32\uwjournal.c) on the processor alone, no game. work\PLAN-journal.md's pass marks:
     (b) talks added, saved, loaded back the same; a cut short, damaged or foreign file gives an empty journal and an
         error, never a crash; a missing one an empty journal; the limit drops the oldest talks; the people newest first.
     (c) the save slots on a made-up save tree (ROOT\SAVE0, SAVE1, SAVE2), in the order GAMEWRAP.C does it: a save
         writes our file into SAVE0, then every file of SAVE0 is copied into SAVEn; a load empties SAVE0, copies SAVEn
         into it and reads our file; a new game empties SAVE0 and the journal (init_babl).
   Build: clang -std=c17 -Wall -Iport\win32 -o <out> tests\uwjournal_test.c port\win32\uwjstore.c port\win32\uwjournal.c
   Run:   uwjournal_test ROOT      (a folder of its own: its SAVE0..2 are emptied and filled; nothing else touched)
   No text of the game's: the lines here are made up. */
#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#define MKDIR(p) mkdir(p, 0755)
#endif
#include "uwjstore.h"
#include "uwjournal.h"

static int fails, checks;
#define CHECK(c, what) do { checks++; if (c) printf("ok   %s\n", what); else { fails++; printf("FAIL %s (line %d)\n", what, __LINE__); } } while (0)

/* ---- what the glue needs from the program ---- */
static char root[512];
int16_t rp_request;
void rlog(int level, const char *tag, const char *fmt, ...)
{
    va_list a;
    va_start(a, fmt);
    printf("     log %d %s: ", level, tag);
    vprintf(fmt, a);
    printf("\n");
    va_end(a);
}
const char *rlog_errno(void) { return strerror(errno); }
/* the game's DOS path ("SAVE0\\UWRJRNL.DAT") under root, as the runtime's plat_resolve gives the home's */
int plat_resolve(const char *dospath, int mode, char *out, size_t outsz)
{
    char p[512];
    size_t k = 0;
    for (const char *c = dospath; *c && k + 1 < sizeof p; c++) p[k++] = *c == '\\' ? '/' : *c;
    p[k] = 0;
    snprintf(out, outsz, "%s/%s", root, p);
    if (mode == 0) { FILE *f = fopen(out, "rb"); if (!f) return -1; fclose(f); }
    return 0;
}

static int logs;
static void count_log(const char *m) { logs++; printf("     store: %s\n", m); }

/* ---- (b) the store ---- */
static void fill(UwjStore *s)
{
    uwj_begin(s, 3, 1, 0);
    uwj_who(s, "Alpha Tester");
    uwj_piece(s, "\\PHello, stranger. This is a made-up line.\n");
    uwj_piece(s, "\\1Who are you?\\0\n");
    uwj_piece(s, "\\PI am the first test.\nAnd this is a second line\\m of it.\n");
    uwj_piece(s, "\\2The tester looks at you.\\0\n");
    uwj_end(s);
    uwj_begin(s, 7, 2, 1);
    uwj_who(s, "Beta");
    uwj_piece(s, "\\PWhat is the word?\n");
    uwj_line(s, UWJ_TYPED, "testword");
    uwj_end(s);
    uwj_begin(s, 9, 2, 1);    /* a talk with nothing said: not kept */
    uwj_who(s, "Gamma");
    uwj_end(s);
    uwj_begin(s, 3, 4, 2);
    uwj_who(s, "Alpha Tester");
    uwj_piece(s, "\\PBack again?\n");
    uwj_end(s);
}

static long fsize(const char *p) { struct stat st; return stat(p, &st) == 0 ? (long)st.st_size : -1; }
static char *slurp(const char *p, long *n)
{
    FILE *f = fopen(p, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *b = malloc((size_t)*n + 1);
    if (b && fread(b, 1, (size_t)*n, f) != (size_t)*n) { free(b); b = NULL; }
    fclose(f);
    return b;
}
static void spit(const char *p, const char *b, long n)
{
    FILE *f = fopen(p, "wb");
    if (!f) return;
    fwrite(b, 1, (size_t)n, f);
    fclose(f);
}

static void test_store(void)
{
    UwjStore a, b;
    char p[600], q[600];
    uwj_init(&a, 0, count_log), uwj_init(&b, 0, count_log);
    fill(&a);
    CHECK(a.n == 3, "three talks kept (the empty one dropped)");
    CHECK(a.n == 3 && !strcmp(a.t[0].text, "NHello, stranger. This is a made-up line.\nPWho are you?\nNI am the first test.\n"
                                            "NAnd this is a second line of it.\nTThe tester looks at you.\n"),
          "escapes out, pieces cut at newlines, kinds: N P N N T");
    CHECK(a.n == 3 && !strcmp(a.t[1].text, "NWhat is the word?\nAtestword\n"), "typed answer kept as A");
    CHECK(a.n == 3 && a.t[0].level == 1 && a.t[0].day == 0 && a.t[0].cnv == 3 && !strcmp(a.t[0].who, "Alpha Tester"), "who, cnv, level, day");

    UwjPerson pp[8];
    int np = uwj_people(&a, pp, 8);
    CHECK(np == 2 && !strcmp(pp[0].who, "Alpha Tester") && pp[0].talks == 2 && pp[0].level == 4 && pp[0].day == 2 &&
          !strcmp(pp[1].who, "Beta") && pp[1].talks == 1, "people: newest first, talks counted, last place");
    np = uwj_people(&a, pp, 1);
    CHECK(np == 1 && pp[0].talks == 2, "people: a full list still counts its talks");
    char txt[4096];
    size_t tl = uwj_person_text(&a, "Alpha Tester", 3, txt, sizeof txt);
    CHECK(tl > 0 && txt[0] == 1 && strstr(txt, "Talk 1 of 2: level 1, day 1\n") && strstr(txt, "\x05Talk 2 of 2: level 4, day 3\n") &&
          strstr(txt, "\x03Who are you?\n") && strstr(txt, "\x04The tester") && strstr(txt, "\x02" "Back again?\n"),
          "reader text: headings (the newest marked 5), kinds 2 3 4");
    tl = uwj_person_text(&a, "Alpha Tester", 3, txt, 20);
    CHECK(tl == 19 && txt[19] == 0, "reader text cut short safely");

    snprintf(p, sizeof p, "%s/store.dat", root);
    CHECK(uwj_save_path(&a, p) == 1, "saved");
    CHECK(uwj_load_path(&b, p) == 1 && uwj_equal(&a, &b), "loaded back the same");
    snprintf(q, sizeof q, "%s/store2.dat", root);
    long n1, n2;
    uwj_save_path(&b, q);
    char *x = slurp(p, &n1), *y = slurp(q, &n2);
    CHECK(x && y && n1 == n2 && !memcmp(x, y, (size_t)n1), "a second save is byte for byte the first");
    free(y);

    /* cut short at every length: an empty journal, an error, no crash */
    int bad_ok = 1;
    snprintf(q, sizeof q, "%s/cut.dat", root);
    for (long k = 0; k < n1 && x; k++) {
        spit(q, x, k);
        uwj_load_path(&b, p);   /* (a full one first: the bad one must empty it) */
        int r = uwj_load_path(&b, q);
        if (r != -1 || b.n != 0 || b.bytes != 0) { bad_ok = 0; printf("     cut at %ld: r %d n %d\n", k, r, b.n); }
    }
    CHECK(bad_ok, "every truncation: -1 and empty");
    /* each byte changed in turn: never a crash; a read that passes is a journal that saves again */
    int flips = 0, passed = 0, sane = 1;
    for (long k = 0; k < n1 && x; k++) {
        char *z = malloc((size_t)n1);
        memcpy(z, x, (size_t)n1);
        z[k] ^= (char)(k % 3 == 0 ? 0x01 : k % 3 == 1 ? 0x40 : 0x0A);
        spit(q, z, n1);
        int r = uwj_load_path(&b, q);
        flips++;
        if (r == 1) {
            passed++;
            if (uwj_save_path(&b, p) != 1) sane = 0;   /* (p rewritten from it: still a journal) */
            UwjStore c;
            uwj_init(&c, 0, NULL);
            if (uwj_load_path(&c, p) != 1 || !uwj_equal(&b, &c)) sane = 0;
            uwj_free(&c);
        } else if (r != -1 || b.n || b.bytes) sane = 0;
        free(z);
    }
    printf("     %d bytes changed in turn: %d still read as a journal (a letter of the text), the rest refused\n", flips, passed);
    CHECK(sane, "flipped bytes: refused (empty) or a sound journal, never a crash");
    spit(q, "NOTAJOURNAL\n", 12);
    CHECK(uwj_load_path(&b, q) == -1 && b.n == 0, "a foreign file: -1 and empty");
    spit(q, "UWRJRNL 1\ntalks 1\ntalk 1 1 1 3 99999999\nabc", 43);
    CHECK(uwj_load_path(&b, q) == -1 && b.n == 0, "a length past the end: -1 and empty");
    spit(q, "UWRJRNL 1\ntalks 99999999999\n", 28);
    CHECK(uwj_load_path(&b, q) == -1 && b.n == 0, "a huge count: -1 and empty");
    spit(q, "UWRJRNL 1\ntalks 1\ntalk 1 1 1 1 3\nAXy\n\nend\n", 42);
    CHECK(uwj_load_path(&b, q) == -1 && b.n == 0, "a line of an unknown kind: -1 and empty");
    snprintf(q, sizeof q, "%s/none.dat", root);
    remove(q);
    uwj_load_path(&b, p);
    CHECK(uwj_load_path(&b, q) == 0 && b.n == 0, "a missing file: 0 and empty");
    free(x);

    /* the limit: 2000 bytes; talks of about 300 bytes: the oldest go, the newest stays, the total under it */
    UwjStore c;
    char line[300];
    uwj_init(&c, 2000, count_log);
    logs = 0;
    memset(line, 'x', sizeof line - 1), line[sizeof line - 1] = 0;
    for (int i = 0; i < 20; i++) {
        char who[16];
        snprintf(who, sizeof who, "P%d", i);
        uwj_begin(&c, i, 1, i);
        uwj_who(&c, who);
        uwj_line(&c, UWJ_NPC, line);
        uwj_end(&c);
    }
    CHECK(c.bytes <= 2000 && c.n > 0 && c.n < 20 && !strcmp(c.t[c.n - 1].who, "P19") && c.t[0].cnv == 20 - c.n, "the limit: oldest dropped, newest kept, under 2000");
    CHECK(logs >= 20 - c.n, "a log line for each talk dropped");
    /* the open talk alone past the limit: its rest not kept, never itself dropped */
    uwj_begin(&c, 99, 1, 1);
    uwj_who(&c, "Long");
    for (int i = 0; i < 20; i++) uwj_line(&c, UWJ_NPC, line);
    CHECK(c.n >= 1 && !strcmp(c.t[c.n - 1].who, "Long") && c.bytes <= 2000 && c.t[c.n - 1].len > 0, "an open talk is never dropped, the total kept under");
    uwj_end(&c);
    uwj_free(&c), uwj_free(&a), uwj_free(&b);
}

/* ---- (c) the slots ---- */
static void dir_path(char *out, size_t n, int slot) { snprintf(out, n, "%s/SAVE%d", root, slot); }
static void clear_dir(int slot)   /* GAMEWRAP.C clear_dir: every file in it deleted */
{
    char d[600], f[1200];
    dir_path(d, sizeof d, slot);
    MKDIR(d);
    DIR *h = opendir(d);
    struct dirent *e;
    while (h && (e = readdir(h)) != NULL) {
        if (e->d_name[0] == '.') continue;
        snprintf(f, sizeof f, "%s/%s", d, e->d_name);
        remove(f);
    }
    if (h) closedir(h);
}
static void copy_dir(int from, int to)   /* GAMEWRAP.C copy_dir: every file of from copied into to */
{
    char a[600], b[600], fa[1200], fb[1200];
    dir_path(a, sizeof a, from), dir_path(b, sizeof b, to);
    DIR *h = opendir(a);
    struct dirent *e;
    while (h && (e = readdir(h)) != NULL) {
        if (e->d_name[0] == '.') continue;
        long n;
        snprintf(fa, sizeof fa, "%s/%s", a, e->d_name), snprintf(fb, sizeof fb, "%s/%s", b, e->d_name);
        char *x = slurp(fa, &n);
        if (x) spit(fb, x, n), free(x);
    }
    if (h) closedir(h);
}
static void game_file(int slot, const char *name, const char *what)   /* one of the game's own files (PLAYER.DAT ...) */
{
    char p[1200];
    snprintf(p, sizeof p, "%s/SAVE%d/%s", root, slot, name);
    spit(p, what, (long)strlen(what));
}
/* SaveGame: SAVEn made and emptied, the game's files written to SAVE0, port_journal_save, then copy_dir */
static void save_game(int slot)
{
    clear_dir(slot);
    game_file(0, "PLAYER.DAT", "player");
    port_journal_save("SAVE0\\");
    copy_dir(0, slot);
}
/* RestoreGame: SAVE0 emptied, SAVEn copied in, ..., port_journal_load */
static void load_game(int slot)
{
    clear_dir(0);
    copy_dir(slot, 0);
    port_journal_load("SAVE0\\");
}
static void new_game(void)   /* MAINMENU.C: clear_dir("SAVE0\\"), copy LEV.ARK, init_babl */
{
    clear_dir(0);
    game_file(0, "LEV.ARK", "levels");
    port_journal_new();
}
static void talk(const char *who, int cnv, const char *says)
{
    port_conv_where(1, 0);
    uwj_rec_begin(cnv);
    uwj_rec_who(who);
    uwj_rec_piece(says);
    uwj_rec_end();
}
static int people(UwjPerson *pp) { return uwj_ui_people(pp, 8); }
static int exists(int slot)
{
    char p[1200];
    snprintf(p, sizeof p, "%s/SAVE%d/" UWJ_FILE, root, slot);
    return fsize(p) >= 0;
}

static void test_slots(void)
{
    UwjPerson pp[8];
    int n;
    for (int i = 0; i < 3; i++) clear_dir(i);
    port_journal_set(1);
    new_game();
    CHECK(people(pp) == 0, "a new game: empty");
    talk("First", 1, "\\PThe first slot's talk.\n");
    save_game(1);
    CHECK(exists(0) && exists(1), "save to slot 1: the file in SAVE0 and in SAVE1");
    talk("Second", 2, "\\PThe second slot's talk.\n");
    save_game(2);
    n = people(pp);
    CHECK(n == 2 && !strcmp(pp[0].who, "Second"), "two talks before slot 2's save");
    load_game(1);
    n = people(pp);
    CHECK(n == 1 && !strcmp(pp[0].who, "First"), "load slot 1: its own journal (one talk)");
    load_game(2);
    n = people(pp);
    CHECK(n == 2 && !strcmp(pp[0].who, "Second") && !strcmp(pp[1].who, "First"), "load slot 2: its own journal (two talks)");
    new_game();
    CHECK(people(pp) == 0 && !exists(0), "a new game after a load: empty, SAVE0 without the file");
    load_game(1);
    CHECK(people(pp) == 1, "slot 1 again after the new game");

    /* Off: nothing recorded, no file written, none read */
    port_journal_set(0);
    new_game();
    talk("Third", 3, "\\PNot kept.\n");
    CHECK(people(pp) == 0, "Off: a talk not recorded");
    save_game(2);
    CHECK(!exists(0) && !exists(2), "Off: a save writes no file (SAVE0 and SAVE2 without it)");
    load_game(1);
    CHECK(people(pp) == 0, "Off: a load reads nothing (empty)");
    port_journal_set(1);
    load_game(2);
    CHECK(people(pp) == 0 && !exists(0), "a slot saved with Off loads empty when On");

    /* (2026-12-04, review) a slot with a journal loaded (its file now in SAVE0 too), the row turned Off, saved to
       another slot: the new slot gets no journal; the loaded slot keeps its own */
    load_game(1);
    CHECK(people(pp) == 1 && exists(0) && exists(1), "slot 1 loaded: its journal, the file in SAVE0");
    port_journal_set(0);
    save_game(2);
    CHECK(!exists(2) && !exists(0), "Off after a load: the save to slot 2 carries no journal (SAVE0's copy gone)");
    CHECK(exists(1), "Off: slot 1's own file untouched");
    port_journal_set(1);
    load_game(2);
    CHECK(people(pp) == 0, "slot 2 (saved Off) loads empty");
    load_game(1);
    CHECK(people(pp) == 1, "slot 1 still loads its journal");

    /* a damaged file in a slot: an empty journal, a log line, no crash */
    char p[1200];
    snprintf(p, sizeof p, "%s/SAVE1/" UWJ_FILE, root);
    spit(p, "UWRJRNL 1\ntalks 3\ntalk", 22);
    load_game(1);
    CHECK(people(pp) == 0, "a damaged slot file: empty");

    /* a replay: nothing of ours */
    rp_request = 2;
    talk("Replay", 5, "\\PNo.\n");
    CHECK(people(pp) == 0, "a replay: not recorded");
    rp_request = 0;
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: uwjournal_test ROOT (a scratch folder of its own)\n"); return 2; }
    snprintf(root, sizeof root, "%s", argv[1]);
    MKDIR(root);
    test_store();
    test_slots();
    printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}

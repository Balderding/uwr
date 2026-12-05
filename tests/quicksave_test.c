/* quicksave_test.c (2026-12-04): the quick save keys' rules (port\win32\quicksave.h) on the processor,
   work\PLAN-quicksave.md pass marks (a), (b) and (c). No game files, no window, no GPU.
     clang -std=c17 -O1 -Wall -I port\win32 -o build\tmp\quicksave_test.exe tests\quicksave_test.c && build\tmp\quicksave_test.exe
   (a) no remembered slot: QS_NO_SLOT for save and load, with every other condition fine, and a message that names
       the menu;
   (b) the remembered slot: only a save that succeeded (DoSaveRest's message 5) or a restore that did (2) sets it;
       failures (1, 3, 4) and bad slots leave it;
   (c) every blocked state refuses (not QS_GO) with a message: off (no message: the keys do nothing), the menu could
       not open, each screen that is not play, a conversation, dead, in the air (the save; the load as our load page),
       the remembered slot emptied (the load).
   Prints PASS / FAIL lines; exit 0 when all pass. */
#include <stdio.h>
#include <string.h>
#include "quicksave.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf(" FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static QsState fine(void)
{
    QsState s = {1, 1, QS_PS_GAME, 0, 0, 0, 1};
    return s;
}

int main(void)
{
    QsMem m = {0};
    QsState s = fine();
    char buf[96];

    /* (a) */
    for (int load = 0; load < 2; load++) {
        int why = qs_decide(&m, load, &s);
        CHECK(why == QS_NO_SLOT, "(a) no slot, %s: %d, expected QS_NO_SLOT", load ? "load" : "save", why);
        CHECK(strstr(qs_why_text(why, load), "menu") != NULL, "(a) the message names the menu: %s", qs_why_text(why, load));
    }
    for (int bad = -1; bad <= 5; bad += 6) {   /* (a slot out of 1..4: none) */
        QsMem b = {bad};
        CHECK(qs_decide(&b, 0, &s) == QS_NO_SLOT, "(a) slot %d counts as none", bad);
    }
    printf("%s (a) no remembered slot: no save, a message\n", fails ? "FAIL" : "PASS");

    /* (b) */
    int f0 = fails;
    qs_remember(&m, 0, 2, 4);   CHECK(m.slot == 0, "(b) a failed save remembered");
    qs_remember(&m, 1, 3, 1);   CHECK(m.slot == 0, "(b) a load of an empty slot remembered");
    qs_remember(&m, 1, 3, 3);   CHECK(m.slot == 0, "(b) a failed load remembered");
    qs_remember(&m, 0, 2, 5);   CHECK(m.slot == 2, "(b) a save to slot 2: %d", m.slot);
    CHECK(qs_decide(&m, 0, &s) == QS_GO, "(b) after a save, the quick save goes");
    qs_remember(&m, 1, 4, 2);   CHECK(m.slot == 4, "(b) a load of slot 4: %d", m.slot);
    qs_remember(&m, 0, 1, 4);   CHECK(m.slot == 4, "(b) a failed save to 1 changed it: %d", m.slot);
    qs_remember(&m, 1, 1, 3);   CHECK(m.slot == 4, "(b) a failed load of 1 changed it: %d", m.slot);
    qs_remember(&m, 0, 0, 5);   CHECK(m.slot == 4, "(b) slot 0 taken");
    qs_remember(&m, 0, 5, 5);   CHECK(m.slot == 4, "(b) slot 5 taken");
    qs_remember(&m, 1, 4, 5);   CHECK(m.slot == 4, "(b) a restore's message 5 is no restore");
    qs_remember(&m, 0, 3, 2);   CHECK(m.slot == 4, "(b) a save's message 2 is no save");
    qs_remember(NULL, 0, 1, 5); /* (no crash) */
    qs_remember(&m, 0, 1, 5);   CHECK(m.slot == 1, "(b) a save to slot 1: %d", m.slot);
    printf("%s (b) the remembered slot follows the saves and loads that succeeded\n", fails > f0 ? "FAIL" : "PASS");

    /* (c) */
    f0 = fails;
    for (int load = 0; load < 2; load++) {
        QsState t;
        int why;
        t = fine(), t.on = 0;
        CHECK(qs_decide(&m, load, &t) == QS_OFF && !qs_why_text(QS_OFF, load)[0], "(c) off");
        t = fine(), t.menu_ok = 0;
        why = qs_decide(&m, load, &t);
        CHECK(why == QS_NO_MENU && qs_why_text(why, load)[0], "(c) menu cannot open: %d", why);
        for (int sc = QS_PS_BOOT; sc <= QS_PS_TEXT; sc++) {
            if (sc == QS_PS_GAME) continue;
            t = fine(), t.screen = sc;
            why = qs_decide(&m, load, &t);
            CHECK(why == QS_SCREEN && qs_why_text(why, load)[0], "(c) screen %d, %s: %d", sc, load ? "load" : "save", why);
        }
        t = fine(), t.conv = 1;
        why = qs_decide(&m, load, &t);
        CHECK(why == QS_SCREEN && qs_why_text(why, load)[0], "(c) conversation: %d", why);
        t = fine(), t.dead = 1;
        why = qs_decide(&m, load, &t);
        CHECK(why == QS_DEAD && qs_why_text(why, load)[0], "(c) dead: %d", why);
        t = fine(), t.in_air = 1;
        why = qs_decide(&m, load, &t);
        if (!load) CHECK(why == QS_IN_AIR && qs_why_text(why, load)[0], "(c) save in the air: %d", why);
        else CHECK(why == QS_GO, "(c) a load in the air goes, as our load page's: %d", why);
        t = fine(), t.slot_used = 0;
        why = qs_decide(&m, load, &t);
        if (load) CHECK(why == QS_EMPTY && qs_why_text(why, load)[0], "(c) load of an emptied slot: %d", why);
        else CHECK(why == QS_GO, "(c) a save to an emptied slot goes (the player picked it): %d", why);
        /* a blocked state wins over the slot: nothing said about a slot over a conversation */
        QsMem none = {0};
        t = fine(), t.conv = 1;
        CHECK(qs_decide(&none, load, &t) == QS_SCREEN, "(c) conversation, no slot");
    }
    CHECK(qs_decide(&m, 0, NULL) == QS_OFF, "(c) no state");
    printf("%s (c) the blocked states refuse, with a message\n", fails > f0 ? "FAIL" : "PASS");

    /* the line said when it went through */
    f0 = fails;
    qs_done_text(buf, sizeof buf, 0, 2, "Level 3, 12-04 18:22");
    CHECK(!strcmp(buf, "Quick saved: Slot II - Level 3, 12-04 18:22\n"), "done text: %s", buf);
    qs_done_text(buf, sizeof buf, 1, 4, "");
    CHECK(!strcmp(buf, "Quick loaded: Slot IV - (no name)\n"), "done text: %s", buf);
    for (int why = QS_OFF + 1; why <= QS_BUSY; why++)
        for (int load = 0; load < 2; load++) {
            const char *t = qs_why_text(why, load);
            CHECK(!strchr(t, '\\'), "a colour escape in a message: %s", t);   /* (never red: no scroll colour at all) */
        }
    /* (2026-12-04, review) the command ring full: said, never claimed done */
    CHECK(!strcmp(qs_why_text(QS_BUSY, 0), "Quick save: busy, try again."), "busy (save): %s", qs_why_text(QS_BUSY, 0));
    CHECK(!strcmp(qs_why_text(QS_BUSY, 1), "Quick load: busy, try again."), "busy (load): %s", qs_why_text(QS_BUSY, 1));
    printf("%s the messages\n", fails > f0 ? "FAIL" : "PASS");

    printf("quicksave_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}

/* firstrun_test.c (2026-12-04, w1fix): the first run's checks on fake folders, CPU only.
     gamefind.h (underworld-exhumed\uw1\src\port\sys): gf_find_up finds the GOG UW.EXE (547,248 bytes) beside the
       program, one or two folders up, passes over one of another size and names its size; gf_writable and
       gf_fallback_home: a folder denied writing is found so, and the home goes to %LOCALAPPDATA%\uwr (LOCALAPPDATA
       pointed into the scratch folder here, never the real one).
     src\mapsmake.h: maps_progress_line on laigter-cli's own lines (tools\laigter-cli\uwr_maps.inc), maps_writable.
   Build and run (Windows; SCRATCH a folder of its own, RO a folder in it denied writing with icacls, optional):
     clang -O1 -Isrc -o firstrun_test.exe tests\firstrun_test.c src\base.c
     firstrun_test.exe SCRATCH [RO]
   Exit code: the failures. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../underworld-exhumed/uw1/src/port/sys/gamefind.h"
#include "../src/mapsmake.h"

static int fails;
static void check(const char *what, int ok)
{
    printf("%s %s\n", what, ok ? "PASS" : "FAIL");
    if (!ok) fails++;
}
static void mkdirs(const char *p) { gf_writable(p); }
/* a fake UW.EXE of n bytes (zeros) */
static void fake_exe(const char *dir, long n)
{
    char p[1100];
    FILE *f;
    snprintf(p, sizeof p, "%s/UW.EXE", dir);
    if (!(f = fopen(p, "wb"))) { printf("cannot write %s\n", p); exit(99); }
    if (n > 0) fseek(f, n - 1, SEEK_SET), fputc(0, f);
    fclose(f);
}

int main(int argc, char **argv)
{
    char base[1024], a[1100], b[1100], c[1100], game[1100], said[2048];
    int up = -1;
    (void)maps_make_if_missing;   /* (the run itself needs the program and a window: the coordinator's launch) */
    if (argc < 2) { printf("usage: firstrun_test SCRATCH [RO]\n"); return 99; }
    snprintf(base, sizeof base, "%s", argv[1]);
    {   /* 1: the right size two folders up (GAME\pack\uwr-x\uwr.exe) */
        snprintf(a, sizeof a, "%s/one/GAME", base), snprintf(b, sizeof b, "%s/pack", a), snprintf(c, sizeof c, "%s/uwr-x", b);
        mkdirs(c), fake_exe(a, GF_EXE_SIZE);
        int r = gf_find_up(c, game, sizeof game, &up, said, sizeof said);
        check("two up: found", r == 0 && up == 2 && !strcmp(game, a));
    }
    {   /* 2: a wrong size beside the program, the right one a folder up */
        snprintf(a, sizeof a, "%s/two/GAME", base), snprintf(b, sizeof b, "%s/uwr-x", a);
        mkdirs(b), fake_exe(a, GF_EXE_SIZE), fake_exe(b, 123456);
        int r = gf_find_up(b, game, sizeof game, &up, said, sizeof said);
        check("wrong size beside, right one up: the one up", r == 0 && up == 1 && !strcmp(game, a));
        check("... the wrong one named with its size", strstr(said, "123456 bytes") != NULL);
    }
    {   /* 3: only wrong sizes: none, each size named, each folder named */
        snprintf(a, sizeof a, "%s/three/GAME", base), snprintf(b, sizeof b, "%s/uwr-x", a);
        mkdirs(b), fake_exe(a, 547247), fake_exe(b, 600000);
        int r = gf_find_up(b, game, sizeof game, &up, said, sizeof said);
        check("only wrong sizes: none", r == -1);
        check("... both sizes named", strstr(said, "547247 bytes") && strstr(said, "600000 bytes"));
        check("... the folders looked in named", strstr(said, b) && strstr(said, a));
        printf("%s", said);
    }
    {   /* 4: nothing at all, three levels deep from the scratch folder */
        snprintf(c, sizeof c, "%s/four/x/y/z", base);
        mkdirs(c);
        int r = gf_find_up(c, game, sizeof game, &up, said, sizeof said);
        check("none anywhere: none", r == -1 && !strstr(said, "bytes"));
    }
    {   /* 5: the right size beside */
        snprintf(a, sizeof a, "%s/five", base);
        mkdirs(a), fake_exe(a, GF_EXE_SIZE);
        int r = gf_find_up(a, game, sizeof game, &up, said, sizeof said);
        check("beside: found, 0 up", r == 0 && up == 0 && !strcmp(game, a));
    }
    {   /* the relief maps' progress, from laigter-cli's own lines */
        static const char *const L[] = {
            "uwr maps: reading the game's own pictures from X",
            "uwr maps: walls: normal, occlusion and height maps for 210 textures",
            "uwr maps: walls: 105 of 210 textures",
            "uwr maps: walls: 210 textures' maps made, 0 failed",
            "uwr maps: floors: 26 of 52 textures",
            "made X\\foo.png",
            "uwr maps: sprites/creatures: normal, occlusion and height maps",
            "uwr maps: sprites/creatures: 500 of 1000 pictures",
            "uwr maps: sprites/objects: 100 of 463 pictures",
            "uwr maps: ui/animo: 10 of 20 pictures",
            "uwr maps: all made in X\\laigter, 81.2 s",
        };
        static const int want[] = {0, 0, 6, 12, 18, 18, 62, 68, 77, 93, 100};
        int pct = 0, ok = 1;
        for (int i = 0; i < (int)(sizeof L / sizeof L[0]); i++) {
            pct = maps_progress_line(L[i], pct);
            if (pct != want[i]) printf("  line %d: %d%%, wanted %d%%\n", i, pct, want[i]), ok = 0;
        }
        check("progress from laigter-cli's lines", ok);
        check("progress never goes back", maps_progress_line("uwr maps: walls: 1 of 210 textures", 50) == 50);
    }
    {   /* a folder that can be written */
        snprintf(a, sizeof a, "%s/five", base);
        check("a writable folder: gf_writable", gf_writable(a) == 0);
        check("a writable folder: maps_writable", maps_writable(a) == 1);
    }
    if (argc > 2) {   /* RO: denied writing (icacls), as a package in a protected place */
        char la[1100], env[1200], fb[1100];
        snprintf(a, sizeof a, "%s/uwr/home", argv[2]);
        check("read-only: its home cannot be written", gf_writable(a) != 0);
        check("read-only: no relief maps there", maps_writable(argv[2]) == 0);
        snprintf(la, sizeof la, "%s/localappdata", base);
        mkdirs(la);
        snprintf(env, sizeof env, "LOCALAPPDATA=%s", la);
        putenv(env);
        snprintf(b, sizeof b, "%s/uwr", la);
        check("read-only: the fallback home is LOCALAPPDATA\\uwr", gf_fallback_home(fb, sizeof fb) == 0 && !strcmp(fb, b));
        check("read-only: the fallback home can be written", gf_writable(fb) == 0);
        check("read-only: the maps can go there", maps_writable(fb) == 1);
    }
    printf("%s\n", fails ? "firstrun_test: FAILED" : "firstrun_test: all passed");
    return fails;
}

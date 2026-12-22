/* settings_dup_test.c (2026-12-04, w1fix): port\win32\setfile.h, the settings.txt writers' line put in place. A key
   written twice (or three times) in the file is kept once, at its first place, with the new value; every other line
   stays as it was, in order; a key not there is added at the end; no file: the key alone.
     clang -O1 -o settings_dup_test.exe tests\settings_dup_test.c        (no arguments; scratch in the current folder)
   Exit code: the failures. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "../port/win32/setfile.h"

static int fails;
static void check(const char *what, int ok)
{
    printf("%s %s\n", what, ok ? "PASS" : "FAIL");
    if (!ok) fails++;
}
/* text written to a temp file and given to setfile_put, its result in out */
static size_t put(const char *text, const char *key, const char *value, char *out, size_t cap, int *cut)
{
    FILE *f = NULL;
    size_t n;
    if (text) {
        f = tmpfile();
        if (!f) { printf("no temp file\n"); exit(99); }
        fputs(text, f);
        rewind(f);
    }
    n = setfile_put(f, out, cap, key, value, cut);
    if (f) fclose(f);
    out[n] = 0;
    return n;
}

static const char *whole(const char *p, char *out, size_t cap)
{
    FILE *f = fopen(p, "r");
    size_t n = f ? fread(out, 1, cap - 1, f) : 0;
    if (f) fclose(f);
    out[n] = 0;
    return out;
}
static int there(const char *p)
{
    FILE *f = fopen(p, "r");
    if (f) fclose(f);
    return f != NULL;
}

int main(void)
{
    static char out[64 * 1024];
    int cut;
    put("vsync 1\nfx_hrtf 0\ngamma 1.2\nfx_hrtf 1\nfov 85\nfx_hrtf 2\n", "fx_hrtf", "1", out, sizeof out, &cut);
    check("three copies kept once, at the first place", !strcmp(out, "vsync 1\nfx_hrtf 1\ngamma 1.2\nfov 85\n"));
    put("fx_hrtf\t0\nfx_hrtf 1\n", "fx_hrtf", "0", out, sizeof out, &cut);
    check("a tab after the key counts as the key", !strcmp(out, "fx_hrtf 0\n"));
    put("fx_hrtf_more 3\nfx_hrtf 0\n# fx_hrtf 5\n", "fx_hrtf", "2", out, sizeof out, &cut);
    check("a longer key and a comment are other lines", !strcmp(out, "fx_hrtf_more 3\nfx_hrtf 2\n# fx_hrtf 5\n"));
    put("vsync 1\n", "fov", "90", out, sizeof out, &cut);
    check("a new key added at the end", !strcmp(out, "vsync 1\nfov 90\n"));
    put(NULL, "fov", "90", out, sizeof out, &cut);
    check("no file: the key alone", !strcmp(out, "fov 90\n") && !cut);
    {   /* the last reader's way (the last line wins) gives the new value after the write */
        char k[64], v[64], last[64] = "";
        put("a 1\nkey 7\nb 2\nkey 8\n", "key", "9", out, sizeof out, &cut);
        for (char *l = strtok(out, "\n"); l; l = strtok(NULL, "\n"))
            if (sscanf(l, "%63s %63s", k, v) == 2 && !strcmp(k, "key")) strcpy(last, v);
        check("the last line with the key holds the new value", !strcmp(last, "9"));
    }
    {   /* a file too long: cut at a whole line, said */
        static char big[200 * 1024];
        size_t n = 0;
        while (n < sizeof big - 64) n += (size_t)sprintf(big + n, "filler_%06zu 1\n", n);
        put(big, "fov", "90", out, 8 * 1024, &cut);
        size_t l = strlen(out);
        check("a file too long: cut, still ends with the key's line", cut && l < 8 * 1024 && l >= 7 && !strcmp(out + l - 7, "fov 90\n"));
    }
    /* (2026-12-22) setfile_save: the file itself, in the current folder */
    {
        const char *p = "settings_dup_test.txt", *tmp = "settings_dup_test.txt.tmp", *bad;
        FILE *h;
        remove(p), remove(tmp);
        bad = setfile_save(p, "fov", "90", &cut);
        check("save: no file yet, made with the key", !bad && !strcmp(whole(p, out, sizeof out), "fov 90\n"));
        bad = setfile_save(p, "vsync", "1", &cut);
        check("save: a second key beside the first", !bad && !strcmp(whole(p, out, sizeof out), "fov 90\nvsync 1\n"));
        check("save: no .tmp left", !there(tmp));
        h = fopen(p, "r");   /* (open elsewhere: Windows refuses to replace it, so it is written in place) */
        bad = setfile_save(p, "fov", "100", &cut);
        if (h) fclose(h);
        check("save: a file open elsewhere is still written", !bad && !strcmp(whole(p, out, sizeof out), "fov 100\nvsync 1\n") && !there(tmp));
#ifdef _WIN32
        {   /* locked against reading: left as it is (before, it was written again with the one key) */
            HANDLE l = CreateFileA(p, GENERIC_READ, FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
            bad = setfile_save(p, "gamma", "2", &cut);
            CloseHandle(l);
            check("save: an unreadable file is refused", l != INVALID_HANDLE_VALUE && bad && !strcmp(bad, "read"));
            check("save: ... and keeps every setting", !strcmp(whole(p, out, sizeof out), "fov 100\nvsync 1\n") && !there(tmp));
        }
        {   /* read-only: not kept, said, and whole */
            SetFileAttributesA(p, FILE_ATTRIBUTE_READONLY);
            bad = setfile_save(p, "gamma", "2", &cut);
            SetFileAttributesA(p, FILE_ATTRIBUTE_NORMAL);
            check("save: a read-only file is refused and keeps every setting", bad && !strcmp(whole(p, out, sizeof out), "fov 100\nvsync 1\n"));
        }
#endif
        remove(p), remove(tmp);
    }
    printf("%s\n", fails ? "settings_dup_test: FAILED" : "settings_dup_test: all passed");
    return fails;
}

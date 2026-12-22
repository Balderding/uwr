/* setfile.h: one "key value" line of a settings.txt put in place (2026-12-04, w1fix). Shared by the two writers,
 * src\uwview.c settings_save (the renderer's rows) and port\win32\uwfront.c fx_setting_save (the sound dials), so that
 * both keep the file the same way.
 *
 * The readers take the LAST line with a key (uwview.c read_settings, uwaudio.c setting_get). The writers used to
 * replace the FIRST one only: a file with a key twice (an old copy, a hand edit) then kept the old value after every
 * change, as the later line won at the next read. Now the first line with the key gets the new value and any later
 * line with the same key is dropped, so the file holds the key once. */
#pragma once
#include <errno.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
/* (declared here as windows.h does: uwfront.c is built without it) */
__declspec(dllimport) int __stdcall MoveFileExA(const char *from, const char *to, unsigned long flags);
#endif

/* the file f (NULL: none yet) read line by line into out (cap bytes) with key's line as "key value": the first one
   replaced, later ones dropped, added at the end when there was none. Returns the bytes in out; *cut 1 when the
   file was too long and its rest was dropped (out then ends at a whole line, the key's line still in it) */
static size_t setfile_put(FILE *f, char *out, size_t cap, const char *key, const char *value, int *cut)
{
    char line[512];
    size_t n = 0, kl = strlen(key);
    int done = 0;
    if (cut) *cut = 0;
    if (cap < 600) return 0;
    if (f) {
        while (fgets(line, sizeof line, f)) {
            if (!strncmp(line, key, kl) && (line[kl] == ' ' || line[kl] == '\t')) {
                if (!done) n += (size_t)snprintf(out + n, cap - n, "%s %s\n", key, value), done = 1;
                continue;   /* (a later copy of the key: dropped) */
            }
            n += (size_t)snprintf(out + n, cap - n, "%s", line);
            if (n >= cap - 600) {
                if (cut) *cut = 1;
                break;
            }
        }
    }
    if (!done) n += (size_t)snprintf(out + n, cap - n, "%s %s\n", key, value);
    return n;
}

/* the n bytes at text written to path; 0 when any of it fails (errno says why) */
static int setfile_out(const char *path, const char *text, size_t n)
{
    FILE *f = fopen(path, "w");
    int ok, e;
    if (!f) return 0;
    errno = 0;
    ok = fwrite(text, 1, n, f) == n, e = errno;
    if (fclose(f) != 0 && ok) ok = 0, e = errno;
    errno = e;
    return ok;
}

/* (2026-12-22) key's line of the settings file at path set to value, and nothing else of the file ever lost:
     - a file that is there but cannot be read (locked, no leave, a read error half way) is left as it is. Before, it
       was written again with this one key, and every other setting was gone;
     - the new text goes to path.tmp first and takes the file's place in one step, so a crash or a full disk in the
       middle leaves the old file whole. Only where the replacing is refused (another program or thread has the file
       open) is the file written in place, as before, path.tmp holding the whole text until that is done.
   NULL when kept (*cut as setfile_put's), else what could not be done, for the caller's log line; errno says why */
static const char *setfile_save(const char *path, const char *key, const char *value, int *cut)
{
    static char out[64 * 1024];
    char tmp[1200];
    size_t n;
    int bad, e, ok;
    FILE *f = fopen(path, "r");
    if (cut) *cut = 0;
    if (!f && errno != ENOENT) return "read";
    errno = 0;
    n = setfile_put(f, out, sizeof out, key, value, cut);
    if (f) {
        bad = ferror(f), e = errno;
        fclose(f);
        if (bad) return errno = e, "read";
    }
    if ((size_t)snprintf(tmp, sizeof tmp, "%s.tmp", path) >= sizeof tmp) return errno = ENAMETOOLONG, "name a copy of";
    if (!setfile_out(tmp, out, n)) {
        e = errno, remove(tmp), errno = e;
        return "write a copy of";
    }
#ifdef _WIN32
    ok = MoveFileExA(tmp, path, 1 | 8);   /* MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH */
#else
    ok = rename(tmp, path) == 0;
#endif
    if (ok) return NULL;
    if (setfile_out(path, out, n)) return remove(tmp), NULL;
    return "write";   /* (path.tmp left: the file may be half written, the copy is whole) */
}

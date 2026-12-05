/* setfile.h: one "key value" line of a settings.txt put in place (2026-12-04, w1fix). Shared by the two writers,
 * src\uwview.c settings_save (the renderer's rows) and port\win32\uwfront.c fx_setting_save (the sound dials), so that
 * both keep the file the same way.
 *
 * The readers take the LAST line with a key (uwview.c read_settings, uwaudio.c setting_get). The writers used to
 * replace the FIRST one only: a file with a key twice (an old copy, a hand edit) then kept the old value after every
 * change, as the later line won at the next read. Now the first line with the key gets the new value and any later
 * line with the same key is dropped, so the file holds the key once. */
#pragma once
#include <stdio.h>
#include <string.h>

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

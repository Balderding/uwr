/* mapsmake.h: the relief maps (normal, occlusion, height: data\laigter) made on the player's own machine, once, on
 * the first run (the user, 2026-11-16: the public package carries none of them, as nothing in it may come from the
 * game's art). Included by uwview.c only.
 *
 * The maps are made by a program of its own, <root>\laigter\laigter-cli (tools\laigter-cli: a port of Laigter,
 * GPL v3, never linked into the game), from the player's own game files with the settings beside it
 * (<root>\laigter\*.preset): `laigter-cli --uwr-game GAME DATA`. They come out the same, pixel for pixel, as the
 * ones we made ourselves (work\announce\cmp_pixels.py).
 *
 * Nothing is done when the maps are there (data\laigter\made.txt, the program's last file), when a folder of maps
 * without that file is there (ours from before, or someone's own: left alone), or when the program is not in the
 * folder (the game then runs with the engine's own flat lighting, as it does with no maps).
 *
 * (2026-12-04, w1fix) Two first-run fixes:
 *  - our data folder that cannot be written (a package unpacked into Program Files, a read-only folder): on Windows
 *    the maps are made in %LOCALAPPDATA%\uwr\laigter instead, said in a message box (not in a hidden check's run),
 *    and the readers look there (base.c maps_dir); elsewhere the same text is printed and no maps are made.
 *  - the wait (up to some minutes, the window blank) shows its progress in the window's title, "First start:
 *    making relief maps (once)... N%", from the running count laigter-cli prints (Windows). settings.txt
 *    first_start_progress 0 (the Esc menu's First-start progress Off): the blank wait as before. */
#pragma once
#include "base.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

/* laigter-cli --uwr-game's stages, in the order it makes them (tools\laigter-cli\uwr_maps.inc uwr_run) */
static const char *const MAPS_STAGES[8] = {"walls", "floors", "sprites/doors", "sprites/flat_objects",
                                           "sprites/wall_objects", "sprites/creatures", "sprites/objects", "ui/animo"};
/* one line laigter-cli printed: the whole's percentage after it (never less than pct, the one before). Its lines:
   "uwr maps: STAGE: normal, ..." (a stage starts), "uwr maps: STAGE: D of N textures|pictures" (its running count),
   "uwr maps: STAGE: N textures' maps made, ..." (walls and floors done), "uwr maps: all made in ..." (the end).
   Each stage counts the same, an eighth */
static int maps_progress_line(const char *line, int pct)
{
    const char *s = strstr(line, "uwr maps: ");
    int p = -1;
    if (!s) return pct;
    s += 10;
    if (!strncmp(s, "all made", 8)) p = 100;
    for (int i = 0; i < 8 && p < 0; i++) {
        size_t l = strlen(MAPS_STAGES[i]);
        unsigned long d, n;
        if (strncmp(s, MAPS_STAGES[i], l) || s[l] != ':') continue;
        if (sscanf(s + l + 1, " %lu of %lu", &d, &n) == 2 && n && d <= n) p = (int)((i * 100ul + d * 100ul / n) / 8);
        else if (strstr(s + l + 1, "maps made")) p = (i + 1) * 100 / 8;
        else p = i * 100 / 8;
    }
    return p > pct ? p : pct;
}
/* dir\laigter made (dir too) and a file written there and taken away: 1 the maps can be made there */
static int maps_writable(const char *dir)
{
    char p[1100];
    FILE *f;
    int ok;
#ifdef _WIN32
    CreateDirectoryA(dir, NULL);
    snprintf(p, sizeof p, "%s\\laigter", dir);
    CreateDirectoryA(p, NULL);
    snprintf(p, sizeof p, "%s\\laigter\\.uwr-write-check", dir);
#else
    snprintf(p, sizeof p, "%s/laigter", dir);
    for (size_t i = 0; p[i]; i++) if (p[i] == '\\') p[i] = '/';
    mkdir(p, 0755);
    size_t l = strlen(p);
    snprintf(p + l, sizeof p - l, "/.uwr-write-check");
#endif
    if (!(f = fopen(p, "wb"))) return 0;
    ok = fputs("uwr\n", f) >= 0;
    ok &= fclose(f) == 0;
    remove(p);
    return ok;
}
/* the text said when our data folder cannot be written (alt: where the maps go instead, NULL none) */
static void maps_unwritable_text(char *out, size_t n, const char *data, const char *alt)
{
#ifdef _WIN32
    const char *sep = "\\";
#else
    const char *sep = "/";
#endif
    int l = snprintf(out, n, "uwr makes its relief maps (the walls' and pictures' depth) once, on the first start, in\n%s%slaigter\n\n"
                             "That folder cannot be written: it may be read-only, or in a protected place such as Program Files.",
                     data, sep);
    if (l < 0 || (size_t)l >= n) return;
    if (alt) snprintf(out + l, n - (size_t)l, "\n\nThey are made in\n%s\\laigter\ninstead. To keep everything in one place, move uwr's folder "
                                              "somewhere you can write (Documents, or another drive).", alt);
    else snprintf(out + l, n - (size_t)l, "\n\nThe game runs without them (flat lighting). Move uwr's folder somewhere you can write "
                                          "and start it again to have them.");
}

/* hwnd: the window whose title shows the progress (NULL none); progress 0: the blank wait, as before */
static void maps_make_if_missing(const char *root_dir, const char *data, const char *game, void *hwnd, int progress)
{
    char p[1024], tool[1024];
    static int tried;   /* (asked at the renderer's start and again at the first level: one run a start) */
    time_t t0 = time(NULL);
    if (tried || !root_dir[0] || !data[0] || !game[0]) return;
    snprintf(p, sizeof p, "%s\\laigter\\made.txt", data);
    if (file_exists(p)) return;
    snprintf(p, sizeof p, "%s\\laigter\\walls\\000_n.png", data);
    if (file_exists(p)) return;
#ifdef _WIN32
    char alt[1024] = "", said[2048];
    const char *out = data, *la = getenv("LOCALAPPDATA");
    if (la && *la) snprintf(alt, sizeof alt, "%s\\uwr", la);
    if (alt[0]) {   /* made there on an earlier start (our data folder could not be written then) */
        snprintf(p, sizeof p, "%s\\laigter\\made.txt", alt);
        if (file_exists(p)) {
            maps_dir_set(alt);
            fprintf(stderr, "uwview: the relief maps are read from %s\\laigter (our data folder could not be written)\n", alt);
            return;
        }
    }
    snprintf(tool, sizeof tool, "%s\\laigter\\laigter-cli.exe", root_dir);
    if (GetFileAttributesA(tool) == INVALID_FILE_ATTRIBUTES) return;
    tried = 1;
    if (!maps_writable(data)) {
        const char *off = getenv("UWPORT_OFFSCREEN");
        int can = alt[0] && maps_writable(alt);
        maps_unwritable_text(said, sizeof said, data, can ? alt : NULL);
        fprintf(stderr, "uwview: %s\n", said);
        if (!(off && *off && *off != '0'))   /* (a hidden check's run: no box, it would take the focus) */
            MessageBoxA((HWND)hwnd, said, can ? "uwr: relief maps made elsewhere" : "uwr: no relief maps", MB_OK | MB_ICONINFORMATION);
        if (!can) return;
        out = alt;
    }
    char cmd[4096];
    STARTUPINFOA si = {sizeof si};
    PROCESS_INFORMATION pi;
    BOOL inherit = FALSE;
    HANDLE rd = NULL, wr = NULL;   /* (progress: the program's output through a pipe, read here) */
    snprintf(cmd, sizeof cmd, "\"%s\" --uwr-game \"%s\" \"%s\"", tool, game, out);
    fprintf(stderr, "uwview: first run: making the relief maps from the game's own pictures (%s). This is done once: some seconds on a fast computer, a minute or two on a slow one.\n", tool);
    fflush(stderr);
    if (progress && hwnd) {
        SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
        if (CreatePipe(&rd, &wr, &sa, 0) && SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0))
            si.dwFlags |= STARTF_USESTDHANDLES, si.hStdOutput = wr, si.hStdError = wr, inherit = TRUE;
        else {
            if (rd) CloseHandle(rd);
            if (wr) CloseHandle(wr);
            rd = wr = NULL;
        }
    }
    if (!rd) {   /* what the program says (a line a stage, a running count) goes into our own log, as it happens */
        HANDLE e = (HANDLE)_get_osfhandle(_fileno(stderr));
        if (e && e != INVALID_HANDLE_VALUE && SetHandleInformation(e, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT))
            si.dwFlags |= STARTF_USESTDHANDLES, si.hStdOutput = e, si.hStdError = e, inherit = TRUE;
    }
    if (!CreateProcessA(tool, cmd, NULL, NULL, inherit, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        fprintf(stderr, "uwview: the relief maps were not made: laigter-cli did not start (error %lu)\n", GetLastError());
        if (rd) CloseHandle(rd), CloseHandle(wr);
        return;
    }
    DWORD code = 1;
    if (rd) {   /* the progress in the window's title, the program's lines on into our log */
        char title0[256] = "", line[512], buf[4096], t[96];
        size_t ll = 0;
        int pct = 0, shown = -1;
        ULONGLONG start = GetTickCount64();
        CloseHandle(wr);   /* (ours: the pipe ends when the program's copy closes) */
        GetWindowTextA((HWND)hwnd, title0, sizeof title0);
        for (;;) {
            int ended = WaitForSingleObject(pi.hProcess, 50) == WAIT_OBJECT_0;
            DWORD avail = 0, got = 0;
            while (PeekNamedPipe(rd, NULL, 0, NULL, &avail, NULL) && avail) {
                if (!ReadFile(rd, buf, avail < sizeof buf ? avail : (DWORD)sizeof buf, &got, NULL) || !got) break;
                fwrite(buf, 1, got, stderr);
                for (DWORD i = 0; i < got; i++)
                    if (buf[i] == '\n' || ll + 1 >= sizeof line) line[ll] = 0, pct = maps_progress_line(line, pct), ll = 0;
                    else if (buf[i] != '\r') line[ll++] = buf[i];
            }
            fflush(stderr);
            if (pct != shown) {
                snprintf(t, sizeof t, "First start: making relief maps (once)... %d%%", pct);
                SetWindowTextA((HWND)hwnd, t), shown = pct;
            }
            {   /* (the window's queue looked at, nothing taken from it: Windows keeps it as responding, its title
                   seen, rather than a "not responding" copy over it. (2026-12-04, review: this call does run messages
                   SENT to the window from elsewhere, never posted ones (keys, the mouse, WM_INPUT, WM_CLOSE stay
                   queued). Those reach plat_win32.c's wnd_proc: focus (uwf_focus: input flags, keys let go, the
                   pointer's clip), size (the clip), paint (Begin/EndPaint), the cursor; none of them calls the
                   renderer, whose state they could find half made. SetWindowTextA here enters wnd_proc the same way
                   already. So no guard is needed; one would be, should wnd_proc ever call into uwview)) */
                MSG m;
                PeekMessageA(&m, NULL, 0, 0, PM_NOREMOVE);
            }
            if (ended) break;
            if (GetTickCount64() - start > 10 * 60 * 1000) {
                TerminateProcess(pi.hProcess, 1);
                WaitForSingleObject(pi.hProcess, 5000);
                break;
            }
        }
        CloseHandle(rd);
        SetWindowTextA((HWND)hwnd, title0);
    } else if (WaitForSingleObject(pi.hProcess, 10 * 60 * 1000) != WAIT_OBJECT_0) TerminateProcess(pi.hProcess, 1);
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread), CloseHandle(pi.hProcess);
    if (!code && out != data) maps_dir_set(out);
    fprintf(stderr, "uwview: the relief maps: %s, %ld s\n", code ? "NOT made (laigter-cli failed)" : "made", (long)(time(NULL) - t0));
#else
    char g[1024], d[1024], said[2048];
    size_t i;
    (void)hwnd, (void)progress, (void)maps_progress_line;   /* (the title's progress: Windows only) */
    snprintf(tool, sizeof tool, "%s/laigter/laigter-cli", root_dir);
    for (i = 0; tool[i]; i++) if (tool[i] == '\\') tool[i] = '/';
    for (i = 0; game[i] && i + 1 < sizeof g; i++) g[i] = game[i] == '\\' ? '/' : game[i];
    g[i] = 0;
    for (i = 0; data[i] && i + 1 < sizeof d; i++) d[i] = data[i] == '\\' ? '/' : data[i];
    d[i] = 0;
    struct stat st;
    if (stat(tool, &st)) return;
    chmod(tool, st.st_mode | 0111);   /* (a zip does not keep the run permission) */
    tried = 1;
    if (!maps_writable(d)) {   /* (no other folder here: said, and the game runs with flat lighting) */
        maps_unwritable_text(said, sizeof said, d, NULL);
        fprintf(stderr, "uwview: %s\n", said);
        return;
    }
    fprintf(stderr, "uwview: first run: making the relief maps from the game's own pictures (%s). This is done once: some seconds on a fast computer, a minute or two on a slow one.\n", tool);
    fflush(stderr);
    pid_t pid = fork();
    if (pid < 0) {
        fprintf(stderr, "uwview: the relief maps were not made: laigter-cli did not start\n");
        return;
    }
    if (!pid) {
        dup2(2, 1);   /* what the program says goes where our own lines go */
        execl(tool, tool, "--uwr-game", g, d, (char *)NULL);
        _exit(127);
    }
    int status = 1;
    waitpid(pid, &status, 0);
    fprintf(stderr, "uwview: the relief maps: %s, %ld s\n", WIFEXITED(status) && !WEXITSTATUS(status) ? "made" : "NOT made (laigter-cli failed)", (long)(time(NULL) - t0));
#endif
}

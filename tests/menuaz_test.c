/* menuaz_test (2026-12-04, the Esc menu's A-Z order: work\PLAN-menuaz.md marks (b) and (c)): port\win32\menuaz.h,
   the very order and find code uwfront.c's az_rows_build runs, on made-up rows and on the menu's real labels.
   CPU only. The real labels come from tests\menuaz_tabs_check.py --labels FILE ("label<TAB>tab" a line).
   Prints "menuaz_test: N passed, M failed"; the exit code is M.

       python -I tests\menuaz_tabs_check.py --labels <scratch>\labels.txt
       clang -std=c11 -Wall -Wextra -O1 -Iport\win32 tests\menuaz_test.c -o <scratch>\menuaz_test.exe
       <scratch>\menuaz_test.exe <scratch>\labels.txt */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "menuaz.h"

static int passed, failed;
static void check(int ok, const char *what)
{
    if (ok) passed++;
    else failed++, printf("FAIL  %s\n", what);
}

/* the find, worked out another way: both lowered whole, then strstr (the label up to its \x1f) */
static int naive_has(const char *label, const char *find)
{
    char a[256], b[64];
    int i = 0;
    for (; label[i] && label[i] != '\x1f' && i < 255; i++) a[i] = (char)(label[i] >= 'A' && label[i] <= 'Z' ? label[i] + 32 : label[i]);
    a[i] = 0;
    for (i = 0; find[i] && i < 63; i++) b[i] = (char)(find[i] >= 'A' && find[i] <= 'Z' ? find[i] + 32 : find[i]);
    b[i] = 0;
    return strstr(a, b) != NULL;
}

/* out (k rows of n) is: each kept row once, exactly the rows naive_has keeps, in order, ties in the order given */
static void check_list(const char *const *lab, int n, const char *find, const int *out, int k, const char *what)
{
    char m[200];
    static int seen[UWAZ_MAX];
    int want = 0, once = 1, sorted = 1, all_hold = 1;
    memset(seen, 0, sizeof seen);
    for (int i = 0; i < n; i++) want += naive_has(lab[i], find);
    for (int j = 0; j < k; j++) {
        if (out[j] < 0 || out[j] >= n || seen[out[j]]++) once = 0;
        else if (!naive_has(lab[out[j]], find)) all_hold = 0;
        if (j && (uwaz_cmp(lab[out[j - 1]], lab[out[j]]) > 0 || (uwaz_cmp(lab[out[j - 1]], lab[out[j]]) == 0 && out[j - 1] > out[j]))) sorted = 0;
    }
    snprintf(m, sizeof m, "%s: \"%s\" keeps %d rows (by another count %d)", what, find, k, want), check(k == want, m);
    snprintf(m, sizeof m, "%s: \"%s\" each row once", what, find), check(once, m);
    snprintf(m, sizeof m, "%s: \"%s\" every row kept holds it", what, find), check(all_hold, m);
    snprintf(m, sizeof m, "%s: \"%s\" in A-Z order, ties as given", what, find), check(sorted, m);
}
static int find_label(const char *const *lab, const int *out, int k, const char *l)
{
    for (int j = 0; j < k; j++) if (!uwaz_cmp(lab[out[j]], l)) return j;
    return -1;
}

int main(int argc, char **argv)
{
    int out[UWAZ_MAX], k;
    /* made-up rows: case, ties, digits, the tag ignored */
    {
        static const char *const L[] = {"beta", "Alpha", "alpha\x1f[Sound]", "Beta", "Echo detail", "echo", "Zed", "10 things", "alp"};
        k = uwaz_order(L, 9, "", out);
        static const int WANT[] = {7, 8, 1, 2, 0, 3, 5, 4, 6};   /* 10 things, alp, Alpha, alpha, beta, Beta, echo, Echo detail, Zed */
        check(k == 9 && !memcmp(out, WANT, sizeof WANT), "made-up rows: A-Z, case ignored, ties in the order given");
        check_list(L, 9, "", out, k, "made-up");
        k = uwaz_order(L, 9, "ECH", out);
        check(k == 2 && out[0] == 5 && out[1] == 4, "made-up: ECH keeps echo, Echo detail");
        k = uwaz_order(L, 9, "sound", out);
        check(k == 0, "made-up: the tag is not searched (sound)");
        k = uwaz_order(L, 9, "o d", out);
        check(k == 1 && out[0] == 4, "made-up: a space in the find (o d: Echo detail)");
        check(uwaz_cmp("abc\x1f[x]", "ABC") == 0 && uwaz_cmp("ab", "abc") < 0 && uwaz_cmp("b", "A") > 0, "made-up: uwaz_cmp");
    }
    /* the keys of the find */
    check(uwaz_key_char(0x12) == 'e' && uwaz_key_char(0x2E) == 'c' && uwaz_key_char(0x23) == 'h' && uwaz_key_char(0x10) == 'q' &&
          uwaz_key_char(0x32) == 'm' && uwaz_key_char(0x26) == 'l' && uwaz_key_char(0x02) == '1' && uwaz_key_char(0x0B) == '0',
          "keys: letters and digits");
    check(!uwaz_key_char(0x01) && !uwaz_key_char(0x0E) && !uwaz_key_char(0x1C) && !uwaz_key_char(0x39) && !uwaz_key_char(0x0F) &&
          !uwaz_key_char(0x148) && !uwaz_key_char(0x1D) && !uwaz_key_char(0x2A), "keys: Esc, Backspace, Enter, Space, Tab, arrows, Ctrl, Shift are not typed");
    /* the menu's real rows (every row of MENU_ROWS but the headings and the three pages), plain and tagged */
    if (argc > 1) {
        static char buf[UWAZ_MAX][256], tagged[UWAZ_MAX][300];
        static const char *lab[UWAZ_MAX], *tl[UWAZ_MAX];
        int n = 0;
        FILE *f = fopen(argv[1], "r");
        check(f != NULL, "the labels file opens");
        while (f && n < UWAZ_MAX && fgets(buf[n], sizeof buf[n], f)) {
            char *t = strchr(buf[n], '\t'), *e = strchr(buf[n], '\n');
            if (e) *e = 0;
            if (!t) continue;
            *t = 0;
            snprintf(tagged[n], sizeof tagged[n], "%s\x1f[%s]", buf[n], t + 1);
            lab[n] = buf[n], tl[n] = tagged[n], n++;
        }
        if (f) fclose(f);
        printf("real rows: %d\n", n);
        check(n > 200, "the real rows read (over 200)");
        static const char *const FINDS[] = {"", "ech", "ECHO", "dlss 5", "zzz", "5", "map square", "fix:", "door"};
        for (int i = 0; i < (int)(sizeof FINDS / sizeof FINDS[0]); i++) {
            k = uwaz_order(lab, n, FINDS[i], out);
            check_list(lab, n, FINDS[i], out, k, "real");
            int k2, out2[UWAZ_MAX];
            k2 = uwaz_order(tl, n, FINDS[i], out2);
            check(k2 == k && !memcmp(out, out2, sizeof(int) * (size_t)k), "real: the tagged labels give the same list");
            if (!FINDS[i][0]) check(k == n, "real: nothing typed keeps every row");
        }
        k = uwaz_order(lab, n, "ech", out);
        check(find_label(lab, out, k, "Echo detail") >= 0, "real: \"ech\" finds Echo detail");
        k = uwaz_order(lab, n, "zzz", out);
        check(k == 0, "real: \"zzz\" finds nothing");
        k = uwaz_order(lab, n, "dlss 5", out);
        check(find_label(lab, out, k, "DLSS 5") >= 0 && find_label(lab, out, k, "DLSS 5 style") >= 0 &&
              find_label(lab, out, k, "DLSS 5") < find_label(lab, out, k, "DLSS 5 style") && find_label(lab, out, k, "DLSS mode") < 0,
              "real: \"dlss 5\" finds DLSS 5 before DLSS 5 style, not DLSS mode");
        k = uwaz_order(lab, n, "", out);
        check(find_label(lab, out, k, "Menu order") >= 0, "real: Menu order is in the list");
        printf("real, A-Z, the first five: %s | %s | %s | %s | %s\n", lab[out[0]], lab[out[1]], lab[out[2]], lab[out[3]], lab[out[4]]);
    }
    printf("menuaz_test: %d passed, %d failed\n", passed, failed);
    return failed;
}

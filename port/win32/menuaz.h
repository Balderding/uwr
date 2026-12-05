/* menuaz.h: the Esc menu's A-Z order and its find (2026-12-04: the row Menu order, A-Z). Plain C, no game state, so
   that tests\menuaz_test.c runs the very code uwfront.c runs: which rows a find text keeps (uwaz_has) and their order
   (uwaz_order). A label is compared up to a \x1f, the mark before its group tag (menu_draw.c draws the tag quieter). */
#ifndef MENUAZ_H
#define MENUAZ_H

#define UWAZ_MAX 512   /* (uwfront.c's MENU_MAX) */

static inline int uwaz_low(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
/* two labels compared without case, each up to its \x1f: <0, 0, >0 */
static inline int uwaz_cmp(const char *a, const char *b)
{
    for (;; a++, b++) {
        int x = *a == '\x1f' ? 0 : uwaz_low((unsigned char)*a), y = *b == '\x1f' ? 0 : uwaz_low((unsigned char)*b);
        if (x != y || !x) return x - y;
    }
}
/* 1 when the label (up to its \x1f) holds find, without case; an empty find is in every label */
static inline int uwaz_has(const char *label, const char *find)
{
    if (!find || !*find) return 1;
    for (const char *s = label; *s && *s != '\x1f'; s++) {
        int k = 0;
        while (find[k] && s[k] && s[k] != '\x1f' && uwaz_low((unsigned char)s[k]) == uwaz_low((unsigned char)find[k])) k++;
        if (!find[k]) return 1;
    }
    return 0;
}
/* the rows 0..n-1 that hold find (uwaz_has) into out, in A-Z order of their labels; rows with the same label stay in
   the order given (the tabs' order: a stable merge sort). The count kept. n is at most UWAZ_MAX. */
static inline int uwaz_order(const char *const *labels, int n, const char *find, int *out)
{
    int tmp[UWAZ_MAX], k = 0;
    if (n > UWAZ_MAX) n = UWAZ_MAX;
    for (int i = 0; i < n; i++) if (uwaz_has(labels[i], find)) out[k++] = i;
    for (int w = 1; w < k; w *= 2) {   /* bottom-up: runs of w merged into runs of 2w */
        for (int lo = 0; lo < k; lo += 2 * w) {
            int mid = lo + w < k ? lo + w : k, hi = lo + 2 * w < k ? lo + 2 * w : k, a = lo, b = mid, t = lo;
            while (a < mid && b < hi) tmp[t++] = uwaz_cmp(labels[out[b]], labels[out[a]]) < 0 ? out[b++] : out[a++];
            while (a < mid) tmp[t++] = out[a++];
            while (b < hi) tmp[t++] = out[b++];
        }
        for (int i = 0; i < k; i++) out[i] = tmp[i];
    }
    return k;
}
/* a set-1 scan code's character for the find (letters as lower case, the digits of the main row), 0 none */
static inline int uwaz_key_char(int c)
{
    static const char ROW1[] = "qwertyuiop", ROW2[] = "asdfghjkl", ROW3[] = "zxcvbnm", DIG[] = "1234567890";
    if (c >= 0x10 && c <= 0x19) return ROW1[c - 0x10];
    if (c >= 0x1E && c <= 0x26) return ROW2[c - 0x1E];
    if (c >= 0x2C && c <= 0x32) return ROW3[c - 0x2C];
    if (c >= 0x02 && c <= 0x0B) return DIG[c - 0x02];
    return 0;
}
#endif

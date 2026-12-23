/* itemhd.h: which pictures the 128px item style takes (level.c's world, ui.c's pack) */
#pragma once
/* how many times the original's size (ow x oh) a 128px style picture (w x h) is: 2 to 8, the same both ways (a 16 x 16
 * original's 128 x 128 is 8; the rubble's 38 x 16 at 3 is 114 x 48); 0 when it is not, and the picture is not used */
static inline int item_hd_div(int w, int h, int ow, int oh) {
    int k = ow > 0 ? w / ow : 0;
    return k >= 2 && k <= 8 && w == ow * k && h == oh * k ? k : 0;
}

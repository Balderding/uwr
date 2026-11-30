/* uwnear.h: the sound close to you and at your feet (2026-11-29, work\steps\RESEARCH-distance.md and
   RESEARCH-binaural.md). Six parts, each with its own Esc row (docs\ESC_MENU.md):
     A  Distance fall "Real": the level by distance (uwnear_fall, for uwaudio.c event_distance)
     B  the default head (uwaudio.c tune_read / uwfront.c: KEMAR's .sofa; nothing here)
     C  Close sounds louder: the sound itself (not its echoes) louder inside one tile, eased per block
     D  Close-by effect: the near field under 1 m (Resonance Audio's model), added after the binaural effect
     E  Head for your feet: the player's own steps through the KEMAR head whatever head is chosen
     F  Feet sound lower: a -4 dB high shelf from 3 kHz on the player's own steps, before the binaural effect
   uwsteam.c calls the Steam Audio side (uwnear_start .. uwnear_close) from its block(); uwaudio.c gives the settings.
   The DSP has no Steam Audio in it: work\steps\sound\nearcheck.c runs it on test signals. */
#ifndef UWNEAR_H
#define UWNEAR_H

/* the settings (uwaudio.c tune_read). close_on: C; nf_level 0 (off) to 9: D's dial (Resonance's gain x 9);
   feet_head: E; feet_lower: F */
void uwnear_set(int close_on, int nf_level, int feet_head, int feet_lower);
/* E's head: the .sofa file for the player's own steps ("" none: the chosen head), taken at the next uwnear_start */
void uwnear_feet_path(const char *sofa_path);

/* A: the amplitude by distance d (tiles) for the hearing range R (tiles): 1 within a tile, d^-0.75 (-4.5 dB a
   doubling) from there, times a raised-cosine fade from 0.75 R to nothing at R */
float uwnear_fall(float d, float range);

/* Steam Audio's side (uwsteam.c): uwnear_start at the end of uwst_init (dll: phonon's module, ctx: its IPLContext,
   main_head: the chosen head's .sofa, "" for Steam Audio's own, main_hrtf its IPLHRTF), uwnear_stop before the context
   goes. uwnear_head: the IPLHRTF a voice is to be heard through (feet: one of the player's own steps). */
void uwnear_start(void *dll, void *ctx, int rate, int frame, const char *main_head, void *main_hrtf);
void uwnear_stop(void);
void *uwnear_head(void *main_hrtf, int feet);
/* the sound itself of voice v, mono, n frames (after the direct effect, before the binaural one): C (not rel: the
   player's own sounds) and F (feet, headphones). dist: tiles to where it is heard. Keeps a copy for D. */
void uwnear_dry(int v, int fresh, int hrtf, int rel, int feet, float dist, float tile_m, float *mono, int n);
/* D, after the binaural effect (headphones): voice v's near field added to its two ears. right: the direction's
   right-hand share (-1 left .. 1 right); metres: its distance, 0 for a sound in the head (left alone) */
void uwnear_close(int v, float right, float metres, float *left_ear, float *right_ear, int n);

/* the checks (nearcheck.c): C's target gain at d tiles, and the rate the DSP runs at */
float uwnear_close_gain(float d);
void uwnear_rate(int rate);
#endif

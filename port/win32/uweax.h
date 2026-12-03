/* uweax.h: the classic EAX rooms (docs\superpowers\plans\2026-12-02-eax-reverb.md, Task 2; spec
   docs\superpowers\specs\2026-12-02-eax-reverb-design.md): the EAX reverb presets late-90s games used (Cave, Stone
   room, Castle hall, ...), their numbers copied from OpenAL Soft's efx-presets.h, and the one a room gets from what
   the room probe's rays measured (uwac_room: the first hits by material, the mean free path, the mid ring time).
   Presentation only: nothing here is read by the game. Plain C, no OpenAL. */
#ifndef UWEAX_H
#define UWEAX_H

#include "uwacoustic.h"

/* EFXEAXREVERBPROPERTIES' fields in its order, the two pans left out (always 0) */
typedef struct {
    const char *name;
    float density, diffusion, gain, gainhf, gainlf, decay, decay_hfratio, decay_lfratio, refl_gain, refl_delay,
          late_gain, late_delay, echo_time, echo_depth, mod_time, mod_depth, air_hf, hf_ref, lf_ref, rolloff;
    int hf_limit;
} UweaxPreset;

enum { UWEAX_ROCK, UWEAX_DRESSED, UWEAX_WOOD, UWEAX_WATER, UWEAX_NCLASS };

extern const UweaxPreset UWEAX_GENERIC;

int uweax_class_of(const char *mat_name);           /* UWEAX_* by an acoustics.txt preset's name; -1 none */
int uweax_choose(const UwaRoom *r, int *cls, int shape);   /* a preset id for the room; *cls (may be NULL) its
                                                       main class, -1 when nothing classed was hit; shape 1: the
                                                       room's shape counts too (passages, tall rooms), 0: size only */
int uweax_passage(const UwaRoom *r);                /* 1: a passage (long and narrow) */
const UweaxPreset *uweax_get(int id);               /* NULL out of range */
int uweax_count(void);

#endif

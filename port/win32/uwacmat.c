/* uwacmat.c: the acoustic materials table (uwacmat.h; the acoustics plan's Task 1). Presentation only. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "rlog.h"
#include "uwacmat.h"
#ifdef _WIN32                          /* (the path separator: Windows' as before; "/" for the Linux build) */
#define ACMAT_SEP "\\"
#else
#define ACMAT_SEP "/"
#endif

#define MAXPRESET 32
#define MAXTEX 512          /* walls 0-209, floors 0-51, door pictures 0-12 and door items 0x140-0x14F all fit */
#define KINDS 4

/* The table we ship. The presets' numbers are the plan's (2026-11-13-sound-and-acoustics.md); "hanging" is ours: a
   cloth that covers about a third of a stone wall (0.35 carpet + 0.65 stone). Which texture is what: the game's own
   names for them (STRINGS.PAK block 10: "a finished oak wall", "a tapestry", "a dirt floor", "water", ...) and a look
   at each picture (2026-11-14, work\acoustics\*.png). Judgements, where the name does not settle it:
   - a wall that is stone with a small thing on it (a grating, a drain, a pipe, a thin waterfall) stays stone;
   - stucco, brick and marble are hard and smooth enough to count as stone;
   - lava has no preset of its own: a dense liquid surface, taken as water;
   - walls 38 and 39 (the locked doors of the Abyss) are riveted plates in the picture: metal;
   - door pictures 5, 6, 10 and 12 are iron (10 and 12 corroded green), 9 is a stone slab, the rest planks.
   transmit by band (2026-11-14, the user's choice after reading up on it): wood and stone are Steam Audio's "wood" and
   "rock" presets (low, mid, high: ValveSoftware/steam-audio issue 330 quotes them); metal is OUR ESTIMATE, an iron
   door about twice a plank door's weight, so about 6 dB less than wood by the mass law (Steam Audio's "metal" is a
   thin sheet, which lets more through than wood). Only shut doors are passed through (the plan: through rock
   nothing), so the presets no door is made of keep 0.
   absorb, stone (2026-11-14, after the user's first listen: "the walking sound is quite long"): the Abyss is rough-hewn
   rock, not dressed blocks. Dressed stone's 0.02 0.03 0.04 made the first room of level 1 ring 8.9 / 6.0 / 4.5 s
   (a footstep still clear 3 s on); rough rock's 0.13 0.20 0.24 gives it 1.4 / 0.9 / 0.7 s.
   step (the plan's Task 6, to be judged by ear): a footstep's note on that floor, in semitones from the original's
   (stone 0): wood +3, water -5, dirt -2, carpet -2, metal +7. */
/* The table we ship since 2026-11-19 (the sound review: docs\SOUND_RESEARCH.md has every source and number). Steam
   Audio's bands are low (up to 800 Hz), mid (800 Hz to 8 kHz) and high (above). What changed from the earlier table:
   - rock (the irregular, natural and rough-hewn walls, the rough floors): Steam Audio's own "rock" preset, the
     numbers the user chose by ear on 2026-11-14 for every stone surface; scatter 0.5 (rubble and rock faces: 0.4-0.7);
   - stone (dressed blocks, the plain stone walls and floors, the '*'): the same absorb (measured limestone, 0.02-0.05,
     rang 8.9 s in level 1's first room, which the user turned down: "the walking sound is quite long"), less rough;
   - brick: Steam Audio's "brick" (unglazed brick, measured 0.03 0.04 0.07 at 125 Hz-4 kHz); scatter 0.2;
   - marble (walls and floors): polished stone, measured 0.01 0.02 0.02 (Steam Audio's "ceramic"); a marble hall rings
     long, as it does; scatter 0.05;
   - plaster (the stucco walls): Steam Audio's "plaster"; wood (the oak walls, the doors): Steam Audio's "wood";
   - carpet (the straw bed): Steam Audio's "carpet" (a deep, soft surface);
   - metal, water, dirt and hanging as before; scatter for each from its surface (water and metal near a mirror, dirt and
     cloth rough).
   transmit stays the earlier table's for the presets a door can be made of; the walls' are stone's, as before. */
static const char DEFAULT_TEXT[] =
    "# acoustics.txt: what the level's surfaces are made of, for the sound (port\\win32\\uwacmat.h has the format).\n"
    "# Edit freely; delete it to have this table written again. The last matching line wins.\n"
    "# absorb: the share of the sound taken at a bounce (low, mid, high); transmit: the share passing through\n"
    "# a shut door (low, mid, high; one number: all three bands). step: a footstep on such a floor sounds this many\n"
    "# semitones higher (or lower) than on stone, the original's note. scatter: the share of a bounce that goes every\n"
    "# way, not as off a mirror (Steam Audio's echoes). echo: how much of a footstep on such a floor goes into the\n"
    "# room's echoes (1: all, as on stone; a soft floor takes the step's ring). Made from published measurements:\n"
    "# docs\\SOUND_RESEARCH.md.\n"
    "# The earlier table (every stone surface rough rock) is acoustics-2026-11-14.txt beside this file.\n"
    "# through (How sound gets through: Rays): what ONE face lets through when a ray crosses it (low, mid, high).\n"
    "# A wall is the face of solid rock: a ray through a rock tile crosses two faces. 0.001 0.0003 0.0001 a face is\n"
    "# -60 / -70 / -80 dB (two: -120 or more; the mass law puts a metre of rock past 70 dB, 100 at the highs).\n"
    "# Without it, the transmit (Set levels reads only the transmit). The doors: planks (gapped wooden planks: the\n"
    "# gaps let the sound by, about -20 dB), iron and slab (heavy: -44 dB and more); the portcullis's bars are iron.\n"
    "preset stone   absorb 0.13 0.20 0.24  transmit 0.015 0.002 0.001 scatter 0.30 through 0.001 0.0003 0.0001\n"
    "preset rock    absorb 0.13 0.20 0.24  transmit 0.015 0.002 0.001 scatter 0.50 through 0.001 0.0003 0.0001\n"
    "preset brick   absorb 0.03 0.04 0.07  transmit 0.015 0.002 0.001 scatter 0.20 through 0.001 0.0003 0.0001\n"
    "preset marble  absorb 0.01 0.02 0.02  transmit 0.015 0.002 0.001 scatter 0.05 through 0.001 0.0003 0.0001\n"
    "preset plaster absorb 0.12 0.06 0.04  transmit 0.015 0.002 0.001 scatter 0.10 through 0.001 0.0003 0.0001\n"
    "preset wood    absorb 0.11 0.07 0.06  transmit 0.070 0.014 0.005 step 3 scatter 0.10 through 0.001 0.0003 0.0001\n"
    "preset carpet  absorb 0.24 0.69 0.73  transmit 0.00 step -2 scatter 0.60 echo 0.20\n"
    "preset metal   absorb 0.02 0.02 0.03  transmit 0.018 0.004 0.001 step 7 scatter 0.10 through 0.001 0.0003 0.0001\n"
    "preset water   absorb 0.01 0.01 0.02  transmit 0.00 step -5 scatter 0.05 echo 0.60\n"
    "preset dirt    absorb 0.15 0.30 0.45  transmit 0.00 step -2 scatter 0.40 echo 0.30\n"
    "preset hanging absorb 0.03 0.11 0.22  transmit 0.00 scatter 0.50\n"
    "preset planks  absorb 0.11 0.07 0.06  transmit 0.070 0.014 0.005 scatter 0.10 through 0.10 0.05 0.025\n"
    "preset iron    absorb 0.02 0.02 0.03  transmit 0.018 0.004 0.001 scatter 0.10 through 0.006 0.002 0.0005\n"
    "preset slab    absorb 0.13 0.20 0.24  transmit 0.015 0.002 0.001 scatter 0.30 through 0.004 0.0013 0.0003\n"
    "wall * stone\n"
    "floor * stone\n"
    "ceiling * stone\n"
    "door * planks\n"
    "# walls: rock (irregular, natural and rough-hewn stone, mossy, cracked or vine-covered)\n"
    "wall 012 rock\nwall 013 rock\nwall 015 rock\nwall 016 rock\nwall 017 rock\nwall 021 rock\nwall 024 rock\nwall 025 rock\n"
    "wall 027 rock\nwall 028 rock\nwall 049 rock\nwall 050 rock\nwall 053 rock\nwall 055 rock\nwall 056 rock\nwall 058 rock\n"
    "wall 060 rock\nwall 061 rock\nwall 145 rock\nwall 146 rock\nwall 148 rock\nwall 151 rock\nwall 152 rock\nwall 154 rock\n"
    "wall 156 rock\nwall 157 rock\nwall 158 rock\nwall 163 rock\nwall 164 rock\nwall 165 rock\nwall 166 rock\nwall 167 rock\n"
    "wall 171 rock\nwall 174 rock\nwall 175 rock\nwall 176 rock\n"
    "wall 030 rock\nwall 031 rock\nwall 032 rock\nwall 033 rock\nwall 036 rock\nwall 037 rock\nwall 042 rock\nwall 066 rock\n"
    "wall 067 rock\nwall 068 rock\nwall 069 rock\nwall 072 rock\nwall 073 rock\n"
    "wall 126 rock\nwall 128 rock\nwall 129 rock\nwall 130 rock\nwall 131 rock\nwall 207 rock\nwall 208 rock\n"
    "# walls: brick, stucco (plaster), marble\n"
    "wall 084 brick\nwall 085 brick\nwall 089 brick\nwall 096 brick\nwall 097 brick\nwall 143 brick\n"
    "wall 078 plaster\nwall 082 plaster\nwall 093 plaster\nwall 094 plaster\n"
    "wall 114 marble\nwall 117 marble\nwall 118 marble\nwall 119 marble\nwall 178 marble\nwall 180 marble\nwall 181 marble\n"
    "wall 182 marble\nwall 183 marble\nwall 184 marble\nwall 185 marble\nwall 186 marble\nwall 187 marble\nwall 197 marble\n"
    "wall 199 marble\nwall 200 marble\nwall 201 marble\nwall 203 marble\nwall 204 marble\nwall 205 marble\n"
    "# floors: marble, rough rock\n"
    "floor 012 marble\nfloor 013 marble\nfloor 014 marble\nfloor 015 marble\n"
    "floor 027 rock\nfloor 028 rock\nfloor 029 rock\nfloor 030 rock\nfloor 031 rock\nfloor 036 rock\n"
    "# walls: finished oak (112 with a grating, 113 with a pipe)\n"
    "wall 108 wood\nwall 109 wood\nwall 110 wood\nwall 111 wood\nwall 112 wood\nwall 113 wood\n"
    "# walls: a tapestry, banner or standard hanging on the stone\n"
    "wall 005 hanging\nwall 022 hanging\nwall 041 hanging\nwall 077 hanging\nwall 081 hanging\nwall 103 hanging\n"
    "wall 120 hanging\nwall 133 hanging\nwall 172 hanging\n"
    "wall 006 hanging\nwall 059 hanging\nwall 155 hanging\n"
    "wall 009 hanging\nwall 010 hanging\nwall 018 hanging\nwall 062 hanging\nwall 091 hanging\nwall 123 hanging\n"
    "wall 124 hanging\nwall 125 hanging\nwall 159 hanging\n"
    "# walls: the locked doors of the Abyss (riveted plates)\n"
    "wall 038 metal\nwall 039 metal\n"
    "# walls: a waterfall, a lavafall (the whole face), a wall of moss\n"
    "wall 198 water\nwall 206 water\nwall 138 dirt\n"
    "# floors: dirt\n"
    "floor 005 dirt\nfloor 006 dirt\nfloor 007 dirt\nfloor 008 dirt\nfloor 009 dirt\nfloor 010 dirt\nfloor 011 dirt\n"
    "floor 018 dirt\nfloor 019 dirt\nfloor 020 dirt\nfloor 021 dirt\nfloor 022 dirt\nfloor 035 dirt\n"
    "floor 037 dirt\nfloor 038 dirt\nfloor 039 dirt\nfloor 040 dirt\n"
    "# floors: water, a puddle; lava and rivulets of lava (no preset of its own: as water)\n"
    "floor 016 water\nfloor 017 water\nfloor 032 water\nfloor 033 water\nfloor 034 water\nfloor 002 water\nfloor 003 water\n"
    "floor 023 water\nfloor 024 water\nfloor 025 water\nfloor 041 water\n"
    "# floors: a straw bed\n"
    "floor 042 carpet\n"
    "# doors by their picture (data\\sprites\\doors): iron, and a stone slab; the rest are planks\n"
    "door 5 iron\ndoor 6 iron\ndoor 10 iron\ndoor 12 iron\ndoor 9 slab\n"
    "# doors by their item: the portcullis (shut 0x146, open 0x14E), the secret door (0x147, 0x14F: it is the wall)\n"
    "door 0x146 iron\ndoor 0x14E iron\ndoor 0x147 stone\ndoor 0x14F stone\n";

/* The table we shipped from 2026-11-28 to 2026-11-30, word for word: a player's acoustics.txt that is still this is
   given the new one (2026-11-30: "through" for the rays, the doors' own presets planks, iron and slab) */
static const char PREV_1128_TEXT[] =
    "# acoustics.txt: what the level's surfaces are made of, for the sound (port\\win32\\uwacmat.h has the format).\n"
    "# Edit freely; delete it to have this table written again. The last matching line wins.\n"
    "# absorb: the share of the sound taken at a bounce (low, mid, high); transmit: the share passing through\n"
    "# a shut door (low, mid, high; one number: all three bands). step: a footstep on such a floor sounds this many\n"
    "# semitones higher (or lower) than on stone, the original's note. scatter: the share of a bounce that goes every\n"
    "# way, not as off a mirror (Steam Audio's echoes). echo: how much of a footstep on such a floor goes into the\n"
    "# room's echoes (1: all, as on stone; a soft floor takes the step's ring). Made from published measurements:\n"
    "# docs\\SOUND_RESEARCH.md.\n"
    "# The earlier table (every stone surface rough rock) is acoustics-2026-11-14.txt beside this file.\n"
    "preset stone   absorb 0.13 0.20 0.24  transmit 0.015 0.002 0.001 scatter 0.30\n"
    "preset rock    absorb 0.13 0.20 0.24  transmit 0.015 0.002 0.001 scatter 0.50\n"
    "preset brick   absorb 0.03 0.04 0.07  transmit 0.015 0.002 0.001 scatter 0.20\n"
    "preset marble  absorb 0.01 0.02 0.02  transmit 0.015 0.002 0.001 scatter 0.05\n"
    "preset plaster absorb 0.12 0.06 0.04  transmit 0.015 0.002 0.001 scatter 0.10\n"
    "preset wood    absorb 0.11 0.07 0.06  transmit 0.070 0.014 0.005 step 3 scatter 0.10\n"
    "preset carpet  absorb 0.24 0.69 0.73  transmit 0.00 step -2 scatter 0.60 echo 0.20\n"
    "preset metal   absorb 0.02 0.02 0.03  transmit 0.018 0.004 0.001 step 7 scatter 0.10\n"
    "preset water   absorb 0.01 0.01 0.02  transmit 0.00 step -5 scatter 0.05 echo 0.60\n"
    "preset dirt    absorb 0.15 0.30 0.45  transmit 0.00 step -2 scatter 0.40 echo 0.30\n"
    "preset hanging absorb 0.03 0.11 0.22  transmit 0.00 scatter 0.50\n"
    "wall * stone\n"
    "floor * stone\n"
    "ceiling * stone\n"
    "door * wood\n"
    "# walls: rock (irregular, natural and rough-hewn stone, mossy, cracked or vine-covered)\n"
    "wall 012 rock\nwall 013 rock\nwall 015 rock\nwall 016 rock\nwall 017 rock\nwall 021 rock\nwall 024 rock\nwall 025 rock\n"
    "wall 027 rock\nwall 028 rock\nwall 049 rock\nwall 050 rock\nwall 053 rock\nwall 055 rock\nwall 056 rock\nwall 058 rock\n"
    "wall 060 rock\nwall 061 rock\nwall 145 rock\nwall 146 rock\nwall 148 rock\nwall 151 rock\nwall 152 rock\nwall 154 rock\n"
    "wall 156 rock\nwall 157 rock\nwall 158 rock\nwall 163 rock\nwall 164 rock\nwall 165 rock\nwall 166 rock\nwall 167 rock\n"
    "wall 171 rock\nwall 174 rock\nwall 175 rock\nwall 176 rock\n"
    "wall 030 rock\nwall 031 rock\nwall 032 rock\nwall 033 rock\nwall 036 rock\nwall 037 rock\nwall 042 rock\nwall 066 rock\n"
    "wall 067 rock\nwall 068 rock\nwall 069 rock\nwall 072 rock\nwall 073 rock\n"
    "wall 126 rock\nwall 128 rock\nwall 129 rock\nwall 130 rock\nwall 131 rock\nwall 207 rock\nwall 208 rock\n"
    "# walls: brick, stucco (plaster), marble\n"
    "wall 084 brick\nwall 085 brick\nwall 089 brick\nwall 096 brick\nwall 097 brick\nwall 143 brick\n"
    "wall 078 plaster\nwall 082 plaster\nwall 093 plaster\nwall 094 plaster\n"
    "wall 114 marble\nwall 117 marble\nwall 118 marble\nwall 119 marble\nwall 178 marble\nwall 180 marble\nwall 181 marble\n"
    "wall 182 marble\nwall 183 marble\nwall 184 marble\nwall 185 marble\nwall 186 marble\nwall 187 marble\nwall 197 marble\n"
    "wall 199 marble\nwall 200 marble\nwall 201 marble\nwall 203 marble\nwall 204 marble\nwall 205 marble\n"
    "# floors: marble, rough rock\n"
    "floor 012 marble\nfloor 013 marble\nfloor 014 marble\nfloor 015 marble\n"
    "floor 027 rock\nfloor 028 rock\nfloor 029 rock\nfloor 030 rock\nfloor 031 rock\nfloor 036 rock\n"
    "# walls: finished oak (112 with a grating, 113 with a pipe)\n"
    "wall 108 wood\nwall 109 wood\nwall 110 wood\nwall 111 wood\nwall 112 wood\nwall 113 wood\n"
    "# walls: a tapestry, banner or standard hanging on the stone\n"
    "wall 005 hanging\nwall 022 hanging\nwall 041 hanging\nwall 077 hanging\nwall 081 hanging\nwall 103 hanging\n"
    "wall 120 hanging\nwall 133 hanging\nwall 172 hanging\n"
    "wall 006 hanging\nwall 059 hanging\nwall 155 hanging\n"
    "wall 009 hanging\nwall 010 hanging\nwall 018 hanging\nwall 062 hanging\nwall 091 hanging\nwall 123 hanging\n"
    "wall 124 hanging\nwall 125 hanging\nwall 159 hanging\n"
    "# walls: the locked doors of the Abyss (riveted plates)\n"
    "wall 038 metal\nwall 039 metal\n"
    "# walls: a waterfall, a lavafall (the whole face), a wall of moss\n"
    "wall 198 water\nwall 206 water\nwall 138 dirt\n"
    "# floors: dirt\n"
    "floor 005 dirt\nfloor 006 dirt\nfloor 007 dirt\nfloor 008 dirt\nfloor 009 dirt\nfloor 010 dirt\nfloor 011 dirt\n"
    "floor 018 dirt\nfloor 019 dirt\nfloor 020 dirt\nfloor 021 dirt\nfloor 022 dirt\nfloor 035 dirt\n"
    "floor 037 dirt\nfloor 038 dirt\nfloor 039 dirt\nfloor 040 dirt\n"
    "# floors: water, a puddle; lava and rivulets of lava (no preset of its own: as water)\n"
    "floor 016 water\nfloor 017 water\nfloor 032 water\nfloor 033 water\nfloor 034 water\nfloor 002 water\nfloor 003 water\n"
    "floor 023 water\nfloor 024 water\nfloor 025 water\nfloor 041 water\n"
    "# floors: a straw bed\n"
    "floor 042 carpet\n"
    "# doors by their picture (data\\sprites\\doors): iron, and a stone slab; the rest are planks\n"
    "door 5 metal\ndoor 6 metal\ndoor 10 metal\ndoor 12 metal\ndoor 9 stone\n"
    "# doors by their item: the portcullis (shut 0x146, open 0x14E), the secret door (0x147, 0x14F: it is the wall)\n"
    "door 0x146 metal\ndoor 0x14E metal\ndoor 0x147 stone\ndoor 0x14F stone\n";

/* The table we shipped from 2026-11-19 to 2026-11-28, word for word: a player's acoustics.txt that is still this is
   given the new one (2026-11-28: floor 3, a puddle, is water; the soft floors' "echo") */
static const char PREV_TEXT[] =
    "# acoustics.txt: what the level's surfaces are made of, for the sound (port\\win32\\uwacmat.h has the format).\n"
    "# Edit freely; delete it to have this table written again. The last matching line wins.\n"
    "# absorb: the share of the sound taken at a bounce (low, mid, high); transmit: the share passing through\n"
    "# a shut door (low, mid, high; one number: all three bands). step: a footstep on such a floor sounds this many\n"
    "# semitones higher (or lower) than on stone, the original's note. scatter: the share of a bounce that goes every\n"
    "# way, not as off a mirror (Steam Audio's echoes). Made from published measurements: docs\\SOUND_RESEARCH.md.\n"
    "# The earlier table (every stone surface rough rock) is acoustics-2026-11-14.txt beside this file.\n"
    "preset stone   absorb 0.13 0.20 0.24  transmit 0.015 0.002 0.001 scatter 0.30\n"
    "preset rock    absorb 0.13 0.20 0.24  transmit 0.015 0.002 0.001 scatter 0.50\n"
    "preset brick   absorb 0.03 0.04 0.07  transmit 0.015 0.002 0.001 scatter 0.20\n"
    "preset marble  absorb 0.01 0.02 0.02  transmit 0.015 0.002 0.001 scatter 0.05\n"
    "preset plaster absorb 0.12 0.06 0.04  transmit 0.015 0.002 0.001 scatter 0.10\n"
    "preset wood    absorb 0.11 0.07 0.06  transmit 0.070 0.014 0.005 step 3 scatter 0.10\n"
    "preset carpet  absorb 0.24 0.69 0.73  transmit 0.00 step -2 scatter 0.60\n"
    "preset metal   absorb 0.02 0.02 0.03  transmit 0.018 0.004 0.001 step 7 scatter 0.10\n"
    "preset water   absorb 0.01 0.01 0.02  transmit 0.00 step -5 scatter 0.05\n"
    "preset dirt    absorb 0.15 0.30 0.45  transmit 0.00 step -2 scatter 0.40\n"
    "preset hanging absorb 0.03 0.11 0.22  transmit 0.00 scatter 0.50\n"
    "wall * stone\n"
    "floor * stone\n"
    "ceiling * stone\n"
    "door * wood\n"
    "# walls: rock (irregular, natural and rough-hewn stone, mossy, cracked or vine-covered)\n"
    "wall 012 rock\nwall 013 rock\nwall 015 rock\nwall 016 rock\nwall 017 rock\nwall 021 rock\nwall 024 rock\nwall 025 rock\n"
    "wall 027 rock\nwall 028 rock\nwall 049 rock\nwall 050 rock\nwall 053 rock\nwall 055 rock\nwall 056 rock\nwall 058 rock\n"
    "wall 060 rock\nwall 061 rock\nwall 145 rock\nwall 146 rock\nwall 148 rock\nwall 151 rock\nwall 152 rock\nwall 154 rock\n"
    "wall 156 rock\nwall 157 rock\nwall 158 rock\nwall 163 rock\nwall 164 rock\nwall 165 rock\nwall 166 rock\nwall 167 rock\n"
    "wall 171 rock\nwall 174 rock\nwall 175 rock\nwall 176 rock\n"
    "wall 030 rock\nwall 031 rock\nwall 032 rock\nwall 033 rock\nwall 036 rock\nwall 037 rock\nwall 042 rock\nwall 066 rock\n"
    "wall 067 rock\nwall 068 rock\nwall 069 rock\nwall 072 rock\nwall 073 rock\n"
    "wall 126 rock\nwall 128 rock\nwall 129 rock\nwall 130 rock\nwall 131 rock\nwall 207 rock\nwall 208 rock\n"
    "# walls: brick, stucco (plaster), marble\n"
    "wall 084 brick\nwall 085 brick\nwall 089 brick\nwall 096 brick\nwall 097 brick\nwall 143 brick\n"
    "wall 078 plaster\nwall 082 plaster\nwall 093 plaster\nwall 094 plaster\n"
    "wall 114 marble\nwall 117 marble\nwall 118 marble\nwall 119 marble\nwall 178 marble\nwall 180 marble\nwall 181 marble\n"
    "wall 182 marble\nwall 183 marble\nwall 184 marble\nwall 185 marble\nwall 186 marble\nwall 187 marble\nwall 197 marble\n"
    "wall 199 marble\nwall 200 marble\nwall 201 marble\nwall 203 marble\nwall 204 marble\nwall 205 marble\n"
    "# floors: marble, rough rock\n"
    "floor 012 marble\nfloor 013 marble\nfloor 014 marble\nfloor 015 marble\n"
    "floor 027 rock\nfloor 028 rock\nfloor 029 rock\nfloor 030 rock\nfloor 031 rock\nfloor 036 rock\n"
    "# walls: finished oak (112 with a grating, 113 with a pipe)\n"
    "wall 108 wood\nwall 109 wood\nwall 110 wood\nwall 111 wood\nwall 112 wood\nwall 113 wood\n"
    "# walls: a tapestry, banner or standard hanging on the stone\n"
    "wall 005 hanging\nwall 022 hanging\nwall 041 hanging\nwall 077 hanging\nwall 081 hanging\nwall 103 hanging\n"
    "wall 120 hanging\nwall 133 hanging\nwall 172 hanging\n"
    "wall 006 hanging\nwall 059 hanging\nwall 155 hanging\n"
    "wall 009 hanging\nwall 010 hanging\nwall 018 hanging\nwall 062 hanging\nwall 091 hanging\nwall 123 hanging\n"
    "wall 124 hanging\nwall 125 hanging\nwall 159 hanging\n"
    "# walls: the locked doors of the Abyss (riveted plates)\n"
    "wall 038 metal\nwall 039 metal\n"
    "# walls: a waterfall, a lavafall (the whole face), a wall of moss\n"
    "wall 198 water\nwall 206 water\nwall 138 dirt\n"
    "# floors: dirt\n"
    "floor 005 dirt\nfloor 006 dirt\nfloor 007 dirt\nfloor 008 dirt\nfloor 009 dirt\nfloor 010 dirt\nfloor 011 dirt\n"
    "floor 018 dirt\nfloor 019 dirt\nfloor 020 dirt\nfloor 021 dirt\nfloor 022 dirt\nfloor 035 dirt\n"
    "floor 037 dirt\nfloor 038 dirt\nfloor 039 dirt\nfloor 040 dirt\n"
    "# floors: water, a puddle; lava and rivulets of lava (no preset of its own: as water)\n"
    "floor 016 water\nfloor 017 water\nfloor 032 water\nfloor 033 water\nfloor 034 water\nfloor 002 water\n"
    "floor 023 water\nfloor 024 water\nfloor 025 water\nfloor 041 water\n"
    "# floors: a straw bed\n"
    "floor 042 carpet\n"
    "# doors by their picture (data\\sprites\\doors): iron, and a stone slab; the rest are planks\n"
    "door 5 metal\ndoor 6 metal\ndoor 10 metal\ndoor 12 metal\ndoor 9 stone\n"
    "# doors by their item: the portcullis (shut 0x146, open 0x14E), the secret door (0x147, 0x14F: it is the wall)\n"
    "door 0x146 metal\ndoor 0x14E metal\ndoor 0x147 stone\ndoor 0x14F stone\n";

/* The earlier table (2026-11-14 to 2026-11-19), word for word: the Esc menu's "Material table: Earlier" reads it
   (acoustics-2026-11-14.txt), and a player's acoustics.txt that is still this is given the new one. */
static const char EARLIER_TEXT[] =
    "# acoustics.txt: what the level's surfaces are made of, for the sound (port\\win32\\uwacmat.h has the format).\n"
    "# Edit freely; delete it to have this table written again. The last matching line wins.\n"
    "# absorb: the share of the sound taken at a bounce (low, mid, high); transmit: the share passing through\n"
    "# a shut door (low, mid, high; one number: all three bands). step: a footstep on such a floor sounds this many\n"
    "# semitones higher (or lower) than on stone, the original's note.\n"
    "preset stone   absorb 0.13 0.20 0.24  transmit 0.015 0.002 0.001\n"
    "preset wood    absorb 0.10 0.08 0.10  transmit 0.070 0.014 0.005 step 3\n"
    "preset carpet  absorb 0.05 0.25 0.55  transmit 0.00 step -2\n"
    "preset metal   absorb 0.02 0.02 0.03  transmit 0.018 0.004 0.001 step 7\n"
    "preset water   absorb 0.01 0.01 0.02  transmit 0.00 step -5\n"
    "preset dirt    absorb 0.15 0.30 0.45  transmit 0.00 step -2\n"
    "preset hanging absorb 0.03 0.11 0.22  transmit 0.00\n"
    "wall * stone\n"
    "floor * stone\n"
    "ceiling * stone\n"
    "door * wood\n"
    "# walls: finished oak (112 with a grating, 113 with a pipe)\n"
    "wall 108 wood\nwall 109 wood\nwall 110 wood\nwall 111 wood\nwall 112 wood\nwall 113 wood\n"
    "# walls: a tapestry, banner or standard hanging on the stone\n"
    "wall 005 hanging\nwall 022 hanging\nwall 041 hanging\nwall 077 hanging\nwall 081 hanging\nwall 103 hanging\n"
    "wall 120 hanging\nwall 133 hanging\nwall 172 hanging\n"
    "wall 006 hanging\nwall 059 hanging\nwall 155 hanging\n"
    "wall 009 hanging\nwall 010 hanging\nwall 018 hanging\nwall 062 hanging\nwall 091 hanging\nwall 123 hanging\n"
    "wall 124 hanging\nwall 125 hanging\nwall 159 hanging\n"
    "# walls: the locked doors of the Abyss (riveted plates)\n"
    "wall 038 metal\nwall 039 metal\n"
    "# walls: a waterfall, a lavafall (the whole face), a wall of moss\n"
    "wall 198 water\nwall 206 water\nwall 138 dirt\n"
    "# floors: dirt\n"
    "floor 005 dirt\nfloor 006 dirt\nfloor 007 dirt\nfloor 008 dirt\nfloor 009 dirt\nfloor 010 dirt\nfloor 011 dirt\n"
    "floor 018 dirt\nfloor 019 dirt\nfloor 020 dirt\nfloor 021 dirt\nfloor 022 dirt\nfloor 035 dirt\n"
    "floor 037 dirt\nfloor 038 dirt\nfloor 039 dirt\nfloor 040 dirt\n"
    "# floors: water; lava and rivulets of lava (no preset of its own: as water)\n"
    "floor 016 water\nfloor 017 water\nfloor 032 water\nfloor 033 water\nfloor 034 water\n"
    "floor 023 water\nfloor 024 water\nfloor 025 water\nfloor 041 water\n"
    "# floors: a straw bed\n"
    "floor 042 carpet\n"
    "# doors by their picture (data\\sprites\\doors): iron, and a stone slab; the rest are planks\n"
    "door 5 metal\ndoor 6 metal\ndoor 10 metal\ndoor 12 metal\ndoor 9 stone\n"
    "# doors by their item: the portcullis (shut 0x146, open 0x14E), the secret door (0x147, 0x14F: it is the wall)\n"
    "door 0x146 metal\ndoor 0x14E metal\ndoor 0x147 stone\ndoor 0x14F stone\n";

static UwaMaterial presets[MAXPRESET];
static int npresets;
static signed char table[KINDS][MAXTEX];     /* the preset of each number */
static unsigned char own[KINDS][MAXTEX];     /* 1: a numbered line set it (0: a '*' line, or nothing) */
static signed char fallback[KINDS];

static int earlier;   /* (uwacmat_earlier) */
void uwacmat_earlier(int on) { earlier = on != 0; }
const char *uwacmat_default(void) { return earlier ? EARLIER_TEXT : DEFAULT_TEXT; }
int uwacmat_count(void) { return npresets; }
const UwaMaterial *uwacmat_get(int preset) { return preset >= 0 && preset < npresets ? &presets[preset] : NULL; }

float uwacmat_step_echo(const UwaMaterial *m)
{
    if (!m) return 1.0f;
    if (m->echo >= 0) return m->echo;
    if (!strcmp(m->name, "dirt")) return 0.30f;     /* (the shipped table's, for a player's file without "echo") */
    if (!strcmp(m->name, "carpet")) return 0.20f;
    if (!strcmp(m->name, "water")) return 0.60f;
    return 1.0f;
}

int uwacmat_for(int kind, int tex)
{
    if (!npresets || kind < 0 || kind >= KINDS) return -1;
    if (tex < 0 || tex >= MAXTEX) return fallback[kind];
    /* the ceiling is a floor picture (the level's floor slot 9, GRIDDB.C:606): without a ceiling line of its own
       it is what that picture is as a floor (an earth ceiling on levels 5 and 6), else the ceilings' '*' */
    if (kind == UWA_CEILING && !own[UWA_CEILING][tex] && own[UWA_FLOOR][tex]) return table[UWA_FLOOR][tex];
    return table[kind][tex];
}

int uwacmat_door(int item, int picture)
{
    if (!npresets) return -1;
    if (item >= 0 && item < MAXTEX && own[UWA_DOOR][item]) return table[UWA_DOOR][item];
    if (picture >= 0 && picture < MAXTEX && own[UWA_DOOR][picture]) return table[UWA_DOOR][picture];
    return fallback[UWA_DOOR];
}

static void clear(void)
{
    npresets = 0;
    memset(table, 0, sizeof table), memset(own, 0, sizeof own), memset(fallback, 0, sizeof fallback);
}
static int preset_named(const char *name)
{
    for (int i = 0; i < npresets; i++)
        if (!strcmp(presets[i].name, name)) return i;
    return -1;
}
static int in01(float v) { return v >= 0.0f && v <= 1.0f; }

/* one line (its comment and line end already cut); NULL when it is good, else what is wrong with it */
static const char *line_read(const char *s)
{
    static const char *kinds[KINDS] = {"floor", "ceiling", "wall", "door"};   /* in the enum's order */
    char a[16], b[16], c[16], extra;
    int n = sscanf(s, "%15s %15s %15s", a, b, c);
    if (n <= 0) return NULL;                                   /* an empty line */
    if (!strcmp(a, "preset")) {
        UwaMaterial m;
        int used = 0, step = 0, more = 0, got, thr = 0;
        memset(&m, 0, sizeof m);
        if (sscanf(s, " preset %15s absorb %f %f %f transmit %f%n", m.name, &m.absorb[0], &m.absorb[1], &m.absorb[2], &m.transmit[0], &used) != 5 || !used)
            return "a preset is \"preset NAME absorb LOW MID HIGH transmit LOW MID HIGH [step N] [scatter S] [echo E]\"";
        got = sscanf(s + used, " %f %f%n", &m.transmit[1], &m.transmit[2], &more);   /* three bands, or one number for all */
        if (got == 2 && more) used += more;
        else if (got <= 0) m.transmit[1] = m.transmit[2] = m.transmit[0];
        else return "a transmit is one number or three (low, mid, high)";
        if (!in01(m.absorb[0]) || !in01(m.absorb[1]) || !in01(m.absorb[2]) || !in01(m.transmit[0]) || !in01(m.transmit[1]) || !in01(m.transmit[2]))
            return "a preset's numbers run from 0 to 1";
        m.scatter = -1.0f, m.echo = -1.0f;
        for (int k = 0; k < 4 && sscanf(s + used, " %15s", a) == 1; k++) {   /* after the transmit: "step N", "scatter S", "echo E", "through L M H" */
            float sc;
            if (sscanf(s + used, " step %d%n", &step, &more) == 1 && more) {
                if (step < -24 || step > 24) return "a step runs from -24 to 24";
                used += more;
            } else if (sscanf(s + used, " scatter %f%n", &sc, &more) == 1 && more) {
                if (!in01(sc)) return "a scatter runs from 0 to 1";
                m.scatter = sc, used += more;
            } else if (sscanf(s + used, " echo %f%n", &sc, &more) == 1 && more) {
                if (!in01(sc)) return "an echo runs from 0 to 1";
                m.echo = sc, used += more;
            } else if (sscanf(s + used, " through %f %f %f%n", &m.through[0], &m.through[1], &m.through[2], &more) == 3 && more) {
                if (!in01(m.through[0]) || !in01(m.through[1]) || !in01(m.through[2])) return "a through runs from 0 to 1";
                thr = 1, used += more;
            } else return "after the transmit only \"step N\", \"scatter S\", \"echo E\" and \"through L M H\" may follow";
            more = 0;
        }
        if (sscanf(s + used, " %c", &extra) == 1) return "after the transmit only \"step N\", \"scatter S\", \"echo E\" and \"through L M H\" may follow";
        m.step = step;
        if (!thr) memcpy(m.through, m.transmit, sizeof m.through);   /* (no "through": the transmit) */
        int at = preset_named(m.name);
        if (at < 0) {
            if (npresets >= MAXPRESET) return "too many presets (32 at most)";
            at = npresets++;
        }
        presets[at] = m;
        return NULL;
    }
    int kind = -1;
    for (int k = 0; k < KINDS; k++)
        if (!strcmp(a, kinds[k])) kind = k;
    if (kind < 0) return "a line starts with preset, wall, floor, ceiling or door";
    if (n != 3 || sscanf(s, "%15s %15s %15s %c", a, b, c, &extra) != 3) return "a texture line is \"KIND NUMBER PRESET\" (NUMBER may be *)";
    int p = preset_named(c);
    if (p < 0) return "a preset that no line above defines";
    if (!strcmp(b, "*")) {
        memset(table[kind], p, MAXTEX), memset(own[kind], 0, MAXTEX);
        fallback[kind] = (signed char)p;
        return NULL;
    }
    char *end;
    int hex = b[0] == '0' && (b[1] == 'x' || b[1] == 'X');
    long t = strtol(hex ? b + 2 : b, &end, hex ? 16 : 10);     /* "012" is twelve: the file's name, never octal */
    if (end == (hex ? b + 2 : b) || *end) return "the number is neither digits, 0x and hex digits, nor *";
    if (t < 0 || t >= MAXTEX) return "the number is out of range (0 to 511)";
    table[kind][t] = (signed char)p, own[kind][t] = 1;
    return NULL;
}

/* the table's text (changed in place: cut into lines) read; name: what the log calls it */
static int text_read(char *text, const char *name)
{
    int no = 0;
    clear();
    for (char *s = text; *s; ) {
        char *e = s + strcspn(s, "\r\n"), *next = e + strspn(e, "\r"), *h;
        if (*next == '\n') next++;
        *e = 0, no++;
        if ((h = strchr(s, '#'))) *h = 0;
        const char *why = line_read(s);
        if (why) {
            RLOG_W("fx", "acoustics: %s line %d: %s", name, no, why);
            clear();
            return 0;
        }
        s = next;
    }
    if (!npresets) { RLOG_W("fx", "acoustics: %s defines no preset", name); return 0; }
    return 1;
}

int uwacmat_load(const char *datadir)
{
    static char text[65536];
    char path[600];
    clear();
    snprintf(path, sizeof path, "%s" ACMAT_SEP "%s", datadir ? datadir : ".", earlier ? "acoustics-2026-11-14.txt" : "acoustics.txt");
    FILE *f = fopen(path, "rb");
    if (!f) { RLOG_W("fx", "acoustics: no %s", path); return 0; }
    size_t len = fread(text, 1, sizeof text - 1, f);
    int whole = feof(f);
    fclose(f);
    text[len] = 0;
    if (!whole) { RLOG_W("fx", "acoustics: %s is longer than %d bytes", path, (int)sizeof text - 1); return 0; }
    return text_read(text, path);
}

int uwacmat_load_default(void)
{
    static char text[sizeof DEFAULT_TEXT > sizeof EARLIER_TEXT ? sizeof DEFAULT_TEXT : sizeof EARLIER_TEXT];   /* (PREV_TEXT is shorter) */
    const char *t = earlier ? EARLIER_TEXT : DEFAULT_TEXT;
    memcpy(text, t, strlen(t) + 1);
    return text_read(text, earlier ? "the earlier table in the code" : "the table in the code");
}

/* text written as path; 1 written, -1 not */
static int text_write(const char *path, const char *text)
{
    FILE *f = fopen(path, "wb");
    if (!f) { RLOG_E("fx", "acoustics: cannot write %s: %s", path, rlog_errno()); return -1; }
    size_t n = strlen(text), w = fwrite(text, 1, n, f);
    if (fclose(f) != 0 || w != n) { RLOG_E("fx", "acoustics: cannot write %s: %s", path, rlog_errno()); return -1; }
    return 1;
}
/* 1: the file at path is the text given, line ends aside */
static int file_is(const char *path, const char *text)
{
    static char buf[65536];
    FILE *f = fopen(path, "rb");
    size_t len, j = 0;
    if (!f) return 0;
    len = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    for (size_t i = 0; i < len; i++) if (buf[i] != '\r') buf[j++] = buf[i];
    buf[j] = 0;
    return !strcmp(buf, text);
}
/* (2026-11-28) a player's own table, edited: floor 3 (a puddle) added as water when no line of the file names it and
   it has a water preset; 1 added, 0 not needed, -1 not written. The player's lines stay as they are. */
static int puddle_add(const char *path)
{
    static char buf[65536];
    FILE *f = fopen(path, "rb");
    size_t len;
    int r = 0;
    if (!f) return 0;
    len = fread(buf, 1, sizeof buf - 1, f);
    int whole = feof(f);
    fclose(f);
    buf[len] = 0;
    if (!whole) return 0;
    int crlf = strstr(buf, "\r\n") != NULL, last_nl = len && buf[len - 1] == '\n';
    if (!text_read(buf, path)) return 0;               /* (a bad file is the player's to mend: left alone) */
    int water = preset_named("water");
    if (water >= 0 && !own[UWA_FLOOR][3] && table[UWA_FLOOR][3] != water) {
        f = fopen(path, "ab");
        if (!f) { RLOG_E("fx", "acoustics: cannot add to %s: %s", path, rlog_errno()); r = -1; }
        else {
            const char *e = crlf ? "\r\n" : "\n";
            int w = fprintf(f, "%s# floors: a puddle (added 2026-11-28)%sfloor 003 water%s", last_nl ? "" : e, e, e);
            if (fclose(f) != 0 || w < 0) { RLOG_E("fx", "acoustics: cannot add to %s: %s", path, rlog_errno()); r = -1; }
            else { RLOG_I("fx", "acoustics: %s: floor 3 (a puddle) added as water", path); r = 1; }
        }
    }
    clear();
    return r;
}
/* (2026-11-30) a player's own table, edited, without the doors' own presets: lines added after the player's, the
   player's lines left as they are. Added: the presets planks, iron and slab (their transmit the wood's, metal's and
   stone's, so "Set levels" hears the same); the doors that were wood, metal and stone made planks, iron and slab;
   and every rock-backed preset the player has that has no "through" given again with its own numbers and a through
   (a wall silent to the rays). 1 added, 0 not needed, -1 not written. */
static int rays_add(const char *path)
{
    static char buf[65536];
    static const char *const WALLS[] = {"stone", "rock", "brick", "marble", "plaster", "wood", "metal"};
    FILE *f = fopen(path, "rb");
    size_t len;
    if (!f) return 0;
    len = fread(buf, 1, sizeof buf - 1, f);
    int whole = feof(f);
    fclose(f);
    buf[len] = 0;
    if (!whole) return 0;
    int crlf = strstr(buf, "\r\n") != NULL, last_nl = len && buf[len - 1] == '\n';
    if (!text_read(buf, path)) return 0;               /* (a bad file is the player's to mend: left alone) */
    if (preset_named("planks") >= 0) { clear(); return 0; }
    const char *e = crlf ? "\r\n" : "\n";
    static char add[8192];
    size_t n = 0;
#define ADD(...) (n += (size_t)snprintf(add + n, n < sizeof add ? sizeof add - n : 0, __VA_ARGS__))
    ADD("%s# the rays (added 2026-11-30): the doors' own presets, and \"through\" for the walls (the shipped table's notes)%s", last_nl ? "" : e, e);
    for (int i = 0; i < (int)(sizeof WALLS / sizeof WALLS[0]); i++) {
        int p = preset_named(WALLS[i]);
        if (p < 0) continue;
        const UwaMaterial *m = &presets[p];
        if (memcmp(m->through, m->transmit, sizeof m->through)) continue;   /* (the player's own through) */
        ADD("preset %s absorb %g %g %g transmit %g %g %g", m->name, m->absorb[0], m->absorb[1], m->absorb[2], m->transmit[0], m->transmit[1], m->transmit[2]);
        if (m->step) ADD(" step %d", m->step);
        if (m->scatter >= 0) ADD(" scatter %g", m->scatter);
        if (m->echo >= 0) ADD(" echo %g", m->echo);
        ADD(" through 0.001 0.0003 0.0001%s", e);
    }
    ADD("preset planks  absorb 0.11 0.07 0.06  transmit 0.070 0.014 0.005 scatter 0.10 through 0.10 0.05 0.025%s", e);
    ADD("preset iron    absorb 0.02 0.02 0.03  transmit 0.018 0.004 0.001 scatter 0.10 through 0.006 0.002 0.0005%s", e);
    ADD("preset slab    absorb 0.13 0.20 0.24  transmit 0.015 0.002 0.001 scatter 0.30 through 0.004 0.0013 0.0003%s", e);
    {   /* the doors that were wood, metal or stone: their own presets (a door the player made anything else stays).
           A '*' line takes back every numbered line above it (the table's rule), so after "door * planks" every
           numbered door line is written again: the changed ones changed, the player's others as they were. */
        int wood = preset_named("wood"), metal = preset_named("metal"), stone = preset_named("stone");
        int star = wood >= 0 && fallback[UWA_DOOR] == wood;
        if (star) ADD("door * planks%s", e);
        for (int t = 0; t < MAXTEX; t++) {
            if (!own[UWA_DOOR][t]) continue;
            int p = table[UWA_DOOR][t];
            const char *to = p == wood ? "planks" : p == metal ? "iron" : p == stone && t != 0x147 && t != 0x14F ? "slab" : NULL;
            if (!to && star && p >= 0 && p < npresets) to = presets[p].name;   /* (the player's own, again after the '*') */
            if (to) ADD(t >= 0x100 ? "door 0x%X %s%s" : "door %d %s%s", t, to, e);
        }
    }
#undef ADD
    clear();
    if (n >= sizeof add) { RLOG_E("fx", "acoustics: %s: the lines to add are too long", path); return -1; }
    f = fopen(path, "ab");
    if (!f) { RLOG_E("fx", "acoustics: cannot add to %s: %s", path, rlog_errno()); return -1; }
    size_t w = fwrite(add, 1, n, f);
    if (fclose(f) != 0 || w != n) { RLOG_E("fx", "acoustics: cannot add to %s: %s", path, rlog_errno()); return -1; }
    RLOG_I("fx", "acoustics: %s: the doors' own presets and the walls' \"through\" added (the rays, 2026-11-30)", path);
    return 1;
}
/* (2026-11-30 evening, the user: a rat behind a plank door "is too loud through the wooden door it doesn't sound like he
   is behind anything") The plank door's "through" went from 0.355 0.266 0.20 (-9 / -11.5 / -14 dB) to 0.10 0.05 0.025
   (-20 / -26 / -32 dB). The table as shipped that morning, built from today's by putting the two old pieces back. */
static const char PLANKS_OLD[] = "through 0.355 0.266 0.20\n", PLANKS_NEW[] = "through 0.10 0.05 0.025\n";
static const char PLANKS_NOTE_OLD[] = "about -11 dB), iron", PLANKS_NOTE_NEW[] = "about -20 dB), iron";
static int swap_in(char *s, size_t cap, const char *from, const char *to)
{
    char *at = strstr(s, from);
    size_t lf = strlen(from), lt = strlen(to), rest;
    if (!at) return 0;
    rest = strlen(at + lf);
    if ((size_t)(at - s) + lt + rest + 1 > cap) return 0;
    memmove(at + lt, at + lf, rest + 1);
    memcpy(at, to, lt);
    return 1;
}
static const char *prev_1130_text(void)
{
    static char t[sizeof DEFAULT_TEXT + 64];
    memcpy(t, DEFAULT_TEXT, sizeof DEFAULT_TEXT);
    if (!swap_in(t, sizeof t, PLANKS_NEW, PLANKS_OLD) || !swap_in(t, sizeof t, PLANKS_NOTE_NEW, PLANKS_NOTE_OLD)) return NULL;
    return t;
}
/* a player's own table, edited, whose planks still have the morning's "through": the preset given again after the
   player's lines with its own numbers and the new through (a later preset of the same name takes its place). 1 added,
   0 not needed, -1 not written. */
static int planks_fix(const char *path)
{
    static char buf[65536];
    FILE *f = fopen(path, "rb");
    size_t len;
    if (!f) return 0;
    len = fread(buf, 1, sizeof buf - 1, f);
    int whole = feof(f);
    fclose(f);
    buf[len] = 0;
    if (!whole) return 0;
    int crlf = strstr(buf, "\r\n") != NULL, last_nl = len && buf[len - 1] == '\n';
    if (!text_read(buf, path)) return 0;
    int p = preset_named("planks");
    if (p < 0 || fabsf(presets[p].through[0] - 0.355f) > 1e-4f || fabsf(presets[p].through[1] - 0.266f) > 1e-4f ||
        fabsf(presets[p].through[2] - 0.20f) > 1e-4f) { clear(); return 0; }
    const UwaMaterial *m = &presets[p];
    const char *e = crlf ? "\r\n" : "\n";
    f = fopen(path, "ab");
    if (!f) { RLOG_E("fx", "acoustics: cannot add to %s: %s", path, rlog_errno()); clear(); return -1; }
    int w = fprintf(f, "%s# plank doors quieter (added 2026-11-30 evening: -20 / -26 / -32 dB)%spreset planks absorb %g %g %g transmit %g %g %g",
                    last_nl ? "" : e, e, m->absorb[0], m->absorb[1], m->absorb[2], m->transmit[0], m->transmit[1], m->transmit[2]);
    if (m->step) w = w < 0 ? w : fprintf(f, " step %d", m->step);
    if (m->scatter >= 0) w = w < 0 ? w : fprintf(f, " scatter %g", m->scatter);
    if (m->echo >= 0) w = w < 0 ? w : fprintf(f, " echo %g", m->echo);
    w = w < 0 ? w : fprintf(f, " through 0.10 0.05 0.025%s", e);
    clear();
    if (fclose(f) != 0 || w < 0) { RLOG_E("fx", "acoustics: cannot add to %s: %s", path, rlog_errno()); return -1; }
    RLOG_I("fx", "acoustics: %s: the plank doors' \"through\" made quieter (2026-11-30 evening)", path);
    return 1;
}
int uwacmat_write_default(const char *datadir)
{
    char path[600], old[600];
    int r = 0;
    snprintf(path, sizeof path, "%s" ACMAT_SEP "acoustics.txt", datadir ? datadir : ".");
    snprintf(old, sizeof old, "%s" ACMAT_SEP "acoustics-2026-11-14.txt", datadir ? datadir : ".");
    {   /* the earlier table beside it, for the Esc menu's "Material table" (never written over) */
        FILE *f = fopen(old, "rb");
        if (f) fclose(f);
        else text_write(old, EARLIER_TEXT);
    }
    FILE *f = fopen(path, "rb");
    if (f) {
        fclose(f);
        /* (2026-11-19) still the earlier table word for word, never edited: the new one in its place (the earlier
           one is acoustics-2026-11-14.txt, just written or already there) */
        if (file_is(path, PREV_TEXT)) {   /* (2026-11-28) the 2026-11-19 table, never edited: the new one */
            r = text_write(path, DEFAULT_TEXT);
            if (r > 0) RLOG_I("fx", "acoustics: %s was the 2026-11-19 table: the new one (2026-11-30) written", path);
            return r;
        }
        if (file_is(path, PREV_1128_TEXT)) {   /* (2026-11-30) the 2026-11-28 table, never edited: the new one */
            r = text_write(path, DEFAULT_TEXT);
            if (r > 0) RLOG_I("fx", "acoustics: %s was the 2026-11-28 table: the new one (2026-11-30) written", path);
            return r;
        }
        {   /* (2026-11-30 evening) the morning's table, never edited: today's */
            const char *p1130 = prev_1130_text();
            if (p1130 && file_is(path, p1130)) {
                r = text_write(path, DEFAULT_TEXT);
                if (r > 0) RLOG_I("fx", "acoustics: %s was the morning's 2026-11-30 table: plank doors quieter", path);
                return r;
            }
        }
        if (!file_is(path, EARLIER_TEXT) || !file_is(old, EARLIER_TEXT)) {
            int a = puddle_add(path), b = rays_add(path), c = planks_fix(path);
            return a < 0 || b < 0 || c < 0 ? -1 : a > 0 || b > 0 || c > 0;
        }
        r = text_write(path, DEFAULT_TEXT);
        if (r > 0) RLOG_I("fx", "acoustics: %s was the earlier table: the new one (2026-11-28) written; the earlier one is %s", path, old);
        return r;
    }
    return text_write(path, DEFAULT_TEXT);
}

/* uwaudio.c: the game's sound effects placed in 3D over OpenAL Soft (uwaudio.h; the plan is
   docs\superpowers\plans\2026-11-12-fx-audio-and-visual.md). OpenAL Soft (LGPL 2.1) is never linked: soft_oal.dll
   is loaded from the folder given (the game's bin\) when fx_audio is 1, its functions taken by GetProcAddress;
   without it, or without a sound device, the module stays off with one log line and the game sounds as it always has.

   What plays is the game's choice: an effect event (fxevent.c, from SOUND.C's play_effect / play_effect_here) plays
   the effect at the place the game gave, with the original's own falloff (play_effect: the effect's full volume
   within a tile, nothing beyond six tiles, linear between, which is OpenAL's AL_LINEAR_DISTANCE_CLAMPED with
   reference 1 and maximum 6); nothing beyond six tiles, as the original plays nothing there; nothing when the game's
   effects are off (FX_MUTED). 32 sources, the listener at the camera.

   The sound is the Roland's own: each SOUNDS.DAT effect (timbre of bank 1 from SOUND\UW.MT, note, velocity,
   length) is rendered once by a Munt of our own (mt32emu.dll beside the game, the player's CM-32L ROMs in roms\;
   set up as UW's MT32MPU.ADV driver sets the unit up) into a mono OpenAL buffer, on a worker thread at start;
   OpenAL then places it. While an effect's buffer exists the game's own copy on the music driver is not played at all
   (SOUND.C fx_play through port_fx_control: uwaudio_taken; no note is sent, no channel taken from the music), so
   nothing plays twice; before it is rendered, or when
   Munt is not there, the effect plays as it always has. A data\sfx\NNN.wav (NNN the entry, three digits) still
   takes precedence when present (a pack of the user's own).

   Coordinates: ours are the renderer's (tiles; x east, y up, z north, a left-handed frame); OpenAL's are right-handed,
   so z is negated on the way in (the listener's right, at x up, then comes out east).

   Acoustics (fx_acoustics): "On" is OpenAL's EFX reverb and filters driven by our own rays (uwacoustic.c); "High"
   adds Steam Audio's echoes, and on headphones the sound itself, from uwsteam.c, played by one stereo stream.

   Threads: the window's (the whole API, uwaudio_event and the rest), Munt's rendering worker (mt_worker), and with
   Acoustics High on a sound card two of its own: the echoes' simulation (hi_sim_worker) and their feed
   (hi_feed_worker). They share only the Interlocked counters and flags marked so below.

   The log: lines through rlog with the tag "audio"; the "fx: ..." lines that tools\fxcheck.py and the scripts in
   work\ pick out by their start (fx: audio, fx: Roland, fx: HRTF, fx: al, fx: acoustics on / high / room / path)
   stay plain stderr lines, word for word.

   The checks (hidden runs, nothing heard on the machine): UWPORT_FX_LOOPBACK=FILE renders through OpenAL Soft's
   loopback device into that WAV (48 kHz stereo) as the run goes (uwaudio_pump), so a run can prove where a sound
   came out. */
#define WIN32_LEAN_AND_MEAN
#include "uwos.h"   /* windows.h on Windows */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdarg.h>
#include "uwaudio.h"
#include "uwsteam.h"
#include "uweax.h"   /* (2026-12-02: the classic EAX rooms, Reverb style) */
#include "uwlog.h"   /* (2026-12-03: the sound lines of Ctrl+L's log, uwlog_line) */
#include "uwnear.h"   /* (2026-11-29: the distance fall, the sound close by, the feet) */
#ifndef _WIN32
#include <dirent.h>   /* (uwaudio_heads) */
#endif
#include "rlog.h"

#ifndef FX_MUTED
#define FX_MUTED 0x100
#endif

/* OpenAL's names (al.h, alc.h, alext.h of OpenAL Soft 1.25.2: the values only, so nothing of it is needed to build) */
#define AL_SOURCE_RELATIVE 0x202
#define AL_POSITION 0x1004
#define AL_LOOPING 0x1007
#define AL_BUFFER 0x1009
#define AL_GAIN 0x100A
#define AL_ORIENTATION 0x100F
#define AL_SOURCE_STATE 0x1010
#define AL_PLAYING 0x1012
#define AL_REFERENCE_DISTANCE 0x1020
#define AL_ROLLOFF_FACTOR 0x1021
#define AL_MAX_DISTANCE 0x1023
#define AL_FORMAT_MONO8 0x1100
#define AL_FORMAT_MONO16 0x1101
#define AL_FORMAT_STEREO8 0x1102
#define AL_FORMAT_STEREO16 0x1103
#define AL_LINEAR_DISTANCE_CLAMPED 0xD004
#define ALC_FREQUENCY 0x1007
#define ALC_FORMAT_CHANNELS_SOFT 0x1990
#define ALC_FORMAT_TYPE_SOFT 0x1991
#define ALC_SHORT_SOFT 0x1402
#define ALC_STEREO_SOFT 0x1501
/* ALC_SOFT_HRTF: the head-related transfer function (front / back / above told apart on headphones, not left-right
   alone). Asked for outright (data\settings.txt fx_hrtf 1, the default): left to itself OpenAL Soft turns it on only
   when Windows reports headphones, so on most machines the effects would stay plain pan. fx_hrtf 0: off; 2: OpenAL's
   own choice. UWPORT_FX_HRTF for the checks. */
#define ALC_HRTF_SOFT 0x1992
#define ALC_HRTF_STATUS_SOFT 0x1993
#define ALC_HRTF_SPECIFIER_SOFT 0x1995
#define ALC_DONT_CARE_SOFT 0x0002
#define ALC_HRTF_DISABLED_SOFT 0x0000
#define ALC_HRTF_ENABLED_SOFT 0x0001

typedef void *(__cdecl *PFopen)(const char *);
typedef void *(__cdecl *PFctx)(void *, const int *);
typedef char (__cdecl *PFcur)(void *);
typedef void (__cdecl *PFvctx)(void *);
typedef char (__cdecl *PFclose)(void *);
typedef int (__cdecl *PFerr)(void);
typedef void (__cdecl *PFgen)(int, unsigned *);
typedef void (__cdecl *PFbufdata)(unsigned, int, const void *, int, int);
typedef void (__cdecl *PFsrci)(unsigned, int, int);
typedef void (__cdecl *PFsrcf)(unsigned, int, float);
typedef void (__cdecl *PFsrc3f)(unsigned, int, float, float, float);
typedef void (__cdecl *PFsrc)(unsigned);
typedef void (__cdecl *PFgetsrci)(unsigned, int, int *);
typedef void (__cdecl *PFl3f)(int, float, float, float);
typedef void (__cdecl *PFlfv)(int, const float *);
typedef void (__cdecl *PFlf)(int, float);
typedef void (__cdecl *PFdm)(int);
typedef void *(__cdecl *PFgetproc)(void *, const char *);
typedef char (__cdecl *PFisext)(void *, const char *);
typedef void (__cdecl *PFrender)(void *, void *, int);
typedef void (__cdecl *PFgetiv)(void *, int, int, int *);
typedef const char *(__cdecl *PFgetstr)(void *, int);

static struct {
    HMODULE dll;
    PFopen alcOpenDevice;
    PFctx alcCreateContext;
    PFcur alcMakeContextCurrent;
    PFvctx alcDestroyContext;
    PFclose alcCloseDevice;
    PFgetproc alcGetProcAddress;
    PFisext alcIsExtensionPresent;
    PFgetiv alcGetIntegerv;
    PFgetstr alcGetString;
    PFerr alGetError;
    PFgen alGenSources, alGenBuffers, alDeleteSources, alDeleteBuffers;
    PFbufdata alBufferData;
    PFsrci alSourcei;
    PFsrcf alSourcef;
    PFsrc3f alSource3f;
    PFsrc alSourcePlay, alSourceStop;
    PFgetsrci alGetSourcei;
    PFl3f alListener3f;
    PFlfv alListenerfv;
    PFlf alListenerf;
    PFdm alDistanceModel;
    PFrender render;              /* alcRenderSamplesSOFT (the loopback device: the checks) */
    void *(__cdecl *alGetProcAddress)(const char *);   /* (optional: the EFX functions' way in) */
    void (__cdecl *alSource3i)(unsigned, int, int, int, int);
    void (__cdecl *alSourceQueueBuffers)(unsigned, int, const unsigned *);     /* (optional: Acoustics High's stream) */
    void (__cdecl *alSourceUnqueueBuffers)(unsigned, int, unsigned *);
} A;

#define AL_MAX_GAIN 0x100E
#define FX_STOP 8                          /* portgame.h's: the game silenced the effect (kill_effect) */
#define NSRC 64                            /* OpenAL sources: the sounds at once (uwsteam.h UWST_VOICES as many) */
static void *dev, *ctx;
static int on;
static int hrtf_status = -1;       /* ALC_HRTF_STATUS_SOFT of the context made (-1: no context) */
static char hrtf_name[128];        /* ALC_HRTF_SPECIFIER_SOFT: the data set in use ("" none) */
static unsigned src[NSRC], src_used[NSRC], src_clock;
static int src_fx[NSRC];           /* the effect each source plays (-1 none), for FX_STOP */
static unsigned buf[256];          /* the samples, by SOUNDS.DAT entry: 0 not read yet */
static signed char buf_state[256]; /* 0 not tried, 1 a wav, 2 Munt's rendering, -1 no file and nothing rendered yet */
static char sfx_dir[MAX_PATH], steps_dir[MAX_PATH];   /* (steps_dir: our recorded footsteps, <data>\steps) */
/* Footsteps by the floor (fx_footsteps, on unless written 0; the Esc menu's "Footsteps by floor"): the game's
   two footstep effects (1 and 2: the two feet, alternating, of the player and of a creature alike) sound by what the floor there is made of
   (uwacmat.c's presets through the level the backend hands over): a data\sfx\NNN-<preset>.wav of the user's when
   there is one, else the Roland's own note moved by the preset's `step` semitones (a rendering of its own, asked of
   the worker as the velocities are; a floor that takes more than half the high band, a carpet, at half the
   velocity). Stone has step 0: the original's sound, untouched. When and whether a step sounds stays the game's. */
#define STEP_PRESETS 16                      /* the first sixteen presets can colour a step */
#define STEP_SLOT(fx, mat) (32 + ((fx) - 1) * STEP_PRESETS + (mat))   /* its renderings' place in rend[]: 32-63 */
static int footsteps = 1;
/* a first-play guess of a velocity's level from the base rendering's, until its own is made: the Roland's level goes
   about as the cube of the velocity (uwaudio_test's effect 4: 72 -> 609, 0x7F -> 3603) */
#define VEL_GAIN 3.0f
/* the pan of an effect played at the player (the two feet) as a share of the way to a side: 1 is the game's own
   (0x48 / 0x38: an eighth to a side, barely heard over headphones); data\settings.txt fx_feet_spread in percent
   (400: half way to a side; 0: the middle), UWPORT_FX_FEET for the checks */
static float feet_spread = 1.0f;
/* the hearing range, tiles (settings.txt fx_hear_range, the Esc menu's "Hearing range"): 6 is
   play_effect's own (nothing beyond dist 0x30); a longer one stretches its line: full within a tile, falling to
   nothing at the range. The walls' muffling and the way round corners go on as they are. */
static int hear_range = 6;
/* fx_hear_curve (2026-11-29, the Esc menu's "Distance fall"; 1 unless written 0): 1 Real, the fall of a sound in a
   stone corridor (uwnear_fall: full within a tile, -4.5 dB a doubling, a soft fade to nothing over the range's last
   quarter), its velocity by the cube root (the Roland's level goes as the cube); 0 Original, play_effect's line;
   (2026-12-01, the user's rat "too loud") 2 Physics: free field, 1/r, -6 dB a doubling: uwnear_fall to the power 4/3
   (d^-0.75 becomes d^-1; the soft fade to the range kept) */
static int hear_curve = 2;   /* (Physics the default since 2026-12-03) */
/* the footsteps' own level and their echoes' (settings.txt
   fx_step_volume and fx_step_echo, percentages, 80 and 50 unless written): effects 1 and 2 of anyone who steps. The
   echo's share is Acoustics High's (the voice's gain in uwsteam.c); the level scales both. */
static float step_vol = 0.8f, step_echo = 0.5f;
static float own_step_vol = 1.0f;   /* fx_own_step_volume, percent: the player's own steps on top of step_vol */
static int step_plain;             /* fx_step_plain: the player's own steps as the plain rendering */
static int feet_below = 1;         /* fx_feet_below: the player's own steps at the feet, under the ears (0: at ear height) */
/* fx_soft_floor_echo (2026-11-28, the Esc menu's "Soft floors echo less"; on unless written 0): a footstep on a soft
   floor (dirt, the straw bed, water: acoustics.txt's "echo", uwacmat_step_echo) sends that share of itself into the
   room's echoes, on top of fx_step_echo. A real step on dirt is a dull thud that hardly sets a room ringing. */
static int soft_echo = 1;
/* fx_step_recorded (2026-11-28, the Esc menu's "Footstep sounds": Recorded, on unless written 0): the two feet's steps
   (effects 1 and 2, anyone's) on a floor whose preset has recorded takes, <data>\steps\<preset>\01.wav, 02.wav, ...
   (mono 16-bit: tools\make_steps.py makes them from free packs, sounds\steps\SOURCES.txt and THIRD-PARTY-NOTICES.md
   say whose), instead of the Roland's step moved by the floor's note. Each step a take at random, never the one
   before, at one of three pitches (4% lower, as recorded, 4% higher); its loudness that of the original's step at the
   same velocity (rec_gain). A user's own sfx\NNN-<preset>.wav still comes first. */
#define REC_TAKES 16
#define REC_JIT 3
#define REC_NSETS 4
static int rec_on = 1;
typedef struct { signed char state; int n, last; unsigned buf[REC_TAKES][REC_JIT]; float loud[REC_TAKES]; unsigned char num[REC_TAKES]; } RecSet;   /* num: the take's NN */
static RecSet rec[STEP_PRESETS][REC_NSETS];   /* by preset and set; state 0 not tried, 1 there, -1 none */
/* (2026-11-29, the Esc menu's rows by floor: Stone steps, Dirt steps, ...) the sets of takes each floor's preset has:
   set 1 the preset folder's own NN.wav, the others its subfolders (tools\make_steps.py EXTRA); settings.txt
   fx_steps_<preset>: 0 the original's step on that floor, 1 to n a set (1 unless written). A preset not listed
   (wood, metal: no floor of the game is either) plays its folder's own takes. */
static const struct { const char *preset, *key, *dir[REC_NSETS], *name[REC_NSETS]; } REC_SETS[] = {
    {"stone",  "fx_steps_stone",  {"", "kenney", "fantozzi"}, {"congusbongus", "Kenney", "Fantozzi"}},
    {"rock",   "fx_steps_rock",   {"", "corsica"}, {"congusbongus (gravel)", "Corsica_S (gravel under snow)"}},
    {"marble", "fx_steps_marble", {"", "fantozzi"}, {"congusbongus (tiles)", "Fantozzi (stone)"}},
    {"dirt",   "fx_steps_dirt",   {"", "kenney", "fantozzi"}, {"congusbongus", "Kenney (grass)", "Fantozzi (sand)"}},
    {"water",  "fx_steps_water",  {""}, {"congusbongus"}},
    {"carpet", "fx_steps_carpet", {"kenney-grass", "", "kenney-snow"}, {"Kenney (grass)", "Kenney (carpet)", "Kenney (snow)"}},   /* (the user, 11-29: straw on a dirt floor sounds like grass; the default) */
};
#define REC_NROWS ((int)(sizeof REC_SETS / sizeof REC_SETS[0]))
#define REC_DFLT(r) ((r) == 5 ? 2 : 1)   /* a row's set when settings.txt has none (uwfront.c SOUND_DIALS 52-57) */
/* (2026-12-01) fx_soft_creature_steps, the Esc menu's "Small creatures step softly" (on unless written 0): a small,
   light critter's walking step (fxevent.c's small: the rats, whose step is effect 0xE, the Roland's hard tap) is a
   recorded take for its floor from the softest of that floor's sets (work\steps\step_measure.py: crest and attack
   below the stone boots'; PLAN-defaults-and-soft-steps.md), at SOFT_GAIN of a human step's level and a lighter
   pitch, drawn by a seed of its own (the humans' takes are drawn as before). Recorded takes only; Off, or no soft
   take for the floor: the step exactly as before. */
static int soft_on = 1;
/* (2026-12-02, the user: "my feet sound different on the same material as the rat") fx_soft_same_set, the Esc menu's
   "Small creatures: your floor sounds" (on unless written 0): the small creature's soft step is a take of the SAME set
   your own feet play on that floor (the floor's row: Stone steps, Marble steps, ...), every take of it, still at
   SOFT_GAIN and the lighter pitch. Off: the softest set of SOFT_SETS, as 2026-12-01. */
static int soft_same = 1;
/* (2026-12-03, the user: creatures sounded "too close", "on top of me"; sounds must be "where they really are in the
   world") fx_sound_heights, the Esc menu's "Sound heights" (on unless written 0): a creature's walking step sits at its
   feet (its own height in the level, fxevent.c's place 1), any other sound it makes (its death cry, its miss, a blow
   on it) at its head (its height + COMOBJ.DAT's, place 2); the ears stay at the player's eye. Until now every placed
   sound sat at the ears' height, so a step beside you counted as about 0.3 m away. A sound at the head is never
   nearer than 0.5 m for its loudness (VOICE_NEAR_M; the 25 cm floor stays for the rest). Off: every sound at ear
   height and the 25 cm floor, as before. Not in Original (Distance fall): that is the 1992 game's line. */
static int heights_on = 1;
#define VOICE_NEAR_M 0.5f
/* (2026-12-03, the user: "The creatures sound and foot steps shouldn't be louder than the players ... unless it is a
   huge creature like a golem") fx_creature_size, the Esc menu's "Creature size loudness" (on unless written 0): a
   creature's steps and its own sounds scaled by its COMOBJ.DAT mass (size_gain): the sound of a step goes with the
   energy of the foot's impact, which at a walking pace goes with the mass, and a sound's amplitude with the square
   root of its energy, so the gain is sqrt(mass / M). Every human-sized creature (40 to 100 stones: the player's 61,
   the humans', the mountain folk's, the trolls' lighter kin) is exactly 1, as loud as a person's step; lighter
   sqrt(m / 40), heavier sqrt(m / 100), clamped to 0.25..2 (-12..+6 dB): a giant rat (4 stones) 0.32 (-10 dB), a
   goblin (30) 0.87, a troll (130) 1.14, a dragon (200) 1.41, a golem (400) 2 (+6 dB). A spirit with no weight (under
   a stone: the ghosts and wisps) 1: it has no body to scale. The blows landing on a creature (effects 3, 4, 7, 8) are
   the weapon's sound and are left as they are. A small creature's soft step takes this gain in place of SOFT_GAIN.
   Off: as before. Not in Original. */
static int size_on = 1;
static float size_gain(int mass)
{
    float m = (float)mass / 10.0f, s;
    if (mass < 10) return 1.0f;
    s = m < 40.0f ? sqrtf(m / 40.0f) : m > 100.0f ? sqrtf(m / 100.0f) : 1.0f;
    return s < 0.25f ? 0.25f : s > 2.0f ? 2.0f : s;
}
#define SOFT_GAIN 0.5f
static const float soft_pitch[REC_JIT] = {1.08f, 1.12f, 1.16f};
static const struct { const char *preset; int set; unsigned takes; } SOFT_SETS[] = {   /* set: REC_SETS' dir index; takes: bit n take n + 1, 0 all */
    {"stone", 2, 0}, {"rock", 0, 0}, {"marble", 1, 0}, {"dirt", 0, 0}, {"water", 0, 1u << 2 | 1u << 4}, {"carpet", 2, 0},
};
#define SOFT_NSETS ((int)(sizeof SOFT_SETS / sizeof SOFT_SETS[0]))
static RecSet soft[STEP_PRESETS][REC_NSETS + 1];   /* [fmat][set]: a floor's set at the soft pitch; [REC_NSETS] SOFT_SETS' own */
static unsigned soft_seed = 0x2545F491u;
static int ev_feet;   /* the event being played sits at a creature's feet (Sound heights: uwaudio_event_from) */
static int ev_place;  /* ... where it was placed (1 feet, 2 head, 0 at ear height), for the sound line */
static float ev_dy, ev_sg = 1.0f;   /* ... its height against the ears (tiles) and its size's gain, for the sound line */
static int ev_soft;   /* the event being played is a soft step (uwaudio_event_who): it gets a footstep's level and echo */
static int rec_choice[REC_NROWS] = {1, 1, 1, 1, 1, 2};   /* (the straw bed: Kenney (carpet), the user's, since 2026-12-01) */
int uwaudio_step_rows(void) { return REC_NROWS; }
int uwaudio_step_sets(int row) { int n = 0; if (row < 0 || row >= REC_NROWS) return 0; while (n < REC_NSETS && REC_SETS[row].dir[n]) n++; return n; }
const char *uwaudio_step_set_name(int row, int v) { return row >= 0 && row < REC_NROWS && v >= 1 && v <= uwaudio_step_sets(row) ? REC_SETS[row].name[v - 1] : "Original"; }
const char *uwaudio_step_key(int row) { return row >= 0 && row < REC_NROWS ? REC_SETS[row].key : ""; }
static float rec_orig[3];        /* the loudness of the original's rendering of effects 1 and 2 at their own velocity, 0 not yet known */
static unsigned rec_seed = 0x9E3779B9u;
#define AL_DIRECT_CHANNELS_SOFT_ 0x1033
static unsigned step_buf[2 * STEP_PRESETS];  /* the user's NNN-<preset>.wav, by (effect - 1) * 16 + preset */
static signed char step_state[2 * STEP_PRESETS];   /* 0 not tried, 1 there, -1 none */
static unsigned long long wav_mask;   /* bit n: effect n has a data\sfx\NNN.wav of the user's */
static volatile LONG stand_down;   /* uwaudio_stand_down: the game's device is not the Roland */
static int wav_load(const char *path, unsigned *out);
static float lis[3];               /* the listener (ours) */
static float lis_yaw;              /* its facing: 0 north, east positive (radians) */
/* (2026-12-03) the sound lines of Ctrl+L's log: Ctrl+L on (uwaudio_sound_log) and the Esc row fx_sound_log On */
static volatile int snd_log_ctrl_l, snd_log_row = 1;
void uwaudio_sound_log(int on) { snd_log_ctrl_l = on != 0; }
static int snd_log_on(void)
{
    static int env = -1;   /* (the checks: UWPORT_SOUND_LOG=1 as if Ctrl+L were on) */
    if (env < 0) { const char *e = getenv("UWPORT_SOUND_LOG"); env = e && *e == '1'; }
    return (snd_log_ctrl_l || env) && snd_log_row;
}
static void snd_line(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void snd_line(const char *fmt, ...)
{
    char b[UWLOG_W];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    uwlog_line(b);
    RLOG_I("audio", "%s", b);
}
static float gain = 1.0f;          /* the menu's Sound volume */
/* our copy brought up to the game's own Roland mix (without it our effects come out far quieter than the game's
   own). A sound at the listener measured against the game's own
   mix (work\acoustics\levelcmp.py + levelsum.py, the same walk's footsteps): 2.15 x under it with plain stereo (the
   pan's spread over two ears), 5.2 x with Headphone 3D (the HRTF's own loss on top). On the listener's gain, so the
   reverb and Acoustics High's echoes keep their balance with the sound. */
#define MAKEUP_STEREO 2.15f
#define MAKEUP_HRTF 5.2f
/* The sound's dials: every number of the sound is a key of settings.txt with a row of the Esc menu (uwfront.c's SOUND_DIALS: the same keys and values as they come), read
   by tune_read at the start and whenever a row changes, heard at once. As they come, each is the number it was.
     fx_makeup_stereo 215, fx_makeup_hrtf 520   the makeup gains, percent
     acoustics_echo_level 5      Acoustics High: Steam Audio's echoes against the sound itself, percent (HI_LEVEL).
                                 5 straight to the ears is where 12 was with the stream through OpenAL's HRTF a
                                 second time (straight, 12 came out 2.6 times as strong: a footstep's echoes at RMS
                                 327 to 380 against the step's own 342 to 403, nearly all under 300 Hz:
                                 work\acoustics\steps16).
     fx_step_plain 0             1: the player's own footsteps as the plain Roland rendering: no floor's note, no
                                 echoes, no placing by HRTF, no muffling (the row to compare by ear)
     acoustics_echo_first 1      High: a new sound rings at once, with the listener's place's response (uwsteam.h uwst_ear)
     acoustics_echo_ms 1500      High: the longest ring (Steam Audio started again when it changes)
     acoustics_scatter 25        High: the share of a bounce that goes every way, percent
     acoustics_bounces 0         High: the bounces a ray is followed for; 0: as Echo detail says (8 / 16 / 32 / 64)
     acoustics_decay 100, acoustics_decay_hf 100, acoustics_decay_lf 100     On: the reverb's ring time and its high and
                                 low notes' share of it, percent of what the rays measure
     acoustics_refl_delay 100, acoustics_late_delay 100     On: the first echoes' and the late ring's delay, percent
     acoustics_reverb_gain 32    On: the reverb's own gain, percent
     acoustics_ease_ms 170       On: the reverb's time constant on the way to a new room (about a third of the change)
     acoustics_filter_ms 300     the muffling's time constant on the way to a new path
     acoustics_room_rays 64, acoustics_room_legs 12, acoustics_room_reach 16     the room probe (uwacoustic.h uwac_tune)
     acoustics_way_reach 12      the way round a corner, tiles
     acoustics_echo_ahead 4      High: blocks of echoes (10.7 ms each) kept queued ahead
     acoustics_echo_direct 1     High: the echoes' stream straight to the two ears (0: through OpenAL's own
                                 placing as well)
     acoustics_steam_direct 1    High, on headphones: the sound itself by Steam Audio (its binaural rendering), our
                                 OpenAL copy of it silent
     acoustics_steam_occlusion 1 ... and what the level lets through by Steam Audio's occlusion and transmission
                                 (0: by our rays)
     acoustics_direct_level 30   that sound's level, percent. Worked out, not heard: Steam Audio's HRTF measures at
                                 unity (work\acoustics\twinge\direct.c), the stream is played at the makeup's 5.2,
                                 and the game's own mix is 1.55 of a unity sound (750 against 482)
     acoustics_source_cm 50      the size of a sound's source for the occlusion's rays
     acoustics_steam_pathing 1   High, with the two above: a sound the level hides is heard along the ways Steam
                                 Audio's pathing finds through the level (uwsteam.h uwst_pathing), in place of our
                                 own way round a corner (acoustics_detour) for the sounds Steam Audio plays
     acoustics_path_level 100    those ways' level, percent of what the straight line lost
   (2026-11-19, the sound review: work\soundreview\REPORT-2026-11-19.md, docs\SOUND_RESEARCH.md)
     acoustics_echo_voices 8     High: the sounds with echoes at once (1-32); every sound is Steam Audio's itself
     acoustics_surround 1        High, on 4, 5.1 or 7.1 speakers: Steam Audio's stream mixed for all of them (0: the
                                 front two, as before); from the next start of the sound (hi_channels)
     acoustics_direct_thread 1   High: the muffling's and the paths' sums on a thread of their own (0: in the mixing)
     acoustics_steam_speakers 1  High, on speakers: the sound itself by Steam Audio too (panned), with its muffling
                                 and paths (0: OpenAL's on speakers, as before)
     acoustics_echo_order 1      High: the echoes' direction detail, 1 or 2 (from the next start of the echoes)
     acoustics_head 2            High, headphones: the head the sound is made for: 0 Steam Audio's own, N the Nth
                                 .sofa file in our data's hrtf folder (uwaudio_heads: KEMAR first; 2: KU100 head
                                 (SADIE II), the default since 2026-12-01; no such file: Steam Audio's own)
   (2026-11-29, uwnear.c: work\steps\RESEARCH-distance.md, RESEARCH-binaural.md)
     fx_hear_curve 1             the distance fall: 1 Real (uwnear_fall), 0 Original (play_effect's line)
     fx_close_louder 0           High: the sound itself (not its echoes) up to 3 x louder inside a tile (not your own)
     fx_close_by 3               High, headphones: the near field under 1 m, 0 off to 9 (Resonance Audio's gain)
     fx_feet_head 1              High, headphones: your own steps through the KEMAR head whatever Head shape says
     fx_feet_lower 1             High, headphones: your own steps -4 dB above 3 kHz (the torso's shadow)
     acoustics_scatter_by_mat 1  High: each material's own scattering (acoustics.txt "scatter"), else Wall roughness
     acoustics_materials 0       the material table: 0 acoustics.txt (the research's), 1 acoustics-2026-11-14.txt */
static struct {
    float makeup_stereo, makeup_hrtf, hi_level, decay, decay_hf, decay_lf, refl_delay, late_delay, reverb_gain, reverb_tc, filter_tc;
    int bounces, ahead, direct;
    int sdirect, socc;            /* the sound itself by Steam Audio; its occlusion and transmission (else ours) */
    float dlevel, src_m;          /* that sound's level against the stream's; the source's size, metres */
    int spath;                    /* Steam Audio's pathing ... */
    float plevel;                 /* ... and its level */
    int surround;                 /* Steam Audio's stream on every speaker of a surround set (acoustics_surround) */
} TU = {MAKEUP_STEREO, MAKEUP_HRTF, 0.05f, 1, 1, 1, 1, 1, 0.32f, 0.17f, 0.3f, 0, 4, 1, 1, 1, 0.30f, 0.5f, 1, 1.0f, 1};
/* UWPORT_FX_MAKEUP: the checks' own factor (tests\uwaudio_test.c's levels and reference were taken at 1) */
static float makeup(void)
{
    const char *e = getenv("UWPORT_FX_MAKEUP");
    if (e && *e) return (float)atof(e);
    return hrtf_status == 1 || hrtf_status == 4 ? TU.makeup_hrtf : TU.makeup_stereo;
}
/* the listener's gain: the menu's volume with the makeup */
static float listener_gain(void) { return gain * makeup(); }
static FILE *lbfile;               /* UWPORT_FX_LOOPBACK: the WAV the loopback device is rendered into */
static unsigned lbframes, lbrate;
static LARGE_INTEGER lbtime, lbfreq;
static char bin_dir[MAX_PATH];     /* where soft_oal.dll (and phonon.dll) are */
/* the samples behind our OpenAL buffers (mono, 16 bits), by the buffer's name: Acoustics High feeds a sound's
   own samples to Steam Audio's reflections. own: the copy is ours to free (a wav's; a rendering's is the Rend's). */
/* (the table grows: every new velocity is a rendering, and one past a table of fixed length would get no echoes and
   no placing by Steam Audio) */
static struct PcmOf { unsigned al; const short *pcm; int frames, rate, own; } *pcm_of;
static int npcm, pcm_cap;
static void pcm_keep(unsigned al, const short *pcm, int frames, int rate, int copy)
{
    if (frames <= 0) return;
    if (npcm >= pcm_cap) {
        struct PcmOf *t = realloc(pcm_of, sizeof *t * (size_t)(pcm_cap ? pcm_cap * 2 : 256));
        if (!t) {
            static int said;
            if (!said++) RLOG_E("audio", "out of memory (%zu bytes): new sounds get no echoes or placing by Steam Audio", sizeof *t * (size_t)(pcm_cap ? pcm_cap * 2 : 256));
            return;
        }
        pcm_of = t, pcm_cap = pcm_cap ? pcm_cap * 2 : 256;
    }
    if (copy) {
        short *c = malloc(sizeof *c * (size_t)frames);
        if (!c) {
            static int said;
            if (!said++) RLOG_E("audio", "out of memory (%zu bytes): a sound gets no echoes or placing by Steam Audio", sizeof *c * (size_t)frames);
            return;
        }
        memcpy(c, pcm, sizeof *c * (size_t)frames), pcm = c;
    }
    pcm_of[npcm].al = al, pcm_of[npcm].pcm = pcm, pcm_of[npcm].frames = frames, pcm_of[npcm].rate = rate, pcm_of[npcm++].own = copy;
}
/* the samples table emptied (the copies that are ours freed) */
static void pcm_forget(void)
{
    for (int i = 0; i < npcm; i++) if (pcm_of[i].own) free((void *)pcm_of[i].pcm);
    npcm = 0;
}

/* a plain step's buffer (fx_step_plain): the rendering's samples on both channels of a stereo buffer, which OpenAL
   plays straight to the output with AL_DIRECT_CHANNELS_SOFT (a mono source is always placed, through the HRTF when
   that is on: measured, work\acoustics\steps16, the step's share under 300 Hz 88 % plain and 44 % placed) */
static struct { unsigned mono, stereo; } plain_of[64];
static int nplain;
static unsigned plain_stereo(unsigned al);

/* --- the Roland effects rendered by Munt (mt32emu.dll beside the game) --------------------------------------------- */
typedef void *mt_ctx;
static struct {
    HMODULE dll;
    mt_ctx (__cdecl *mt32emu_create_context)(void *, void *);
    int (__cdecl *mt32emu_add_rom_file)(mt_ctx, const char *);
    int (__cdecl *mt32emu_open_synth)(mt_ctx);
    void (__cdecl *mt32emu_close_synth)(mt_ctx);
    void (__cdecl *mt32emu_free_context)(mt_ctx);
    int (__cdecl *mt32emu_play_msg_now)(mt_ctx, unsigned);
    int (__cdecl *mt32emu_play_sysex_now)(mt_ctx, const unsigned char *, unsigned);
    void (__cdecl *mt32emu_render_bit16s)(mt_ctx, short *, unsigned);
    unsigned (__cdecl *mt32emu_get_actual_stereo_output_samplerate)(mt_ctx);
    void (__cdecl *mt32emu_set_stereo_output_samplerate)(mt_ctx, double);   /* (optional) */
    mt_ctx ctx;
    unsigned rate;
    int dry;                            /* the renderings without the Roland's own reverb (fx_roland_reverb) */
    unsigned char sounds[1 + 64 * 5];   /* SOUND\SOUNDS.DAT: the count, then 5 bytes an effect */
    int nsounds;
    unsigned char *mt;                  /* SOUND\UW.MT: the global timbre library (bank 1: the effects' timbres) */
    long mtlen;
    volatile LONG64 ready;              /* bit n: effect n rendered at its own velocity (the worker's, read by the window's thread) */
    HANDLE thread, asked;               /* the worker; a semaphore it waits on for renderings asked for */
    volatile LONG quit;
} M;

/* the renderings, by effect and the note's velocity (the game's velocity is the SOUNDS.DAT one plus the caller's, a
   blow's rising with its damage, so one rendering an effect would be too quiet for a hard hit): the effect's
   own velocity at start, then those of the fight sounds 3 and 4 that a blow can give (base + 4k, and 0x7F), the rest
   as the game asks for them (the first play of a new velocity uses the base rendering louder or softer by a guess,
   the exact one from then on) */
typedef struct {
    short *pcm;                         /* mono, M.rate a second (the worker's) */
    int frames;
    volatile LONG state;                /* 0 none, 1 asked, 2 rendered */
    unsigned albuf;                     /* its OpenAL buffer once made (the window's thread), 0 none */
} Rend;
static Rend rend[64][128];
#define ASK_RING 64
static volatile LONG ask_fx[ASK_RING], ask_vel[ASK_RING];   /* the window's thread writes, the worker reads */
static volatile LONG ask_head, ask_tail;

/* a Roland DT1 message to address a, b, c with its checksum (as the runtime's mt32.c send_sysex_msg) */
static void mt_sysex(unsigned a, unsigned b, unsigned c, const unsigned char *data, unsigned size)
{
    unsigned char m[300];
    unsigned sum = (a & 0xFF) + (b & 0xFF) + (c & 0xFF), n = 0;
    if (size > 256) return;
    m[n++] = 0xF0, m[n++] = 0x41, m[n++] = 0x10, m[n++] = 0x16, m[n++] = 0x12;
    m[n++] = (unsigned char)a, m[n++] = (unsigned char)b, m[n++] = (unsigned char)c;
    for (unsigned i = 0; i < size; i++) sum += data[i], m[n++] = data[i];
    m[n++] = (unsigned char)((0x80 - (sum & 0x7F)) & 0x7F);
    m[n++] = 0xF7;
    M.mt32emu_play_sysex_now(M.ctx, m, n);
}
static void mt_msg(unsigned status, unsigned d1, unsigned d2) { M.mt32emu_play_msg_now(M.ctx, status | d1 << 8 | d2 << 16); }

/* the timbre of bank 1, patch p from UW.MT (SOUND.C load_global_timbre: 6-byte entries bank, patch, offset to the
   end mark bank 0xFF; the timbre starts with its own length word), installed in memory timbre slot (the runtime's
   mt32.c install_timbre: 14 common bytes, then four partials of 58) and made patch `patch` (timbre group 2) */
static int mt_install(int slot, int p, int patch)
{
    long i = 0, off;
    unsigned len, dest = (unsigned)slot << 1;
    const unsigned char *t;
    unsigned char v[2] = {2, (unsigned char)slot};
    for (;; i += 6) {   /* struct GtlHdr: patch, bank (0xFF ends the directory), offset */
        if (i + 6 > M.mtlen || M.mt[i + 1] == 0xFF) return 0;
        if (M.mt[i] == p && M.mt[i + 1] == 1) break;
    }
    off = M.mt[i + 2] | M.mt[i + 3] << 8 | M.mt[i + 4] << 16 | (long)M.mt[i + 5] << 24;
    if (off < 0 || off + 2 > M.mtlen) return 0;
    len = M.mt[off] | M.mt[off + 1] << 8;
    if (len < 2 + 0x0E + 4 * 0x3A || off + (long)len > M.mtlen) return 0;
    t = M.mt + off + 2;
    mt_sysex(8, dest, 0x00, t, 0x0E), t += 0x0E;
    mt_sysex(8, dest, 0x0E, t, 0x3A), t += 0x3A;
    mt_sysex(8, dest, 0x48, t, 0x3A), t += 0x3A;
    mt_sysex(8, dest + 1, 0x02, t, 0x3A), t += 0x3A;
    mt_sysex(8, dest + 1, 0x3C, t, 0x3A);
    mt_sysex(5, (unsigned)(patch << 3) >> 7, (patch << 3) & 0x7F, v, 2);   /* patch memory: timbre group 2, number slot */
    return 1;
}

/* effect n (SOUNDS.DAT: timbre, note, velocity, length in 1/256 s) rendered to mono: the note held for its length
   (fx_play's timer at 16 Hz: length / 16 ticks), then let go and the release rendered until the output is quiet
   (4 s at most). Channel 1 (part 1 after the driver's channel map), pan centred, volume and expression full: the
   place and the distance are OpenAL's */
static int mt_render_as(int slot, int n, int vel, int shift)
{
    const unsigned char *e = M.sounds + 1 + n * 5;
    unsigned len = e[3] << 8 | e[4];
    unsigned hold = (unsigned)((double)(len == 0xFFFF ? 30 * 256 : len) / 256.0 * M.rate), cap = M.rate * 34, done = 0;
    short *mono = NULL, blk[1024 * 2];
    int quiet = 0;
    Rend *r = &rend[slot][vel & 0x7F];
    int note = e[1] + shift;
    note = note < 0 ? 0 : note > 127 ? 127 : note;
    if (r->state == 2) return 1;
    if (!mt_install(n, e[0], n)) return 0;
    if (hold > M.rate * 30) hold = M.rate * 30;
    if (!(mono = malloc(cap * sizeof *mono))) {
        static int said;   /* (the worker's alone) */
        if (!said++) RLOG_E("audio", "out of memory (%zu bytes) for a Roland rendering", (size_t)cap * sizeof *mono);
        return 0;
    }
    mt_msg(0xC1, (unsigned)n, 0);
    mt_msg(0xB1, 0x79, 0), mt_msg(0xB1, 7, 0x7F), mt_msg(0xB1, 0x0B, 0x7F), mt_msg(0xB1, 0x0A, 0x40);
    mt_msg(0x91, (unsigned)note, (unsigned)(vel & 0x7F));
    while (done < cap && !M.quit) {
        unsigned k = 1024, peak = 0;
        if (done < hold && hold - done < k) k = hold - done;
        if (cap - done < k) k = cap - done;   /* (2026-12-04, w1fix) the last block kept inside mono: a 30 s hold
                                                 and a 4 s release that never goes quiet end past 34 s by part of one */
        if (done == hold) mt_msg(0x81, (unsigned)note, 0);
        M.mt32emu_render_bit16s(M.ctx, blk, k);
        for (unsigned i = 0; i < k; i++) {
            int v = ((int)blk[2 * i] + blk[2 * i + 1]) / 2, a = v < 0 ? -v : v;
            mono[done + i] = (short)v;
            if ((unsigned)a > peak) peak = (unsigned)a;
        }
        done += k;
        if (done > hold) {
            quiet = peak < 8 ? quiet + 1 : 0;
            if (quiet >= 3 || done - hold > M.rate * 4) break;
        }
    }
    mt_msg(0xB1, 0x7B, 0);   /* all notes off, whatever was left */
    if (M.quit) { free(mono); return 0; }
    {   /* (cut to its length: the buffer was made for 34 s, some 2 to 3 MB) */
        short *t = realloc(mono, sizeof *mono * (size_t)(done ? done : 1));
        if (t) mono = t;
    }
    r->pcm = mono, r->frames = (int)done;
    InterlockedExchange(&r->state, 2);
    return 1;
}
static int mt_render(int n, int vel) { return mt_render_as(n, n, vel, 0); }
/* a footstep by its floor: slot 32 + (effect - 1) * 16 + preset, the effect's note moved by the preset's step */
static int mt_render_step(int slot, int vel)
{
    int n = 1 + (slot - 32) / STEP_PRESETS;
    const UwaMaterial *m = uwacmat_get((slot - 32) % STEP_PRESETS);
    return m && n < M.nsounds ? mt_render_as(slot, n, vel, m->step) : 0;
}

/* Munt's worker thread: every effect at its own velocity, then the blows' louder ones, then whatever the window's
   thread asks for (rend_ask's ring, woken by M.asked) until M.quit */
static DWORD WINAPI mt_worker(LPVOID p)
{
    (void)p;
    for (int n = 0; n < M.nsounds && !M.quit; n++)   /* each effect at its own velocity: the usual case */
        if (mt_render(n, M.sounds[1 + n * 5 + 2])) InterlockedOr64(&M.ready, (LONG64)1 << n);
        else if (!M.quit) fprintf(stderr, "fx: Roland effect %d not rendered\n", n);
    for (int n = 3; n <= 4 && n < M.nsounds && !M.quit; n++) {   /* the blows (COMBAT.C: sounds 3 and 4 at damage * 4 louder) */
        int base = M.sounds[1 + n * 5 + 2];
        for (int v = base + 4; v < 0x7F && !M.quit; v += 4) mt_render(n, v);
        if (!M.quit) mt_render(n, 0x7F);
    }
    while (!M.quit) {   /* then whatever the game asks for */
        WaitForSingleObject(M.asked, 200);
        while (!M.quit && ask_tail != ask_head) {
            LONG i = ask_tail % ASK_RING, fx = ask_fx[i], vel = ask_vel[i];
            InterlockedIncrement(&ask_tail);
            if (fx >= 32 && fx < 64) mt_render_step((int)fx, (int)vel);
            else if (fx >= 0 && fx < M.nsounds) mt_render((int)fx, (int)vel);
        }
    }
    return 0;
}

/* a whole file of at most `most` bytes into *out (malloc'd, the caller's to free); 0 when it is not there or not read */
static int read_file(const char *path, unsigned char **out, long *len, long most)
{
    FILE *f = fopen(path, "rb");
    long n;
    if (!f) return 0;
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    if (n <= 0 || n > most || !(*out = malloc((size_t)n))) {
        if (n > 0 && n <= most) RLOG_E("audio", "out of memory (%ld bytes) for %s", n, path);
        else RLOG_W("audio", "%s: %ld bytes, not 1 to %ld (not taken)", path, n, most);
        fclose(f);
        return 0;
    }
    *len = (long)fread(*out, 1, (size_t)n, f);
    if (*len != n) RLOG_W("audio", "%s: read %ld of %ld bytes: %s", path, *len, n, rlog_errno());
    fclose(f);
    return *len == n;
}

/* The game's own folder (uwaudio_game_dir, the front end's before uwaudio_init). The game's files are not
   extracted onto the disk, so data\sound\sounds.dat and uw.mt (plain copies of the game's
   SOUND\SOUNDS.DAT and UW.MT) may not be there: the game's own are read then, the folder and the name in either case. */
static char game_dir_set[1024];
void uwaudio_game_dir(const char *dir) { snprintf(game_dir_set, sizeof game_dir_set, "%s", dir ? dir : ""); }
static int read_game_sound(const char *upper, const char *lower, unsigned char **out, long *len, long most)
{
    static const char *const dirs[2] = { "SOUND", "sound" };
    char p[1100];
    int d, k;
    if (!game_dir_set[0]) return 0;
    for (d = 0; d < 2; d++)
        for (k = 0; k < 2; k++) {
            snprintf(p, sizeof p, "%s" UWOS_SEP "%s" UWOS_SEP "%s", game_dir_set, dirs[d], k ? lower : upper);
            if (read_file(p, out, len, most)) return 1;
        }
    return 0;
}

/* Munt opened as UW's MT32MPU.ADV opens the unit (the runtime's mt32.c reset_synth / init_synth: the channel map,
   the partial reserve, the reverb) and the rendering started; 0 (with the reason logged) leaves the effects to the
   music driver as before */
static int setting_get(const char *datadir, const char *key, int dflt);
static int mt_start(const char *datadir)
{
    static const unsigned char part_chans[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9}, part_rsv[9] = {3, 4, 3, 4, 3, 4, 3, 4, 4},
                               init_reverb[3] = {0, 3, 2}, dry_reverb[3] = {0, 3, 0}, master_vol = 90;
    char base[MAX_PATH], p[MAX_PATH];
    const char *why = NULL, *e = getenv("UWPORT_FX_ROLAND");
    unsigned char *sd = NULL;
    long sdlen = 0, bl;
    if (e && *e && !atoi(e)) return 0;   /* (the checks: the wav path alone) */
    snprintf(base, sizeof base, "%s", datadir ? datadir : ".");
    bl = (long)strlen(base);
    while (bl > 0 && base[bl - 1] != '\\' && base[bl - 1] != '/') bl--;
    base[bl] = 0;   /* the game's folder: data\'s parent */
    snprintf(p, sizeof p, "%s" UWOS_LIB_MT32EMU, base);
    if (!(M.dll = LoadLibraryExA(p, NULL, LOAD_WITH_ALTERED_SEARCH_PATH))) why = "no mt32emu.dll";
#define GET(n) (why || (*(FARPROC *)&M.n = GetProcAddress(M.dll, #n)) != NULL || (why = "mt32emu.dll lacks " #n))
    GET(mt32emu_create_context), GET(mt32emu_add_rom_file), GET(mt32emu_open_synth), GET(mt32emu_close_synth);
    GET(mt32emu_free_context), GET(mt32emu_play_msg_now), GET(mt32emu_play_sysex_now), GET(mt32emu_render_bit16s);
    GET(mt32emu_get_actual_stereo_output_samplerate);
#undef GET
    if (!why) *(FARPROC *)&M.mt32emu_set_stereo_output_samplerate = GetProcAddress(M.dll, "mt32emu_set_stereo_output_samplerate");
    if (!why) {
        snprintf(p, sizeof p, "%s" UWOS_SEP "sound" UWOS_SEP "sounds.dat", datadir ? datadir : ".");
        if (!read_file(p, &sd, &sdlen, sizeof M.sounds) && !read_game_sound("SOUNDS.DAT", "sounds.dat", &sd, &sdlen, sizeof M.sounds)) why = "no SOUND\\SOUNDS.DAT";
        else if (sdlen < 1 || 1 + sd[0] * 5 > sdlen) why = "no SOUND\\SOUNDS.DAT";
        else memcpy(M.sounds, sd, (size_t)sdlen), M.nsounds = sd[0] > 64 ? 64 : sd[0];
        free(sd);
    }
    if (!why) {
        snprintf(p, sizeof p, "%s" UWOS_SEP "sound" UWOS_SEP "uw.mt", datadir ? datadir : ".");
        if (!read_file(p, &M.mt, &M.mtlen, 1 << 20) && !read_game_sound("UW.MT", "uw.mt", &M.mt, &M.mtlen, 1 << 20)) why = "no SOUND\\UW.MT";
    }
    if (!why) {
        M.ctx = M.mt32emu_create_context(NULL, NULL);
        if (!M.ctx) RLOG_E("audio", "Munt made no context (mt32emu_create_context)");
        snprintf(p, sizeof p, "%sroms" UWOS_SEP "cm32l_ctrl_1_02.rom", base);
        int r1 = M.mt32emu_add_rom_file(M.ctx, p);
        snprintf(p, sizeof p, "%sroms" UWOS_SEP "cm32l_pcm.rom", base);
        int r2 = M.mt32emu_add_rom_file(M.ctx, p);
        if (r1 < 0 || r2 < 0) why = "no roms\\cm32l_ctrl_1_02.rom + cm32l_pcm.rom";
        else {
            /* (as Exhume's audio.c mt_open: the emulator is asked for the output's own rate, its own resampler
               doing it, not the unit's 32 kHz with a straight-line resampling in uwsteam.c and OpenAL's after it) */
            if (M.mt32emu_set_stereo_output_samplerate) M.mt32emu_set_stereo_output_samplerate(M.ctx, 48000.0);
            if (M.mt32emu_open_synth(M.ctx) != 0) why = "Munt did not open";
        }
    }
    if (why) {
        fprintf(stderr, "fx: Roland effects off (%s): the music driver plays them\n", why);
        if (M.ctx) M.mt32emu_free_context(M.ctx), M.ctx = NULL;
        if (M.dll) FreeLibrary(M.dll), M.dll = NULL;
        free(M.mt), M.mt = NULL, M.mtlen = 0, M.nsounds = 0;
        return 0;
    }
    M.rate = M.mt32emu_get_actual_stereo_output_samplerate(M.ctx);
    mt_sysex(0x7F, 0, 0, part_chans, 1);          /* reset */
    mt_sysex(0x10, 0, 0x0D, part_chans, 9);       /* the channel map */
    mt_sysex(0x10, 0, 0x04, part_rsv, 9);         /* the partial reserve */
    {   /* The Roland's own reverb: the driver sets a small room on every note (mode 0, time 3,
           level 2), and with the acoustics on the real room's echo would be made of a sound that already carried
           one, its tail muffled and placed as if it were the sound. fx_roland_reverb (the Esc menu's "Roland's own
           reverb"): 0 never, 1 always, 2 as it comes: none while the acoustics are on, the original's without them. */
        const char *ae = getenv("UWPORT_FX_ACOUSTICS"), *re = getenv("UWPORT_FX_ROLAND_REVERB");
        int rv = re && *re ? atoi(re) : setting_get(datadir, "fx_roland_reverb", 2);
        int ac = ae && *ae ? atoi(ae) : setting_get(datadir, "fx_acoustics", 2);
        M.dry = rv == 0 || (rv != 1 && ac != 0);
    }
    mt_sysex(0x10, 0, 0x01, M.dry ? dry_reverb : init_reverb, 3);      /* the reverb */
    mt_sysex(0x10, 0, 0x16, &master_vol, 1);      /* the master volume (the driver's "avoid MT-32 distortion") */
    M.ready = 0, M.quit = 0;
    ask_head = ask_tail = 0;
    if (!M.asked) M.asked = CreateSemaphoreA(NULL, 0, ASK_RING, NULL);
    if (!M.asked) RLOG_E("audio", "no semaphore for the Roland worker: renderings asked for wait for its 200 ms round");
    M.thread = CreateThread(NULL, 1 << 20, mt_worker, NULL, 0, NULL);
    if (!M.thread) { fprintf(stderr, "fx: Roland effects off (no thread)\n"); return 0; }
    fprintf(stderr, "fx: Roland effects rendered by Munt (%d effects, %u Hz, %s)\n", M.nsounds, M.rate,
            M.dry ? "without the Roland's own reverb" : "with the Roland's own reverb");
    return 1;
}

/* the worker stopped and waited for, every rendering freed, Munt closed */
static void mt_stop(void)
{
    if (M.thread) {
        InterlockedExchange(&M.quit, 1);
        if (M.asked) ReleaseSemaphore(M.asked, 1, NULL);
        if (WaitForSingleObject(M.thread, 30000) != WAIT_OBJECT_0) RLOG_W("audio", "the Roland worker did not end in 30 s");
        CloseHandle(M.thread), M.thread = NULL;
    }
    for (int i = 0; i < 64; i++)
        for (int v = 0; v < 128; v++) free(rend[i][v].pcm), rend[i][v].pcm = NULL, rend[i][v].frames = 0, rend[i][v].state = 0;
    M.ready = 0;
    if (M.ctx) M.mt32emu_close_synth(M.ctx), M.mt32emu_free_context(M.ctx), M.ctx = NULL;
    if (M.dll) FreeLibrary(M.dll), M.dll = NULL;
    free(M.mt), M.mt = NULL, M.mtlen = 0, M.nsounds = 0;
}

/* UWPORT_SETTINGS_LOG=1 (the checks: PLAN-defaults-and-soft-steps.md A1): each key's value as first read, once,
   "settings: audio KEY VALUE (file|default)" on stderr */
static void setting_log(const char *key, double val, int from_file)
{
    static int on = -1, n;
    static char seen[400][48];
    if (on < 0) { const char *e = getenv("UWPORT_SETTINGS_LOG"); on = e && *e == '1'; }
    if (!on) return;
    for (int i = 0; i < n; i++) if (!strcmp(seen[i], key)) return;
    if (n < 400) snprintf(seen[n++], sizeof seen[0], "%s", key);
    fprintf(stderr, "settings: audio %s %g (%s)\n", key, val, from_file ? "file" : "default");
}
/* settings.txt's key as its text in out (the last line with it wins): 1 found, 0 not there. (2026-12-04, w1fix) Then
   UWVIEW_SETTINGS=FILE over it when set, as the renderer reads its own rows (src\uwview.c read_settings): a check's
   options there, its writes there too (uwfront.c fx_setting_save) */
static int setting_text(const char *datadir, const char *key, char out[64])
{
    char p[MAX_PATH], line[256], k[64], v[64];
    const char *e = getenv("UWVIEW_SETTINGS");
    int got = 0;
    FILE *f;
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 0) snprintf(p, sizeof p, "%s" UWOS_SEP "settings.txt", datadir ? datadir : ".");
        else if (e && *e) snprintf(p, sizeof p, "%s", e);
        else break;
        if ((f = fopen(p, "r")) != NULL) {
            while (fgets(line, sizeof line, f))
                if (sscanf(line, "%63s %63s", k, v) == 2 && !strcmp(k, key)) memcpy(out, v, sizeof v), got = 1;
            fclose(f);
        } else if (errno != ENOENT) {
            static _Atomic int said;
            if (!said++) RLOG_W("audio", "cannot read %s: %s (the sound's settings as they come)", p, rlog_errno());
        }
    }
    return got;
}
/* settings.txt's key as a whole number (the last line with it wins), dflt without one; the checks' environment
   variables over fx_audio, fx_pan_fix and fx_hrtf */
static int setting_get(const char *datadir, const char *key, int dflt)
{
    char v[64];
    int val = dflt, got = setting_text(datadir, key, v);
    const char *e;
    if (got) val = atoi(v);
    /* UWPORT_FX_AUDIO=0 / 1, UWPORT_FX_PANFIX=0 / 1 (the checks): whatever the settings say */
    if (!strcmp(key, "fx_audio") && (e = getenv("UWPORT_FX_AUDIO")) != NULL && *e) val = atoi(e);
    if (!strcmp(key, "fx_pan_fix") && (e = getenv("UWPORT_FX_PANFIX")) != NULL && *e) val = atoi(e);
    if (!strcmp(key, "fx_hrtf") && (e = getenv("UWPORT_FX_HRTF")) != NULL && *e) val = atoi(e);
    setting_log(key, val, got);
    return val;
}

/* the context's attributes: HRTF as fx_hrtf says (1 on, the default; 0 off; else OpenAL's choice), then the caller's
   (the loopback's format; NULL none); into attrs (room for 16), returned for alcCreateContext */
static int *context_attrs(const char *datadir, const int *more, int *attrs)
{
    int h = uwaudio_setting(datadir, "fx_hrtf", 1), n = 0;
    /* OpenAL Soft's output limiter, the Esc menu's "Loudness limiter" (fx_limiter, On by
       default; UWPORT_FX_LIMITER=0/1 for the checks). Left to OpenAL it is off on a device that takes float samples, as
       many speakers do (work\soundprobe\alquery.py: limiter 0): the effects at the makeup's 5.2 that add up past
       full scale are then cut flat by Windows at the device, heard as crackle. The limiter turns the whole down for
       the moment instead, and does nothing below full scale. */
    const char *le = getenv("UWPORT_FX_LIMITER");
    int lim = le && *le ? atoi(le) != 0 : uwaudio_setting(datadir, "fx_limiter", 1) != 0;
    attrs[n++] = ALC_HRTF_SOFT, attrs[n++] = h == 1 ? 1 : h == 0 ? 0 : ALC_DONT_CARE_SOFT;
    attrs[n++] = 0x199A /* ALC_OUTPUT_LIMITER_SOFT */, attrs[n++] = lim;
    /* (2026-11-30, the user: "it needs to default to headset setup") fx_headphones 1 (as it comes): the output asked
       for as stereo for headphones, ALC_OUTPUT_MODE_SOFT = ALC_STEREO_HRTF_SOFT (OpenAL Soft 1.23 on), even when the
       device says it is 4, 5.1 or 7.1 speakers: many headsets do (their own virtual surround), and OpenAL Soft then
       turned the HRTF off ("unsupported by the output format") and Steam Audio's sound went out for speakers, with no
       head. 0: the device's own layout, as before. Not for the checks' loopback (its format is the caller's). */
    if (h == 1 && !more && dev && A.alcIsExtensionPresent && A.alcIsExtensionPresent(dev, "ALC_SOFT_output_mode") &&
        uwaudio_setting(datadir, "fx_headphones", 1) != 0)
        attrs[n++] = 0x19AC /* ALC_OUTPUT_MODE_SOFT */, attrs[n++] = 0x19B2 /* ALC_STEREO_HRTF_SOFT */;
    for (; more && *more && n < 14; more += 2) attrs[n++] = more[0], attrs[n++] = more[1];
    attrs[n] = 0;
    return attrs;
}

/* what the device made of it: hrtf_status / hrtf_name, and one log line */
static void hrtf_read(void)
{
    static const char *const st[] = {"off", "on", "denied by the device's configuration", "required by the device's configuration",
                                     "on (headphones detected)", "unsupported by the output format"};
    const char *s;
    int v = 0;
    hrtf_status = -1, hrtf_name[0] = 0;
    if (!dev || !A.alcGetIntegerv || !A.alcIsExtensionPresent(dev, "ALC_SOFT_HRTF")) {
        fprintf(stderr, "fx: HRTF unavailable (no ALC_SOFT_HRTF)\n");
        return;
    }
    A.alcGetIntegerv(dev, ALC_HRTF_STATUS_SOFT, 1, &v);
    hrtf_status = v;
    if (A.alcGetString && (s = A.alcGetString(dev, ALC_HRTF_SPECIFIER_SOFT)) != NULL) snprintf(hrtf_name, sizeof hrtf_name, "%s", s);
    fprintf(stderr, "fx: HRTF %s%s%s%s\n", v >= 0 && v < 6 ? st[v] : "?", hrtf_name[0] ? " (" : "", hrtf_name, hrtf_name[0] ? ")" : "");
    {   /* what the device made of the limiter (context_attrs) */
        int lim = -1;
        A.alcGetIntegerv(dev, 0x199A /* ALC_OUTPUT_LIMITER_SOFT */, 1, &lim);
        RLOG_I("audio", "loudness limiter %s", lim == 1 ? "on" : lim == 0 ? "off" : "unknown");
    }
    if (on) {   /* the makeup follows what the device made of HRTF */
        A.alListenerf(AL_GAIN, listener_gain());
        RLOG_I("audio", "makeup gain %.2f (to the game's own mix)", makeup());
    }
}

int uwaudio_hrtf(void) { return hrtf_status; }
const char *uwaudio_hrtf_name(void) { return hrtf_name; }
static int setting_on(const char *datadir, const char *key) { return setting_get(datadir, key, 0); }
int uwaudio_setting(const char *datadir, const char *key, int dflt) { return setting_get(datadir, key, dflt); }

/* soft_oal.dll loaded and its functions taken (the acoustics' few optional ones may be missing); 0 without it */
static int load_dll(const char *bindir)
{
    char p[MAX_PATH];
    const char *e = getenv("UWPORT_FX_BIN");   /* (the checks: another folder for soft_oal.dll) */
    snprintf(p, sizeof p, "%s" UWOS_SEP UWOS_LIB_OPENAL, e && *e ? e : bindir ? bindir : ".");
    snprintf(bin_dir, sizeof bin_dir, "%s", bindir ? bindir : ".");   /* (phonon.dll's place too: the game's own bin\) */
    if (!uwos_lib_findable(p)) return 0;   /* (elsewhere: beside the path or by its bare name) */
    A.dll = LoadLibraryExA(p, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!A.dll) { RLOG_W("audio", "%s is there but did not load", p); return 0; }
#define GET(n) (*(FARPROC *)&A.n = GetProcAddress(A.dll, #n)) != NULL
    if (!(GET(alcOpenDevice) && GET(alcCreateContext) && GET(alcMakeContextCurrent) && GET(alcDestroyContext) &&
          GET(alcCloseDevice) && GET(alcGetProcAddress) && GET(alcIsExtensionPresent) && GET(alcGetIntegerv) &&
          GET(alcGetString) && GET(alGetError) &&
          GET(alGenSources) && GET(alGenBuffers) && GET(alDeleteSources) && GET(alDeleteBuffers) && GET(alBufferData) &&
          GET(alSourcei) && GET(alSourcef) && GET(alSource3f) && GET(alSourcePlay) && GET(alSourceStop) &&
          GET(alGetSourcei) && GET(alListener3f) && GET(alListenerfv) && GET(alListenerf) && GET(alDistanceModel))) {
        RLOG_W("audio", "%s lacks one of OpenAL's functions", p);
        FreeLibrary(A.dll), A.dll = NULL;
        return 0;
    }
#undef GET
    *(FARPROC *)&A.alGetProcAddress = GetProcAddress(A.dll, "alGetProcAddress");   /* (the acoustics': without them, none) */
    *(FARPROC *)&A.alSource3i = GetProcAddress(A.dll, "alSource3i");
    *(FARPROC *)&A.alSourceQueueBuffers = GetProcAddress(A.dll, "alSourceQueueBuffers");
    *(FARPROC *)&A.alSourceUnqueueBuffers = GetProcAddress(A.dll, "alSourceUnqueueBuffers");
    return 1;
}

/* --- acoustics (docs\superpowers\plans\2026-11-14-acoustics-ours.md): OpenAL's EFX driven by our own rays
   (uwacoustic.c). One auxiliary slot with an EAX reverb for the room round the listener, every source sending to it;
   one band-pass filter a source on its direct sound for what stands between it and the listener. Off (and nothing
   of it touched: the sound as before) unless fx_acoustics is 1 and the device has ALC_EXT_EFX. --- */
#define AL_EFFECTSLOT_EFFECT 0x0001
#define AL_EFFECTSLOT_GAIN 0x0002
#define AL_EFFECT_TYPE 0x8001
#define AL_EFFECT_EAXREVERB 0x8000
#define AL_EAXREVERB_GAIN 0x0003
#define AL_EAXREVERB_DECAY_TIME 0x0006
#define AL_EAXREVERB_DECAY_HFRATIO 0x0007
#define AL_EAXREVERB_DECAY_LFRATIO 0x0008
#define AL_EAXREVERB_REFLECTIONS_DELAY 0x000A
#define AL_EAXREVERB_LATE_REVERB_DELAY 0x000D
#define AL_EAXREVERB_DECAY_HFLIMIT 0x0017
#define AC_NEAX 20               /* a classic EAX room's float fields (UweaxPreset, density to rolloff); ids 1-22 less the pans */
#define AL_FILTER_TYPE 0x8001
#define AL_FILTER_NULL 0x0000
#define AL_FILTER_BANDPASS 0x0003
#define AL_BANDPASS_GAIN 0x0001
#define AL_BANDPASS_GAINLF 0x0002
#define AL_BANDPASS_GAINHF 0x0003
#define AL_DIRECT_FILTER 0x20005
#define AL_AUXILIARY_SEND_FILTER 0x20006
#define AL_EFFECTSLOT_NULL 0x0000
#define AC_PROBE_S 0.1f          /* the room and the paths asked again this often */
/* (the reverb's values ease to a new room over about half a second, three of TU.reverb_tc, 0.17 s; a source's filter
   eases to a new path with TU.filter_tc, 0.3 s) */
#define AC_SLICE 960             /* frames rendered between two steps of the above (20 ms at 48 kHz) */
static struct {
    PFgen alGenEffects, alDeleteEffects, alGenAuxiliaryEffectSlots, alDeleteAuxiliaryEffectSlots, alGenFilters, alDeleteFilters;
    PFsrci alEffecti, alAuxiliaryEffectSloti, alFilteri;
    PFsrcf alEffectf, alAuxiliaryEffectSlotf, alFilterf;
    int on, have_room;
    unsigned slot, effect, filter[NSRC];
    float wet, occl, tile_m;         /* acoustics_wet / 100 (0..2), acoustics_occlusion / 100 (0..1), acoustics_tile_m */
    float cur[5], tgt[5], set[5];    /* decay time, its high and low ratios, the reflections' and the late reverb's delay: now, wanted, last given to OpenAL */
    float acc;                       /* seconds since the last probe */
    float pos[NSRC][3], g[NSRC][3], gt[NSRC][3];   /* each source's place, its gains by band now and wanted */
    unsigned char here[NSRC];        /* 1: the source is at the listener (never muffled) */
    int detour;                      /* acoustics_detour: a sound round a corner comes along the way a person would walk */
    int corner_mode;                 /* acoustics_corner_opening: 0 Off, 1 the opening's tile middle, 2 the corner's edge */
    int door_gap, gap_level;         /* (step 4) acoustics_door_gap: heard from under a shut door; its level 0 Today, 1 -4 dB, 2 Physics */
    int door_way, bend_each;         /* (step 4) acoustics_door_way: ways through shut doors; acoustics_bend_each: each bend counts */
    int soft_edge;                   /* (step 4.D(a)) acoustics_soft_edge: a barrier's loss starts at 0 at the shadow line */
    int reach_fade;                  /* (step 4.D(b)) acoustics_reach_fade: a sound fades at the edge of the way finder's reach */
    UwaReach reach[NSRC];            /* ... each source's state (uwacoustic.c uwac_reach_*) */
    float rcut[NSRC];                /* ... and how much of its gains the fade takes away now (0: none; 1 - the multiplier) */
    unsigned char rfresh[NSRC];      /* ... 1: the next probe is its sound's first (taken as it is) */
    int path_delay;                  /* (step 5) acoustics_path_delay: a sound along a longer way arrives later */
    float dly[NSRC];                 /* ... each source's delay, seconds (uwst_delay, by hi_push) */
    unsigned char moved[NSRC];       /* 1: the source is placed at the opening its sound comes through, not at its own place */
    float heard[NSRC][3];            /* ... that place (the sound's own when not moved) */
    unsigned char raised[NSRC];      /* 1: its gains were raised by a way round a corner */
    int rate;                        /* the loopback device's frames a second (0: a sound card) */
    LARGE_INTEGER clock;             /* a visible run's last step */
    /* (2026-12-02, docs\superpowers\plans\2026-12-02-eax-reverb.md) */
    int eax_level;                   /* acoustics_eax_high: the EFX reverb under Steam Audio on High, percent (0 Off) */
    int style;                       /* acoustics_reverb_style: 0 Measured, 1 Classic EAX rooms */
    int shape;                       /* acoustics_eax_shape: Classic reads the room's shape too (passages, tall rooms) */
    int preset, cand, hflim, hflim_set;   /* the room's classic preset (-1 none yet), the one waiting its hold, its HF limit */
    float cand_t;                    /* ... how long the waiting one has been the choice, seconds */
    float pcur[AC_NEAX], ptgt[AC_NEAX], pset[AC_NEAX];   /* the preset's fields: now, wanted, last given to OpenAL */
    unsigned mute[NSRC];             /* (High's layer) a band-pass at gain 0 a source: the OpenAL copy's direct sound silenced */
    unsigned char copy_muted[NSRC];  /* ... 1: Steam Audio took this sound; its copy plays only into the reverb's send */
} AC;

/* settings.txt's key as a number (the last line with it wins; UWVIEW_SETTINGS over it: setting_text), dflt without one */
static float setting_float(const char *datadir, const char *key, float dflt)
{
    char v[64];
    float val = dflt;
    int got = setting_text(datadir, key, v);
    if (got) val = (float)atof(v);
    setting_log(key, val, got);
    return val;
}
static float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

/* --- Acoustics High (fx_acoustics 2): Steam Audio's reflections on top of ours ---
   The muffling by walls and the way round corners stay ours (the filters, above). What changes: the one EFX reverb
   is off, and each sound's own echoes come from uwsteam.c (the level's real shape, the sound's own place: a sound in
   the next room rings with that room), mixed there and played here by one stereo source that we keep fed, block by
   block. A hidden run (the loopback device) simulates and feeds in step with the frames rendered, so the checks
   repeat; a sound card has two threads of its own: the rays every 50 ms, the feeding every 10. Without phonon.dll,
   or when Steam Audio does not start: one log line, and the acoustics go on as "On" (the EFX reverb). */
#define AL_BUFFERS_QUEUED 0x1015
#define AL_BUFFERS_PROCESSED 0x1016
#define HI_RATE 48000
#define HI_BUFS 8
/* blocks kept queued ahead of the playing one (TU.ahead; settings.txt acoustics_echo_ahead, 2 to 6). With 2 (about
   21 ms; the feed runs every 10) the stream was measured running dry 0.9 to 21 times a second, never with 3 or
   more; 4, the default, is about 43 ms. */
#define HI_AHEAD TU.ahead
#define AL_FORMAT_STEREO_FLOAT32 0x10011   /* AL_EXT_FLOAT32 */
#define AL_DIRECT_CHANNELS_SOFT 0x1033
/* Steam Audio's echoes against the sound itself: at 1 a footstep's echoes measured 15 dB
   OVER the step (its samples at full scale, as from a metre away, while OpenAL's own output of a sound at the listener
   is some 10 dB under that: the pan's 3 dB, the HRTF's 7). 0.12 puts them a few dB under it, about where the EFX
   reverb of "On" sits; the menu's Reverb level scales it from there. To be judged by ear. */
#define HI_LEVEL TU.hi_level     /* (0.05 unless settings.txt acoustics_echo_level says another) */
static struct {
    int on;
    unsigned src, buf[HI_BUFS], free_buf[HI_BUFS];
    int nfree, idle;             /* idle: no voice sounds or rings (nothing is queued until one does) */
    int is_float;                /* the stream's buffers are float (AL_EXT_FLOAT32); else 16 bits, rounded */
    int live, dry;               /* more blocks are to come; the times the source stopped though they were */
    volatile LONG kick;          /* counts the sounds started (hi_voice): the feed's idle against a sound just begun */
    int voice[NSRC];             /* each source's voice in uwsteam.c (-1 none) */
    int nch, fmt_f, fmt_16;      /* the stream's channels (hi_channels) and its float and 16-bit buffer formats */
    float sim_acc;               /* a hidden run: seconds since the last simulation */
    HANDLE sim_thread, feed_thread, sim_wake;
    HANDLE direct_thread;        /* (2026-11-19) the muffling's and the paths' sums (uwst_direct_tick) */
    volatile LONG quit;
} HI;

/* the stream kept fed: done buffers taken back, blocks mixed and queued up to HI_AHEAD, the source started again
   when it ran dry */
static double hi_ms(void);
static double hi_feed_ms_last, hi_feed_gap_last, hi_sim_ms_last;
/* (2026-12-01, Echoes fit the machine, acoustics_echo_fit) the feed's mix time, a second at a time: its mean in % of a
   block (shown in the menu beside the echo-voice count), and the cap it sets (echo_fit_step) */
static int echo_fit = 1, echo_user = 8;   /* (echo_user: the user's echo-voice count, acoustics_echo_voices) */
static volatile LONG mix_pct = -1;
int uwaudio_mix_pct(void) { return (int)mix_pct; }
static void echo_fit_step(double mean_pct)
{
    static int cap;                 /* (0: none) */
    static double last_change;
    double now = hi_ms();
    int next = cap;
    if (!echo_fit) next = 0;
    else if (now - last_change < 2000.0) return;   /* (a change at most every 2 s: no pumping) */
    else if (mean_pct > 60.0) {
        int busy = uwst_echo_busy();
        /* (to the slots that bring the mix to about 50% at once, as the cost goes with the slots in use; one fewer
           at least) */
        int aim = (int)((double)busy * 50.0 / mean_pct);
        next = cap > 0 ? cap - 1 : busy - 1;
        if (aim < next) next = aim;
        if (next < 4) next = 4;
    } else if (mean_pct < 45.0 && cap > 0) next = cap + 1 >= echo_user ? 0 : cap + 1;   /* (back to the user's count: lifted) */
    if (next != cap) {
        RLOG_I("audio", "echoes fit the machine: %s %d (the mix %.0f%% of a block)", next ? "new sounds' echo slots capped at" : "the cap lifted, as set", next, mean_pct);
        cap = next, last_change = now;
        uwst_echo_cap(cap);
    }
}   /* the threads' last passes (the dry-outs' log lines) */
static DWORD hi_t0;                 /* when Acoustics High started (hi_start) */
static void hi_feed(void)
{
    static float blk[UWST_FRAME * UWST_MAXCH];
    static short blk16[UWST_FRAME * UWST_MAXCH];
    int done = 0, queued = 0, st = 0, ns = UWST_FRAME * HI.nch;   /* (ns: the samples of a block, every channel) */
    if (!HI.on) return;
    A.alGetSourcei(HI.src, AL_BUFFERS_PROCESSED, &done);
    while (done-- > 0 && HI.nfree < HI_BUFS) A.alSourceUnqueueBuffers(HI.src, 1, &HI.free_buf[HI.nfree]), HI.nfree++;
    A.alGetSourcei(HI.src, AL_BUFFERS_QUEUED, &queued);
    while (queued < HI_AHEAD && HI.nfree > 0 && !(HI.idle && queued == 0)) {
        LONG kick = HI.kick;
        static int fs = -1;
        static double fs_t0, fs_sum, fs_worst, ef_t0, ef_sum, ef_cost;
        static int fs_n, ef_n;
        if (fs < 0) { const char *e = getenv("UWPORT_FEED_STATS"); fs = e && *e == '1'; }
        double fs_a = hi_ms();
        int busy = uwst_mix_float(blk, UWST_FRAME, AC.wet * HI_LEVEL, hrtf_status == 1 || hrtf_status == 4);
        {   /* (Echoes fit the machine: each block's mix time; once a second its mean, the menu's figure and the cap) */
            double d = hi_ms() - fs_a, blk_ms = 1000.0 * UWST_FRAME / HI_RATE;
            ef_sum += d, ef_n++;
            if (ef_t0 == 0) ef_t0 = fs_a;
            if (fs_a - ef_t0 >= 1000.0) {
                double c0 = hi_ms(), mp = 100.0 * ef_sum / ef_n / blk_ms;
                InterlockedExchange(&mix_pct, (LONG)(mp + 0.5));
                echo_fit_step(mp);
                ef_cost = hi_ms() - c0;
                if (fs) RLOG_I("audio", "echoes fit: the control's own cost %.4f ms", ef_cost);
                ef_t0 = fs_a, ef_sum = 0, ef_n = 0;
            }
        }
        if (fs) {   /* (the checks: rule 17 in the game, work\steps\PLAN-steam-pathing.md) */
            double d = hi_ms() - fs_a, blk_ms = 1000.0 * UWST_FRAME / HI_RATE;
            fs_sum += d, fs_n++;
            if (d > fs_worst) fs_worst = d;
            if (fs_t0 == 0) fs_t0 = fs_a;
            if (fs_a - fs_t0 >= 1000.0) {
                RLOG_I("audio", "feed stats: %d blocks, mix mean %.3f ms (%.0f%%) worst %.3f ms (%.0f%%), dry-outs %d, voices sounding %d",
                       fs_n, fs_sum / fs_n, 100.0 * fs_sum / fs_n / blk_ms, fs_worst, 100.0 * fs_worst / blk_ms, HI.dry, busy);
                fs_t0 = fs_a, fs_sum = 0, fs_worst = 0, fs_n = 0;
            }
        }
        unsigned b = HI.free_buf[--HI.nfree];
        if (HI.is_float) A.alBufferData(b, HI.fmt_f, blk, (int)(sizeof(float) * (size_t)ns), HI_RATE);
        else {
            for (int i = 0; i < ns; i++) {
                float v = blk[i] * 32767.0f;
                blk16[i] = (short)lrintf(v > 32767.0f ? 32767.0f : v < -32768.0f ? -32768.0f : v);
            }
            A.alBufferData(b, HI.fmt_16, blk16, (int)(sizeof(short) * (size_t)ns), HI_RATE);
        }
        A.alSourceQueueBuffers(HI.src, 1, &b);
        queued++;
        if (!busy) {                                 /* (this last block carries the end of the ringing) */
            HI.idle = 1;
            if (HI.kick != kick) HI.idle = 0;        /* (a sound begun while this block was mixed: not idle after all) */
            if (HI.idle) break;
        }
    }
    if (queued > 0) {
        A.alGetSourcei(HI.src, AL_SOURCE_STATE, &st);
        if (st != AL_PLAYING) {
            if (HI.live) {                           /* it stopped though more was to come: the feed was late */
                HI.dry++;
                {   /* each one into the log (40 a run at most), with the feed thread's
                       last passes and the last simulation's time: what was late */
                    if (HI.dry <= 40) RLOG_I("audio", "the echo stream ran dry (%d) %.1f s after the sound started: the feed's last pass %.1f ms, %.1f ms after the one before; the last simulation %.1f ms",
                                    HI.dry, (double)(GetTickCount() - hi_t0) / 1000.0, hi_feed_ms_last, hi_feed_gap_last, hi_sim_ms_last);
                }
            }
            A.alSourcePlay(HI.src);
        }
        HI.live = !HI.idle;
    }
}
/* now, ms (the performance counter) */
static double hi_ms(void) { LARGE_INTEGER c, f; QueryPerformanceCounter(&c), QueryPerformanceFrequency(&f); return (double)c.QuadPart * 1000.0 / (double)f.QuadPart; }
/* the echoes' simulation thread (a sound card): every 50 ms, and at once when a new sound starts (a voice's echoes
   are silent until its first run, so waiting out the 50 ms would lose the start of each sound's echoes) */
static DWORD WINAPI hi_sim_worker(LPVOID p)
{
    (void)p;
    while (!HI.quit) {
        double t0 = hi_ms();
        uwst_simulate();
        hi_sim_ms_last = hi_ms() - t0;   /* (UWPORT_PIT_LOG's lines) */
        WaitForSingleObject(HI.sim_wake, 50);
    }
    return 0;
}
/* the echoes' feed thread (a sound card): the stream kept fed every 10 ms, its passes timed for the dry-outs' lines */
static DWORD WINAPI hi_feed_worker(LPVOID p)
{
    double prev = 0;
    (void)p;
    while (!HI.quit) {
        double t0 = hi_ms();
        if (prev > 0) hi_feed_gap_last = t0 - prev;
        prev = t0;
        hi_feed();
        hi_feed_ms_last = hi_ms() - t0;
        {   /* (the checks, UWPORT_FEED_WAIT=1: the feed's time by part, and its actual sleep, once a second) */
            static int fw = -1;
            static double fw_t0, fw_sleep_sum, fw_sleep_max, fw_pass_max;
            static int fw_n;
            if (fw < 0) { const char *e = getenv("UWPORT_FEED_WAIT"); fw = e && *e == '1'; }
            if (fw) {
                double s0 = hi_ms();
                Sleep(10);
                double sl = hi_ms() - s0;
                fw_sleep_sum += sl, fw_n++;
                if (sl > fw_sleep_max) fw_sleep_max = sl;
                if (hi_feed_ms_last > fw_pass_max) fw_pass_max = hi_feed_ms_last;
                if (fw_t0 == 0) fw_t0 = s0;
                if (s0 - fw_t0 >= 1000.0) {
                    double t[7];
                    uwst_debug_times(t);
                    RLOG_I("audio", "feed wait: sleep mean %.1f max %.1f ms, pass max %.1f ms; in 1 s: S.lock %.2f, GetOutputs %.2f (worst %.2f), reflections %.2f, direct+binaural %.2f, paths %.2f, mixer+decode %.2f ms; dry-outs %d",
                           fw_sleep_sum / fw_n, fw_sleep_max, fw_pass_max, t[0], t[1], t[6], t[2], t[3], t[4], t[5], HI.dry);
                    fw_t0 = s0, fw_sleep_sum = 0, fw_sleep_max = 0, fw_pass_max = 0, fw_n = 0;
                }
                continue;
            }
        }
        Sleep(10);
    }
    return 0;
}
/* the muffling's and the paths' sums for the sounds Steam Audio plays (a sound card), every 8 ms: on a thread of
   their own since 2026-11-19, out of the feed's way (they took 2.3-2.5 ms of each 10.7 ms block there) */
static DWORD WINAPI hi_direct_worker(LPVOID p)
{
    (void)p;
    while (!HI.quit) {
        uwst_direct_tick();
        Sleep(8);
    }
    return 0;
}
/* Acoustics High stopped: its threads ended and waited for, its stream and Steam Audio released */
static void hi_stop(void)
{
    if (!HI.on) return;
    InterlockedExchange(&HI.quit, 1);
    if (HI.sim_wake) SetEvent(HI.sim_wake);
    /* (a minute: past the wait everything the threads use is freed under them, and the
       simulation thread may be waiting out a bake of the level's sound paths) */
    if (HI.sim_thread) {
        if (WaitForSingleObject(HI.sim_thread, 60000) != WAIT_OBJECT_0) RLOG_W("audio", "the echoes' simulation thread did not end in a minute");
        CloseHandle(HI.sim_thread), HI.sim_thread = NULL;
    }
    if (HI.feed_thread) {
        if (WaitForSingleObject(HI.feed_thread, 60000) != WAIT_OBJECT_0) RLOG_W("audio", "the echoes' feed thread did not end in a minute");
        CloseHandle(HI.feed_thread), HI.feed_thread = NULL;
    }
    if (HI.direct_thread) {
        if (WaitForSingleObject(HI.direct_thread, 60000) != WAIT_OBJECT_0) RLOG_W("audio", "the muffling's thread did not end in a minute");
        CloseHandle(HI.direct_thread), HI.direct_thread = NULL;
    }
    if (HI.sim_wake) CloseHandle(HI.sim_wake), HI.sim_wake = NULL;
    HI.on = 0;
    if (HI.dry) fprintf(stderr, "fx: acoustics high: the echo stream ran dry %d times\n", HI.dry);
    A.alSourceStop(HI.src);
    A.alSourcei(HI.src, AL_BUFFER, 0);
    A.alDeleteSources(1, &HI.src);
    A.alDeleteBuffers(HI_BUFS, HI.buf);
    uwst_shutdown();
}
/* The stream's channels for this start: the device's speakers when it has 4, 5.1 (6.1 too: a 5.1 stream, OpenAL
   remixes the rest) or 7.1 and acoustics_surround is on; else 2 (headphones, stereo, the checks' loopback). The
   stream's buffer formats with it (AL_EXT_MCFORMATS for more than 2); a device that takes neither multichannel
   format gets the 2 channels, with a warning. */
#define ALC_OUTPUT_MODE_SOFT 0x19AC
static void hi_channels(void)
{
    static const int fmt_f[9] = {0, 0, AL_FORMAT_STEREO_FLOAT32, 0, 0x1206, 0, 0x120C, 0, 0x1212};   /* (QUAD32, 51CHN32, 71CHN32) */
    static const int fmt_16[9] = {0, 0, AL_FORMAT_STEREO16, 0, 0x1205, 0, 0x120B, 0, 0x1211};
    int mode = 0, n = 2;
    /* (with headphones the mode is stereo HRTF, 0x19B2: 2 channels. hrtf_status is not read yet when this runs.) */
    if (AC.rate <= 0 && TU.surround && dev && A.alcIsExtensionPresent(dev, "ALC_SOFT_output_mode")) {
        A.alcGetIntegerv(dev, ALC_OUTPUT_MODE_SOFT, 1, &mode);
        n = mode == 0x1503 ? 4 : mode == 0x1504 || mode == 0x1505 ? 6 : mode == 0x1506 ? 8 : 2;
    }
    if (n > 2) {   /* (the formats tried on a buffer of their own: one frame of silence each) */
        static const float zf[UWST_MAXCH];
        static const short zs[UWST_MAXCH];
        unsigned t = 0;
        int ok_f, ok_16;
        A.alGetError();
        A.alGenBuffers(1, &t);
        A.alBufferData(t, fmt_f[n], zf, (int)(sizeof(float) * (size_t)n), HI_RATE);
        ok_f = A.alGetError() == 0;
        A.alBufferData(t, fmt_16[n], zs, (int)(sizeof(short) * (size_t)n), HI_RATE);
        ok_16 = A.alGetError() == 0;
        A.alDeleteBuffers(1, &t);
        A.alGetError();
        if (!ok_f && !ok_16) { RLOG_W("audio", "the speakers are %d channels, but OpenAL takes no such buffers: Steam Audio's sound on the front two", n); n = 2; }
    }
    HI.nch = n, HI.fmt_f = fmt_f[n], HI.fmt_16 = fmt_16[n];
    uwst_channels(n);
    RLOG_I("audio", "Steam Audio's stream: %d channels (the device's output mode 0x%x, surround %s)", n, (unsigned)mode, TU.surround ? "on" : "off");
}
/* after the acoustics are on: 1 when Steam Audio's reflections run (the EFX reverb then stays silent) */
static int hi_start(void)
{
    const char *e = getenv("UWPORT_FX_PHONON");   /* (the checks: another folder for phonon.dll) */
    memset(&HI, 0, sizeof HI);
    for (int k = 0; k < NSRC; k++) HI.voice[k] = -1;
    if (!A.alSourceQueueBuffers || !A.alSourceUnqueueBuffers) { fprintf(stderr, "fx: acoustics high off (no buffer queues in OpenAL)\n"); return 0; }
    hi_channels();
    if (!uwst_init(e && *e ? e : bin_dir, HI_RATE)) return 0;
    A.alGetError();
    A.alGenSources(1, &HI.src);
    A.alGenBuffers(HI_BUFS, HI.buf);
    if (A.alGetError()) { fprintf(stderr, "fx: acoustics high off (no source for the reflections)\n"); uwst_shutdown(); return 0; }
    for (int i = 0; i < HI_BUFS; i++) HI.free_buf[i] = HI.buf[i];
    HI.nfree = HI_BUFS, HI.idle = 1;
    {   /* float buffers when OpenAL takes them (OpenAL Soft does: AL_EXT_FLOAT32) */
        static const float zero[UWST_MAXCH * 4];
        A.alBufferData(HI.buf[0], HI.fmt_f, zero, (int)(sizeof(float) * (size_t)HI.nch * 4), HI_RATE);
        HI.is_float = A.alGetError() == 0;
        if (!HI.is_float) RLOG_W("audio", "the echo stream in 16-bit samples (OpenAL takes no float ones)");
    }
    A.alSourcei(HI.src, AL_SOURCE_RELATIVE, 1);
    A.alSource3f(HI.src, AL_POSITION, 0, 0, 0);
    A.alSourcef(HI.src, AL_ROLLOFF_FACTOR, 0);
    /* (the stream is the two ears' sound already, Steam Audio's own HRTF in it; as a plain stereo source it would go
       through OpenAL's HRTF again, a click on the left smeared over 63 samples and leaked to the right. Its two
       channels go straight to the output's two. On surround speakers each channel goes to its own speaker, and one
       the device lacks (a 5.1 stream on 6.1) is remixed into the others: AL_REMIX_UNMATCHED_SOFT, 2.) */
    A.alSourcei(HI.src, AL_DIRECT_CHANNELS_SOFT, TU.direct && HI.nch > 2 ? 2 : TU.direct);
    {
        int err = A.alGetError();
        if (err) RLOG_W("audio", "the echo stream's setup: OpenAL error 0x%x (it may be placed by OpenAL as well)", (unsigned)err);
    }
    uwst_tile_m(AC.tile_m);
    HI.on = 1;
    hi_t0 = GetTickCount();
    if (AC.rate <= 0) {                              /* a sound card: its own two threads */
        HI.sim_wake = CreateEventA(NULL, FALSE, FALSE, NULL);
        HI.sim_thread = CreateThread(NULL, 0, hi_sim_worker, NULL, 0, NULL);
        HI.feed_thread = CreateThread(NULL, 0, hi_feed_worker, NULL, 0, NULL);
        HI.direct_thread = CreateThread(NULL, 0, hi_direct_worker, NULL, 0, NULL);
        if (!HI.direct_thread) RLOG_W("audio", "acoustics high: no thread for the muffling's sums (the mixing makes them)");
        /* (at normal priority, below OpenAL's mixer, and every core kept busy (work\soundprobe\stress.py, run
           stress1) the feed came every 30 to 77 ms instead of 10 and the stream, the sound itself with it on
           headphones, ran dry 173 times in a minute; the music's thread, time-critical, not once. The same priority
           as the music's: a pass is a few ms, then it sleeps.) */
        if (HI.feed_thread) SetThreadPriority(HI.feed_thread, THREAD_PRIORITY_TIME_CRITICAL);
        if (!HI.sim_wake || !HI.sim_thread || !HI.feed_thread)
            RLOG_E("audio", "acoustics high: its threads did not all start (wake %s, simulation %s, feed %s): the echoes may stay silent",
                   HI.sim_wake ? "yes" : "no", HI.sim_thread ? "yes" : "no", HI.feed_thread ? "yes" : "no");
    }
    return 1;
}
/* --- the heat shimmer: what hot air (and mist, fog and smoke) do to a sound ---
   Air over a flame or lava is hotter in some places than others, and sound is faster in hot air, so a sound that
   crosses the rising plume is bent this way and that as the hot pockets drift through: heard beyond it, it flickers
   in loudness, the high notes most (acoustic scintillation, as measured through flames and over hot ground). The
   renderer gives the hot spots (uwview's volfog.inc uwv_heat_spots, the fog and smoke's own temperatures); here each
   sound's straight way to the listener is laid against them each step: inside a plume the sound dips by up to
   HEAT_DB_HF dB at the high notes and a third of that in the middle, at a few flickers a second, never louder than
   it would be (the filters only take away). Fog's damp air and smoke change nothing audible over these distances
   (humid air takes less of the high notes away than dry, some hundredths of a dB a metre), so they are not added.
   The Esc menu's "Heat shimmer" row: the strength, 0 off. */
#define HEAT_MAX 96
#define HEAT_DB_HF 4.5f
static struct { int n; float s[HEAT_MAX][5]; float level, t; } HT;
static float shim[NSRC][3] = {{0}}, shim_w[NSRC];
/* the renderer's hot spots (x, y, z, radius, temperature each) and the Heat shimmer row's strength */
void uwaudio_heat(const float *spots, int n, float level)
{
    HT.level = level < 0 ? 0 : level > 3.0f ? 3.0f : level;
    {   /* (the log: when hot air first comes near, a few times a run) */
        static int said;
        if (n > 0 && HT.n == 0 && HT.level > 0 && said++ < 6) RLOG_I("audio", "heat shimmer: %d hot spots near (flames, lava, blasts)", n);
    }
    HT.n = n < 0 ? 0 : n > HEAT_MAX ? HEAT_MAX : n;
    if (HT.n && spots) memcpy(HT.s, spots, sizeof(float) * 5 * (size_t)HT.n);
}
/* how much of a hot plume the straight way from p to the listener crosses: 0 none, about 1 through a campfire's */
static float heat_crossed(const float p[3])
{
    float w = 0, dx = lis[0] - p[0], dz = lis[2] - p[2], len2 = dx * dx + dz * dz;
    static int test = -1;   /* UWPORT_HEAT_TEST=1 (the checks): a campfire's plume halfway along every sound's way */
    if (test < 0) { const char *e = getenv("UWPORT_HEAT_TEST"); test = e && *e == '1'; }
    if (test && len2 > 0.04f) return 1.0f;
    for (int i = 0; i < HT.n; i++) {
        const float *s = HT.s[i];
        float t = len2 > 1e-6f ? ((s[0] - p[0]) * dx + (s[2] - p[2]) * dz) / len2 : 0;
        if (t < 0.02f || t > 0.98f) continue;   /* (a plume at either end: the sound's own fire, or the listener in it) */
        float ex = p[0] + dx * t - s[0], ez = p[2] + dz * t - s[2], y = p[1] + (lis[1] - p[1]) * t - s[1];
        if (y < -0.25f || y > 2.5f) continue;   /* (the plume rises from its foot, widening, cooling as it goes) */
        float rr = s[3] + 0.25f + 0.2f * (y > 0 ? y : 0), d2 = (ex * ex + ez * ez) / (rr * rr);
        if (d2 > 4.0f) continue;
        float hot = s[4] / 400.0f / (1.0f + 1.5f * (y > 0 ? y : 0));
        w += (hot > 1.5f ? 1.5f : hot) * expf(-d2);
    }
    return w > 1.5f ? 1.5f : w;
}
/* each step: the shimmer of each sound as it now is (shim[k]: gains by band, 1 none); 1 when it changed */
static int heat_step(int k, float dt)
{
    static float ph[NSRC][3], fq[NSRC][3];
    float w = HT.level > 0 && !AC.here[k] ? heat_crossed(AC.pos[k]) * HT.level : 0;
    if (w <= 0 && shim_w[k] <= 0) return 0;
    if (w > 0 && shim_w[k] <= 0) {   /* (the log: the first few sounds heard through hot air) */
        static int said;
        if (said++ < 8) RLOG_I("audio", "heat shimmer: sound %d from (%.1f, %.1f) heard through hot air (%.2f; %d hot spots near)", src_fx[k], AC.pos[k][0], AC.pos[k][2], w, HT.n);
    }
    if (fq[k][0] == 0) for (int j = 0; j < 3; j++) fq[k][j] = 2.0f + (float)((k * 7 + j * 13) % 17) * 0.55f, ph[k][j] = (float)(k * 3 + j);
    float a = 0;
    for (int j = 0; j < 3; j++) ph[k][j] += 6.2831853f * fq[k][j] * dt, a += sinf(ph[k][j]);
    a = 0.5f + a / 6.0f;                          /* 0..1, mostly near the middle: a dip that comes and goes */
    float db = -HEAT_DB_HF * w * (a < 0 ? 0 : a > 1 ? 1 : a);
    shim[k][0] = 1.0f, shim[k][1] = powf(10.0f, db / 60.0f), shim[k][2] = powf(10.0f, db / 20.0f);
    shim_w[k] = w;
    if (w <= 0) shim[k][1] = shim[k][2] = 1.0f;   /* (out of the plume: whole again, then left alone) */
    return 1;
}
/* source k's voice in uwsteam.c given where its sound is heard from and our gains (the heat shimmer's dips in them) */
static void hi_push(int k)
{
    if (!HI.on || HI.voice[k] < 0) return;
    if (AC.here[k]) { static const float one[3] = {1, 1, 1}; uwst_direct(HI.voice[k], NULL, one, 0); }
    else {
        float g[3];
        for (int b = 0; b < 3; b++) g[b] = AC.gt[k][b] * (shim[k][b] > 0 ? shim[k][b] : 1.0f) * (1.0f - AC.rcut[k]);   /* (the heat shimmer's; 4.D(b)'s fade) */
        uwst_direct(HI.voice[k], AC.heard[k], g, AC.raised[k]);
    }
    uwst_delay(HI.voice[k], AC.here[k] ? 0 : AC.dly[k]);   /* (step 5) */
}
/* source k starts a sound (buffer `al`, gain g; its echoes at `echo` of that) at a place: its voice in uwsteam.c.
   1: the sound itself is Steam Audio's too (the caller keeps its own copy silent) */
static int hi_voice(int k, unsigned al, float x, float y, float z, float g, float echo)
{
    if (!HI.on) return 0;
    if (HI.voice[k] >= 0) uwst_end(HI.voice[k]), HI.voice[k] = -1;   /* (the sound this source played before) */
    for (int i = 0; i < npcm; i++)
        if (pcm_of[i].al == al) {
            HI.voice[k] = uwst_begin(x, y, z, pcm_of[i].pcm, pcm_of[i].frames, pcm_of[i].rate, g > 4.0f ? 4.0f : g);
            if (HI.voice[k] >= 0) {
                uwst_echo(HI.voice[k], echo);
                hi_push(k);
                /* (a voice is given again once its echoes have rung out; a source that had it
                   before must not end the new sound's echoes when it starts its own next one) */
                for (int j = 0; j < NSRC; j++) if (j != k && HI.voice[j] == HI.voice[k]) HI.voice[j] = -1;
                InterlockedIncrement(&HI.kick);
                HI.idle = 0;
                if (AC.rate > 0) uwst_simulate();    /* a hidden run: its response now, so the checks repeat */
                else if (HI.sim_wake) SetEvent(HI.sim_wake);
                return uwst_direct_for(hrtf_status == 1 || hrtf_status == 4);   /* (2026-11-19: speakers too) */
            }
            return 0;
        }
    return 0;
}

/* the classic preset's fields in UweaxPreset's order, and their EFX ids (index 2, the gain, is ac_eax_gain's) */
static const int EAX_ID[AC_NEAX] = {0x0001, 0x0002, 0x0003, 0x0004, 0x0005, 0x0006, 0x0007, 0x0008, 0x0009, 0x000A,
                                    0x000C, 0x000D, 0x000F, 0x0010, 0x0011, 0x0012, 0x0013, 0x0014, 0x0015, 0x0016};
static void eax_fields(const UweaxPreset *p, float *f)
{
    const float v[AC_NEAX] = {p->density, p->diffusion, p->gain, p->gainhf, p->gainlf, p->decay, p->decay_hfratio,
                              p->decay_lfratio, p->refl_gain, p->refl_delay, p->late_gain, p->late_delay, p->echo_time,
                              p->echo_depth, p->mod_time, p->mod_depth, p->air_hf, p->hf_ref, p->lf_ref, p->rolloff};
    memcpy(f, v, sizeof v);
}
/* the layer under Steam Audio runs: Acoustics High with EAX reverb on High above Off */
static int ac_layer(void) { return HI.on && AC.eax_level > 0; }
/* the reverb effect's own gain: On as before (Reverb strength, raised above 100 % Reverb level); High's layer 0.32
   (On's at its defaults) at 100 %; Classic scales by its preset's gain against GENERIC's (0.3162) */
static float ac_eax_gain(void)
{
    float base = AC.style == 1 && AC.preset >= 0 ? AC.pcur[2] / 0.3162f : 1.0f;
    if (ac_layer()) return clampf(0.32f * base * (float)AC.eax_level / 100.0f, 0, 1);
    return clampf(TU.reverb_gain * base * (AC.wet > 1 ? AC.wet : 1), 0, 1);
}
/* every field of the classic preset given to OpenAL (force), else those that moved by more than 1 %; 1: one did */
static int ac_reverb_full(int force)
{
    int changed = 0;
    for (int i = 0; i < AC_NEAX; i++) {
        if (i == 2) continue;   /* (the gain: ac_eax_gain) */
        if (force || fabsf(AC.pcur[i] - AC.pset[i]) > 0.01f * fabsf(AC.pset[i]) + 1e-4f)
            AC.alEffectf(AC.effect, EAX_ID[i], AC.pcur[i]), AC.pset[i] = AC.pcur[i], changed = 1;
    }
    if (force || AC.hflim != AC.hflim_set) AC.alEffecti(AC.effect, AL_EAXREVERB_DECAY_HFLIMIT, AC.hflim), AC.hflim_set = AC.hflim, changed = 1;
    if (changed && fabsf(AC.pcur[2] - AC.pset[2]) > 1e-4f) AC.alEffectf(AC.effect, AL_EAXREVERB_GAIN, ac_eax_gain()), AC.pset[2] = AC.pcur[2];
    return changed;
}
/* every field of the reverb back to OpenAL's own EAX defaults (Reverb style Classic -> Measured: the five measured
   fields then set as before) */
static void ac_reverb_defaults(void)
{
    eax_fields(&UWEAX_GENERIC, AC.pset);
    for (int i = 0; i < AC_NEAX; i++) if (i != 2) AC.alEffectf(AC.effect, EAX_ID[i], AC.pset[i]);
    AC.alEffecti(AC.effect, AL_EAXREVERB_DECAY_HFLIMIT, 1);
    AC.hflim = AC.hflim_set = 1;
    AC.preset = AC.cand = -1, AC.cand_t = 0;
}

/* the reverb's values and the slot's level given to OpenAL (the slot silent until the first room is known, and at
   acoustics_wet 0; above 100 % the reverb's own gain is raised, the slot's being 1 at most). (2026-12-02) Classic EAX
   rooms: the preset's fields instead of the measured five; Acoustics High with the layer: the slot at 1, the effect's
   gain by EAX reverb on High */
static void ac_reverb_apply(int force)
{
    static const int id[5] = {AL_EAXREVERB_DECAY_TIME, AL_EAXREVERB_DECAY_HFRATIO, AL_EAXREVERB_DECAY_LFRATIO, AL_EAXREVERB_REFLECTIONS_DELAY, AL_EAXREVERB_LATE_REVERB_DELAY};
    /* (2026-12-04, w1fix) the same five among the classic preset's fields (eax_fields' order): what Measured gives
       OpenAL is kept in pset too, so a Classic preset taken later is compared with what OpenAL really holds */
    static const int pi[5] = {5, 6, 7, 9, 11};
    int changed = force, layer = ac_layer();
    if (AC.style == 1 && AC.preset >= 0) changed |= ac_reverb_full(force);
    else
        for (int i = 0; i < 5; i++)
            if (force || fabsf(AC.cur[i] - AC.set[i]) > 0.01f * AC.set[i] + 1e-4f)
                AC.alEffectf(AC.effect, id[i], AC.cur[i]), AC.set[i] = AC.pset[pi[i]] = AC.cur[i], changed = 1;
    if (force) AC.alEffectf(AC.effect, AL_EAXREVERB_GAIN, ac_eax_gain());
    /* (at acoustics_wet 0 the reverb is taken off the slot: its level alone leaves a tail already ringing to ring on) */
    if (changed) AC.alAuxiliaryEffectSloti(AC.slot, AL_EFFECTSLOT_EFFECT, layer || AC.wet > 0 ? (int)AC.effect : 0);
    if (force) AC.alAuxiliaryEffectSlotf(AC.slot, AL_EFFECTSLOT_GAIN, !AC.have_room || (HI.on && !layer) ? 0 : layer ? 1.0f : clampf(AC.wet, 0, 1));
}
/* the room round the listener, as the reverb's wanted values */
static void ac_room(void)
{
    UwaRoom r;
    if (HI.on && AC.eax_level <= 0) return;          /* (Acoustics High: the echoes are Steam Audio's, no EFX reverb unless
                                                        EAX reverb on High is above Off) */
    if (!uwac_room(lis, &r)) return;                 /* the listener in rock or outside the map: the last values hold */
    AC.tgt[0] = clampf(r.rt60[1] * TU.decay, 0.1f, 20.0f);   /* (kept in Classic too: a switch back to Measured starts from them) */
    AC.tgt[1] = clampf(r.rt60[2] / r.rt60[1] * TU.decay_hf, 0.1f, 2.0f);
    AC.tgt[2] = clampf(r.rt60[0] / r.rt60[1] * TU.decay_lf, 0.1f, 2.0f);
    AC.tgt[3] = clampf(r.first_m / 343.0f * TU.refl_delay, 0, 0.3f);   /* (the first echo: the way to the nearest surfaces) */
    AC.tgt[4] = clampf(2.0f * r.mfp_m / 343.0f * TU.late_delay, 0, 0.1f);
    if (AC.style == 1) {   /* (2026-12-02) Classic EAX rooms: a named preset, taken once the same choice held 1 s */
        static const char *CLS[UWEAX_NCLASS] = {"rock", "dressed", "wood", "water"};
        int cls, id = uweax_choose(&r, &cls, AC.shape), take = 0;
        if (id == AC.preset) AC.cand = -1, AC.cand_t = 0;
        else if (AC.preset < 0) take = 1;                    /* (the first room: at once) */
        else if (id != AC.cand) AC.cand = id, AC.cand_t = 0;
        else if (AC.cand_t >= 1.0f) take = 1;
        if (take) {
            const UweaxPreset *p = uweax_get(id);
            int first = AC.preset < 0;   /* (the first preset since Measured or the start: every field given, below) */
            if (!p) p = &UWEAX_GENERIC;
            eax_fields(p, AC.ptgt);
            AC.hflim = p->hf_limit;
            if (AC.preset < 0) memcpy(AC.pcur, AC.ptgt, sizeof AC.pcur);
            AC.preset = id, AC.cand = -1, AC.cand_t = 0;
            RLOG_I("audio", "eax room: %s (rt60 %.2f s, path %.1f m, %s, %.1f x %.1f m, %.1f m high, %.0f%% open)", p->name, r.rt60[1], r.mfp_m,
                   cls >= 0 ? CLS[cls] : "none", r.long_m, r.wide_m, r.up_m, r.open * 100.0f);
            if (snd_log_on()) {
                char b[UWLOG_W];
                snprintf(b, sizeof b, "snd: room %s (%s, %.0fx%.0f m, ring %.1f s)", p->name, cls >= 0 ? CLS[cls] : "none",
                         r.long_m, r.wide_m, r.rt60[1]);
                uwlog_line(b);
            }
            if (!AC.have_room) {
                memcpy(AC.cur, AC.tgt, sizeof AC.cur), AC.have_room = 1;   /* (the measured five valid from the start) */
                ac_reverb_apply(1);
            } else if (first) ac_reverb_apply(1);   /* (2026-12-04, w1fix) taken without force, a field equal to the
                                                       stale pset was skipped and OpenAL kept Measured's (or its own) */
        }
        return;
    }
    if (lbfile) {   /* (the checks' window: the room, whenever its decay is another by a twentieth) */
        static float said;
        if (fabsf(AC.tgt[0] - said) > 0.05f * said) {
            said = AC.tgt[0];
            fprintf(stderr, "fx: acoustics: room at (%.2f, %.2f): rt60 %.2f %.2f %.2f s, mean free path %.1f m\n", lis[0], lis[2], r.rt60[0], r.rt60[1], r.rt60[2], r.mfp_m);
        }
    }
    if (!AC.have_room) {
        memcpy(AC.cur, AC.tgt, sizeof AC.cur), AC.have_room = 1;
        ac_reverb_apply(1);
    }
}
/* source k heard from toward (the way round's opening), at its own distance from the listener, at the listener's
   height; keep_y (2026-11-30 night, step 4: the slot under a shut door) along toward's own height too; NULL: from its
   own place */
static void ac_place(int k, const float *toward, int keep_y)
{
    if (!toward) {
        if (AC.moved[k]) A.alSource3f(src[k], AL_POSITION, AC.pos[k][0], AC.pos[k][1], -AC.pos[k][2]), AC.moved[k] = 0;
        memcpy(AC.heard[k], AC.pos[k], sizeof AC.heard[k]);
        return;
    }
    float d[3] = {toward[0] - lis[0], keep_y ? toward[1] - lis[1] : 0, toward[2] - lis[2]}, s[3] = {AC.pos[k][0] - lis[0], AC.pos[k][1] - lis[1], AC.pos[k][2] - lis[2]};
    float dl = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), sl = sqrtf(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]);
    if (dl < 1e-3f) return;
    A.alSource3f(src[k], AL_POSITION, lis[0] + d[0] / dl * sl, lis[1] + d[1] / dl * sl, -(lis[2] + d[2] / dl * sl));
    AC.heard[k][0] = lis[0] + d[0] / dl * sl, AC.heard[k][1] = lis[1] + d[1] / dl * sl, AC.heard[k][2] = lis[2] + d[2] / dl * sl;
    AC.moved[k] = 1;
}
/* source k's voice in uwsteam.c told what ac_path found (the sound itself by Steam Audio): where it is heard from,
   our gains, and whether they are a floor under Steam Audio's own (a way round a corner raised them) */
static void hi_push(int k);
/* UWPORT_PATH_LOG=1 (2026-11-30, step 2 of work\steps\PLAN-rays-paths.md; nothing heard changes): the ways source k's
   sound reaches the listener as our rays find them (uwac_paths), a line each, once a second a source at most.
   Unset: uwac_paths is never called */
static int path_log = -1;
static double path_said[NSRC];
static void ac_path_log(int k)
{
    if (path_log < 0) { const char *e = getenv("UWPORT_PATH_LOG"); path_log = e && *e == '1'; }
    if (!path_log) return;
    double now = hi_ms();
    if (path_said[k] != 0 && now - path_said[k] < 1000.0) return;
    path_said[k] = now;
    UwaPath p[4];
    int n = uwac_paths(AC.pos[k], lis, p, 4);
    RLOG_I("audio", "(paths) sound %d (source %d) at (%.2f, %.2f, %.2f), the listener at (%.2f, %.2f, %.2f): %d way(s), raised %d", src_fx[k], k,
           AC.pos[k][0], AC.pos[k][1], AC.pos[k][2], lis[0], lis[1], lis[2], n, AC.raised[k]);
    for (int i = 0; i < n; i++)
        RLOG_I("audio", "(paths)   source %d way %d: type %d id %08x from (%.2f, %.2f, %.2f), %.2f tiles, gains %.4f %.4f %.4f, %d bend(s)", k, i, p[i].type, p[i].id,
               p[i].arrive[0], p[i].arrive[1], p[i].arrive[2], p[i].length, p[i].gain[0], p[i].gain[1], p[i].gain[2], p[i].edges);
}
/* what reaches the listener of source k's sound, by band, as acoustics_occlusion scales it */
static void ac_path(int k, float g[3])
{
    g[0] = g[1] = g[2] = 1.0f;
    AC.raised[k] = 0;
    if (AC.here[k] || AC.occl <= 0) { AC.dly[k] = 0; ac_place(k, NULL, 0); hi_push(k); return; }   /* (step 5: no delay) */
    /* sound round corners: with rock on the straight line and a way round, the sound is louder by that way
       (uwac_path_round) and is heard from the opening it comes through (uwac_waypoint), at its own distance (the
       falloff stays the original's, by the straight line). (2026-11-30 night) Where the opening is: the row "Corner
       sound from the opening" at Edge (2, as it comes) the corner's edge the way bends round (the first sound to
       arrive comes from there); Tile middle (1) and Off (0) the opening's tile middle, as before. Edge only where the
       row is shown (Acoustics High and Rays: dial_shown); Acoustics On and Set levels as before (the review, step 3) */
    float wp[3];
    int deep = HI.on && uwac_rays_on(), edge = AC.corner_mode >= 2 && deep;
    /* (2026-11-30 night, step 4 of work\steps\PLAN-rays-paths.md) the rows Sound under doors, Ways through doors and
       Each bend counts, where they are shown (Acoustics High and Rays: dial_shown); elsewhere as before. Through a shut
       door (uwac_door_hear): heard from the slot under it (its height kept) or its leaf, our gains the whole of it
       (uwsteam.c muffle, UWST_DOOR) */
    uwac_bend_each(deep && AC.bend_each);
    uwac_soft_edge(!deep || AC.soft_edge);   /* (step 4.D(a); without Rays no barrier is worked out) */
    uwac_way_exact(deep && (AC.path_delay || hear_curve == 2));   /* (step 5: the delay's way made exact; Physics' level too) */
    uwac_level_exact(deep && hear_curve == 2);   /* (2026-12-01: Distance fall at Physics: the true way's level) */
    /* (the review of step 4) round_from: 1 raised and placed, 2 raised with no place found (as before: not moved, and
       not taken for the straight line), 0 not raised. A way round raised: the way through a door asked too, the
       louder of the two by band, heard from the louder in the middle band */
    int rr = AC.detour ? uwac_round_from(AC.pos[k], lis, g, wp, edge ? 2 : 1) : 0, rz = 0, ky = 0;
    float at[3] = {0, 0, 0};
    if (rr == 1) {
        float dp[3];
        int dh = deep ? uwac_door_hear(AC.pos[k], lis, g, dp, AC.door_gap, AC.gap_level, AC.door_way, 1) : 0;
        if (dh) memcpy(at, dp, sizeof at), ky = dh == UWAC_HEAR_SLOT, rz = UWST_DOOR;
        else memcpy(at, wp, sizeof at), rz = 1;
    } else {
        if (!AC.detour) uwac_path(AC.pos[k], lis, g);
        int dh = deep && !rr ? uwac_door_hear(AC.pos[k], lis, g, wp, AC.door_gap, AC.gap_level, AC.door_way && AC.detour, 0) : 0;
        if (dh) memcpy(at, wp, sizeof at), ky = dh == UWAC_HEAR_SLOT, rz = UWST_DOOR;
    }
    /* (2026-12-01, step 4.D(b), the row "Fade at the edge of hearing") at the edge of the way finder's reach: back in
       only a tile inside it (the straight line's result taken meanwhile, where that is silent), and leaving it the
       last way kept and faded out (uwacoustic.c uwac_reach_*; the fade itself in ac_step, frame by frame). Off, or
       without Sound round corners: as before, and the next probe with it on starts afresh */
    if (AC.reach_fade && AC.detour) {
        UwaReach *r = &AC.reach[k];
        if (!AC.rfresh[k] && rz && uwac_reach_wait(r, rz, g, uwac_way_walked(AC.pos[k], lis, rr != 1 && rz == UWST_DOOR))) {
            float al[3];
            uwac_path(AC.pos[k], lis, al);
            if (al[0] < 1e-4f && al[1] < 1e-4f && al[2] < 1e-4f) memcpy(g, al, sizeof al), rz = 0, ky = 0;
        }
        uwac_reach_probe(r, AC.rfresh[k], &rz, g, at, &ky);
        AC.rcut[k] = 1.0f - uwac_reach_fade(r, 0);
        AC.rfresh[k] = 0;
    } else AC.rcut[k] = 0, AC.rfresh[k] = 1;
    if (rz) ac_place(k, at, ky);
    else ac_place(k, NULL, 0);
    AC.raised[k] = (unsigned char)rz;
    /* (2026-12-01, step 5, the row "Sound takes its time") the way's extra length over the straight line at 343 m/s,
       where the rows of Rays are shown; a sound kept fading out at the reach's edge keeps its delay. Off: none */
    if (!(AC.reach_fade && AC.detour && AC.reach[k].kept)) AC.dly[k] = AC.path_delay && deep && rz ? uwac_heard_extra_m() / 343.0f : 0;
    for (int b = 0; b < 3; b++) g[b] = 1.0f - (1.0f - g[b]) * AC.occl;
    hi_push(k);
    ac_path_log(k);
}
/* source k's band-pass filter set to its gains now (the heat shimmer's on top), on its direct sound and its send */
static void ac_filter_apply(int k)
{
    /* (the same filter on the sound's way into the room's reverb. Unfiltered, a sound that rock hides would still
       ring in the listener's room at its full strength: its echo louder than itself, from everywhere) */
    if (AC.occl <= 0) {   /* 0: no filter at all (a muted copy: its direct sound still silenced) */
        A.alSourcei(src[k], AL_DIRECT_FILTER, AC.copy_muted[k] ? (int)AC.mute[k] : AL_FILTER_NULL);
        A.alSource3i(src[k], AL_AUXILIARY_SEND_FILTER, (int)AC.slot, 0, AL_FILTER_NULL);
        return;
    }
    float sg[3];   /* (the heat shimmer's dips on top: heat_step) */
    for (int b = 0; b < 3; b++) sg[b] = AC.g[k][b] * (shim[k][b] > 0 ? shim[k][b] : 1.0f) * (1.0f - AC.rcut[k]);   /* (4.D(b)'s fade) */
    /* (EFX's band-pass is one gain with a low and a high shelf under it, each at most 1: the gain is the loudest band's
       and the shelves the other two against it. Until 2026-11-29 the gain was the middle band's, so the low could
       never be louder than the middle: behind a shut door the low thud came out 10 dB too quiet, and rock's middle
       band was held at 0.001, -60 dB, not silent. All three 0 (rock, no way round): gain 0, silent, the send too.
       A shelf's number is its gain AT its reference (EFX: 250 Hz, 5 kHz), its far side the square of it, so each is
       the square root of its band against the loudest: the low and the high bands then come out as asked, the
       middle a few dB over (work\steps\MEASURE-after.md, computed from OpenAL Soft's own filters)) */
    float top = sg[0] > sg[1] ? sg[0] : sg[1];
    top = clampf(top > sg[2] ? top : sg[2], 0, 1.0f);
    AC.alFilterf(AC.filter[k], AL_BANDPASS_GAIN, top);
    AC.alFilterf(AC.filter[k], AL_BANDPASS_GAINLF, top > 0 ? clampf(sqrtf(sg[0] / top), 0.001f, 1.0f) : 1.0f);
    AC.alFilterf(AC.filter[k], AL_BANDPASS_GAINHF, top > 0 ? clampf(sqrtf(sg[2] / top), 0.001f, 1.0f) : 1.0f);
    A.alSourcei(src[k], AL_DIRECT_FILTER, AC.copy_muted[k] ? (int)AC.mute[k] : (int)AC.filter[k]);   /* (High's layer: the copy silent) */
    A.alSource3i(src[k], AL_AUXILIARY_SEND_FILTER, (int)AC.slot, 0, (int)AC.filter[k]);
}
/* a sound starts on source k: its place kept, its filter from its own first path (never an older sound's) */
static void ac_source_start(int k, float x, float y, float z, int here)
{
    if (!AC.on) return;
    AC.pos[k][0] = x, AC.pos[k][1] = y, AC.pos[k][2] = z, AC.here[k] = (unsigned char)here, AC.moved[k] = 0;
    AC.rfresh[k] = 1;   /* (4.D(b): no fade at a sound's start) */
    AC.copy_muted[k] = 0;   /* (High's layer: set again once Steam Audio takes the sound) */
    ac_path(k, AC.gt[k]);
    memcpy(AC.g[k], AC.gt[k], sizeof AC.g[k]);
    ac_filter_apply(k);
    if (lbfile && !here)   /* (the checks' window) */
        fprintf(stderr, "fx: acoustics: path of %d from (%.2f, %.2f, %.2f) to (%.2f, %.2f, %.2f): %.3f %.3f %.3f\n", src_fx[k], x, y, z, lis[0], lis[1], lis[2],
                AC.g[k][0], AC.g[k][1], AC.g[k][2]);
}
/* UWPORT_TIMING=1: the mixing's parts timed, in ms of the CPU, one log line for every 5 s of sound */
static int tm_on = -1;
static double tm_sim, tm_feed, tm_room, tm_render, tm_sound, tm_rest;
static double tm_now(void) { LARGE_INTEGER c, f; QueryPerformanceCounter(&c), QueryPerformanceFrequency(&f); return (double)c.QuadPart * 1000.0 / (double)f.QuadPart; }
static void tm_say(float dt)
{
    tm_sound += dt;
    if (tm_sound < 5.0) return;
    RLOG_I("audio", "(timing) a second of sound took: Steam Audio's simulation %.0f ms, the reflections' feed %.0f ms, the room and paths %.0f ms, "
           "the rest of the step %.0f ms, OpenAL's mixing %.0f ms", tm_sim / tm_sound, tm_feed / tm_sound, tm_room / tm_sound, tm_rest / tm_sound, tm_render / tm_sound);
    tm_sim = tm_feed = tm_room = tm_render = tm_sound = tm_rest = 0;
}
/* dt seconds passed: the room and the paths asked again every 100 ms, the values eased; Acoustics High in a hidden
   run simulated and fed here too (a sound card has its own threads for that) */
static void ac_step(float dt)
{
    int st;
    if (!AC.on || dt <= 0) return;
    if (tm_on < 0) { const char *e = getenv("UWPORT_TIMING"); tm_on = e && *e && *e != '0'; }
    double t0 = tm_on ? tm_now() : 0, t1 = t0, t2 = t0, t3 = t0;
    AC.acc += dt;
    if (HI.on && AC.rate > 0) {                      /* Acoustics High in a hidden run: the rays every 100 ms rendered, the stream fed */
        HI.sim_acc += dt;
        if (HI.sim_acc >= AC_PROBE_S) HI.sim_acc = 0, uwst_simulate();
        if (tm_on) t1 = tm_now();
        hi_feed();
        if (tm_on) t2 = tm_now();
    }
    if (AC.acc >= AC_PROBE_S || !AC.have_room) {
        int due = AC.acc >= AC_PROBE_S;
        ac_room();                                   /* (the first room asked for every step until there is one) */
        if (due || AC.have_room) {                   /* (2026-12-15 review) the paths every 100 ms and with the first room, not
                                                        every step while there is no room (High with the EAX layer Off) */
            AC.acc = 0;
            for (int k = 0; k < NSRC; k++) {
                A.alGetSourcei(src[k], AL_SOURCE_STATE, &st);
                if (st == AL_PLAYING) ac_path(k, AC.gt[k]);
            }
        }
    }
    if (tm_on) {
        t3 = tm_now();
        if (t1 == t0) t1 = t2 = t0;
        tm_sim += t1 - t0, tm_feed += t2 - t1, tm_room += t3 - t2;
    }
    float a = TU.reverb_tc > 1e-3f ? 1.0f - expf(-dt / TU.reverb_tc) : 1.0f, b = TU.filter_tc > 1e-3f ? 1.0f - expf(-dt / TU.filter_tc) : 1.0f;
    for (int i = 0; i < 5; i++) AC.cur[i] += (AC.tgt[i] - AC.cur[i]) * a;
    if (AC.style == 1 && AC.preset >= 0) {   /* (Classic EAX rooms: every field eased as the five are; the waiting one timed) */
        for (int i = 0; i < AC_NEAX; i++) AC.pcur[i] += (AC.ptgt[i] - AC.pcur[i]) * a;
        if (AC.cand >= 0) AC.cand_t += dt;
    }
    if (AC.have_room) ac_reverb_apply(0);
    for (int k = 0; k < NSRC; k++) {
        if (AC.reach_fade && uwac_reach_fading(&AC.reach[k])) {   /* (4.D(b)) the fade at the reach's edge */
            AC.rcut[k] = 1.0f - uwac_reach_fade(&AC.reach[k], dt);
            A.alGetSourcei(src[k], AL_SOURCE_STATE, &st);
            if (st == AL_PLAYING) hi_push(k), ac_filter_apply(k);
        }
        float d = 0;
        for (int i = 0; i < 3; i++) d += fabsf(AC.gt[k][i] - AC.g[k][i]);
        if (d < 1e-4f && (HT.level <= 0 || HT.n == 0) && shim_w[k] <= 0) continue;
        A.alGetSourcei(src[k], AL_SOURCE_STATE, &st);
        if (st != AL_PLAYING) continue;
        if (heat_step(k, dt)) {   /* (the heat shimmer: the dips heard at once, on both ways the sound may take) */
            hi_push(k);
            if (d < 1e-4f) { ac_filter_apply(k); continue; }
        } else if (d < 1e-4f) continue;
        for (int i = 0; i < 3; i++) AC.g[k][i] += (AC.gt[k][i] - AC.g[k][i]) * b;
        ac_filter_apply(k);
    }
    if (tm_on) tm_rest += tm_now() - t3;
}
/* the dials (TU, above) read from settings.txt; the makeup alone when the acoustics are not on */
static void tune_read(const char *datadir)
{
    TU.makeup_stereo = clampf(setting_float(datadir, "fx_makeup_stereo", 215.0f) / 100.0f, 0.1f, 20.0f);
    TU.makeup_hrtf = clampf(setting_float(datadir, "fx_makeup_hrtf", 520.0f) / 100.0f, 0.1f, 20.0f);
    TU.hi_level = clampf(setting_float(datadir, "acoustics_echo_level", 10.0f) / 100.0f, 0, 1.0f);
    TU.decay = clampf(setting_float(datadir, "acoustics_decay", 100.0f) / 100.0f, 0.05f, 10.0f);
    TU.decay_hf = clampf(setting_float(datadir, "acoustics_decay_hf", 100.0f) / 100.0f, 0.05f, 10.0f);
    TU.decay_lf = clampf(setting_float(datadir, "acoustics_decay_lf", 100.0f) / 100.0f, 0.05f, 10.0f);
    TU.refl_delay = clampf(setting_float(datadir, "acoustics_refl_delay", 100.0f) / 100.0f, 0, 10.0f);
    TU.late_delay = clampf(setting_float(datadir, "acoustics_late_delay", 100.0f) / 100.0f, 0, 10.0f);
    TU.reverb_gain = clampf(setting_float(datadir, "acoustics_reverb_gain", 32.0f) / 100.0f, 0, 1.0f);
    TU.reverb_tc = clampf(setting_float(datadir, "acoustics_ease_ms", 170.0f) / 1000.0f, 0, 5.0f);
    TU.filter_tc = clampf(setting_float(datadir, "acoustics_filter_ms", 300.0f) / 1000.0f, 0, 5.0f);
    TU.bounces = (int)clampf(setting_float(datadir, "acoustics_bounces", 0), 0, 64.0f);
    TU.ahead = (int)clampf(setting_float(datadir, "acoustics_echo_ahead", 4.0f), 2.0f, 6.0f);
    TU.direct = setting_float(datadir, "acoustics_echo_direct", 1.0f) != 0;
    TU.sdirect = setting_float(datadir, "acoustics_steam_direct", 1.0f) != 0;
    TU.socc = setting_float(datadir, "acoustics_steam_occlusion", 1.0f) != 0;
    TU.dlevel = clampf(setting_float(datadir, "acoustics_direct_level", 80.0f) / 100.0f, 0, 2.0f);
    TU.src_m = clampf(setting_float(datadir, "acoustics_source_cm", 5.0f) / 100.0f, 0.05f, 3.0f);
    uwst_direct_level(TU.dlevel);
    TU.spath = setting_float(datadir, "acoustics_steam_pathing", 1.0f) != 0;
    TU.plevel = clampf(setting_float(datadir, "acoustics_path_level", 100.0f) / 100.0f, 0, 4.0f);
    uwst_pathing(TU.spath, TU.plevel);
    uwst_path_walls(setting_float(datadir, "acoustics_path_walls", 1.0f) != 0);   /* (2026-11-29, the user: creatures behind walls heard too clearly) */
    {   /* (2026-11-29, the user: every sound muffled the same way, its echo too: work\steps\RESEARCH-occlusion.md) */
        int solid = setting_float(datadir, "acoustics_solid_walls", 1.0f) != 0;   /* rock with no way round: silent */
        uwac_solid(solid), uwst_solid(solid);
        uwst_echo_muffled(setting_float(datadir, "acoustics_echo_muffled", 1.0f) != 0);   /* an echo fed its sound as muffled */
        uwac_door_muffle(clampf(setting_float(datadir, "acoustics_shut_door_db", 46.0f), 0, 80.0f),   /* dB down, a solid door */
                         clampf(setting_float(datadir, "acoustics_open_door_db", 8.0f), 0, 30.0f));
        {   /* (2026-11-30, the user: "We should be using rays to tell the game how much of the sound is actually getting
               there not a blanket db reduction") How sound gets through: 1 Rays, 0 Set levels (the rows above and below) */
            int rays = setting_float(datadir, "acoustics_rays", 1.0f) != 0;
            uwac_rays(rays), uwst_rays(rays);
            /* (2026-11-30 evening) round a corner: from the opening, its echoes stronger (uwsteam.c uwst_corner) */
            AC.corner_mode = (int)clampf(setting_float(datadir, "acoustics_corner_opening", 2.0f), 0, 2.0f);
            uwst_corner(AC.corner_mode != 0, setting_float(datadir, "acoustics_corner_echo", 1.0f) != 0);   /* (On as it comes: the user's 11-30 "too dry"; Off their choice) */
            uwst_no_way(setting_float(datadir, "acoustics_no_way", 1.0f) != 0);   /* (row "Silent with no way") */
            uwac_corner_taut(setting_float(datadir, "acoustics_corner_taut", 1.0f) != 0);   /* (the bend by the edge) */
            /* (2026-11-30 night, step 4 of work\steps\PLAN-rays-paths.md: ac_path) */
            AC.door_gap = setting_float(datadir, "acoustics_door_gap", 1.0f) != 0;
            AC.gap_level = (int)clampf(setting_float(datadir, "acoustics_door_gap_level", 0), 0, 2.0f);
            AC.door_way = setting_float(datadir, "acoustics_door_way", 1.0f) != 0;
            AC.bend_each = setting_float(datadir, "acoustics_bend_each", 1) != 0;   /* (On since 2026-12-01: the user, everything on) */
            AC.soft_edge = setting_float(datadir, "acoustics_soft_edge", 1.0f) != 0;   /* (step 4.D(a)) */
            AC.reach_fade = setting_float(datadir, "acoustics_reach_fade", 1.0f) != 0;   /* (step 4.D(b)) */
            AC.path_delay = setting_float(datadir, "acoustics_path_delay", 1.0f) != 0;   /* (step 5) */
            echo_fit = setting_float(datadir, "acoustics_echo_fit", 1.0f) != 0;   /* (2026-12-01: Echoes fit the machine) */
            if (!echo_fit) uwst_echo_cap(0);
            uwst_echo_delay(setting_float(datadir, "acoustics_echo_delay", 1.0f) != 0);   /* (2026-12-01: Echoes wait for the sound) */
        }
        {   /* (2026-11-30, the user: plank doors let more through, a portcullis little; 0: as a solid door) */
            static float was_p = -1, was_b = -1;
            float pd = clampf(setting_float(datadir, "acoustics_plank_door_db", 11.0f), 0, 80.0f);
            float bd = clampf(setting_float(datadir, "acoustics_bars_db", 3.0f), 0, 40.0f);
            uwac_door_kinds(pd, bd);
            if ((was_p >= 0 && ((pd > 0) != (was_p > 0) || (bd > 0) != (was_b > 0)))) uwst_door_kinds();   /* (the leaves in or out) */
            was_p = pd, was_b = bd;
        }
    }
    {   /* acoustics_door_frames 1: a door's frame stands in both ray codes (its opening half a tile wide, 13/16 high) */
        int fr = setting_float(datadir, "acoustics_door_frames", 1.0f) != 0;
        uwac_frames(fr), uwst_frames(fr);
        fr = setting_float(datadir, "acoustics_things", 1.0f) != 0;   /* the furniture and pillars stand for the sound */
        uwac_things_on(fr), uwst_things_on(fr);
    }
    uwac_tune((int)setting_float(datadir, "acoustics_room_rays", 112.0f), (int)setting_float(datadir, "acoustics_room_legs", 8.0f),
              setting_float(datadir, "acoustics_room_reach", 10.0f), setting_float(datadir, "acoustics_way_reach", 10.0f));
    uwst_ear(setting_float(datadir, "acoustics_echo_first", 1.0f) != 0);
    {   /* (2026-11-19, the sound review) */
        echo_user = (int)clampf(setting_float(datadir, "acoustics_echo_voices", 20.0f), 1.0f, (float)UWST_ECHOES);
        uwst_echo_voices(echo_user);
        TU.surround = setting_float(datadir, "acoustics_surround", 1.0f) != 0;
        uwst_direct_thread(setting_float(datadir, "acoustics_direct_thread", 1.0f) != 0);
        uwst_speakers(setting_float(datadir, "acoustics_steam_speakers", 1.0f) != 0);
        uwst_speaker_level(TU.makeup_stereo > 0 ? TU.makeup_hrtf / TU.makeup_stereo : 1.0f);   /* (the same loudness as on headphones) */
        uwst_scatter_by_mat(setting_float(datadir, "acoustics_scatter_by_mat", 1.0f) != 0);
        uwst_order((int)setting_float(datadir, "acoustics_echo_order", 2.0f));
        uwst_echo_threads(setting_float(datadir, "acoustics_echo_threads", 1.0f) != 0);   /* (2026-12-01: Echoes on more cores; at Steam Audio's start) */
        {
            static char names[32][96];
            char p[800] = "";
            /* (2026-11-29) unless written: the second head, 2 (since 2026-12-01: KU100 head (SADIE II); the first is
               KEMAR, uwaudio_heads' order); fewer files: none (Steam Audio's own) */
            int h = (int)setting_float(datadir, "acoustics_head", 2), n = uwaudio_heads(datadir, names, 32);
            if (h >= 1 && h <= n) snprintf(p, sizeof p, "%s" UWOS_SEP "hrtf" UWOS_SEP "%s", datadir, names[h - 1]);
            uwst_head(p);
            p[0] = 0;   /* the feet's head (uwnear.c, Head for your feet): the KEMAR file, whatever its spelling */
            for (int i = 0; i < n && !p[0]; i++)
                if ((names[i][0] == 'K' || names[i][0] == 'k') && (names[i][1] == 'E' || names[i][1] == 'e') && (names[i][2] == 'M' || names[i][2] == 'm'))
                    snprintf(p, sizeof p, "%s" UWOS_SEP "hrtf" UWOS_SEP "%s", datadir, names[i]);
            uwnear_feet_path(p);
            uwnear_set(setting_float(datadir, "fx_close_louder", 0.0f) != 0, (int)clampf(setting_float(datadir, "fx_close_by", 3.0f), 0, 9.0f),
                       setting_float(datadir, "fx_feet_head", 1.0f) != 0, setting_float(datadir, "fx_feet_lower", 1.0f) != 0);
        }
    }
    uwst_scatter(clampf(setting_float(datadir, "acoustics_scatter", 80.0f) / 100.0f, 0, 1.0f));
    uwst_length(clampf(setting_float(datadir, "acoustics_echo_ms", 1500.0f) / 1000.0f, 0.25f, 6.0f));
}
/* every acoustics setting read again (the dials, the reverb's level, the muffling, the tile's size, the detour,
   Acoustics High's rays) and handed to uwacoustic.c and uwsteam.c */
static void ac_settings(const char *datadir)
{
    tune_read(datadir);
    AC.wet = clampf(setting_float(datadir, "acoustics_wet", 80.0f) / 100.0f, 0, 2.0f);
    AC.occl = clampf(setting_float(datadir, "acoustics_occlusion", 100.0f) / 100.0f, 0, 1.0f);
    AC.tile_m = clampf(setting_float(datadir, "acoustics_tile_m", 2.4f), 0.5f, 10.0f);
    AC.detour = setting_float(datadir, "acoustics_detour", 1.0f) != 0;
    {   /* (2026-12-02) EAX reverb on High, Reverb style */
        int was = AC.style;
        AC.eax_level = (int)clampf(setting_float(datadir, "acoustics_eax_high", 100.0f)   /* (2026-12-04, the user: "make eax default") */, 0, 200.0f);
        AC.style = setting_float(datadir, "acoustics_reverb_style", 1.0f) != 0;   /* (2026-12-04: Classic EAX rooms by default) */
        AC.shape = setting_float(datadir, "acoustics_eax_shape", 1.0f) != 0;
        if (was == 1 && AC.style == 0 && AC.on) ac_reverb_defaults();
        if (AC.style == 0) AC.preset = AC.cand = -1, AC.cand_t = 0;
    }
    uwac_tile_m(AC.tile_m);
    uwst_direct_mode(TU.sdirect, TU.socc && AC.occl > 0, TU.src_m, 16, 8);   /* (Muffling by walls Off: none of Steam Audio's either) */
    {   /* Acoustics High's rays and bounces a run (acoustics_quality 0-3; 1 as it was) */
        static const int RAYS[4] = {1024, 2048, 4096, 8192}, BOUNCES[4] = {8, 16, 32, 64};
        int q = (int)clampf(setting_float(datadir, "acoustics_quality", 2.0f), 0, 3.0f);
        uwst_quality(RAYS[q], TU.bounces > 0 ? TU.bounces : BOUNCES[q]);
        uwst_fast_rays(setting_float(datadir, "acoustics_embree", 1.0f) != 0);   /* (the Fast echo rays row) */
    }
}
/* after the sources are made: the slot, the reverb, the filters, the sends; 0 and one log line when it is not to be */
static int ac_start(const char *datadir)
{
    const char *e = getenv("UWPORT_FX_ACOUSTICS");   /* 0 / 1 (the checks): whatever the settings say */
    int want = e && *e ? atoi(e) : (int)setting_float(datadir, "fx_acoustics", 2);   /* 1 On, 2 High (Steam Audio's reflections) */
    int err;
    AC.on = AC.have_room = 0, AC.acc = 0;
    AC.preset = AC.cand = -1, AC.cand_t = 0, AC.hflim = AC.hflim_set = 1;   /* (a fresh effect: no classic preset yet) */
    memset(AC.cur, 0, sizeof AC.cur), memset(AC.tgt, 0, sizeof AC.tgt), memset(AC.set, 0, sizeof AC.set), memset(AC.here, 0, sizeof AC.here), memset(AC.moved, 0, sizeof AC.moved);
    if (!want) return 0;
    if (!A.alGetProcAddress || !A.alSource3i || !A.alcIsExtensionPresent(dev, "ALC_EXT_EFX")) {
        RLOG_W("audio", "acoustics off (no EFX)");
        return 0;
    }
#define GET(n) (*(void **)&AC.n = A.alGetProcAddress(#n)) != NULL
    if (!(GET(alGenEffects) && GET(alDeleteEffects) && GET(alGenAuxiliaryEffectSlots) && GET(alDeleteAuxiliaryEffectSlots) &&
          GET(alGenFilters) && GET(alDeleteFilters) && GET(alEffecti) && GET(alAuxiliaryEffectSloti) && GET(alFilteri) &&
          GET(alEffectf) && GET(alAuxiliaryEffectSlotf) && GET(alFilterf))) {
        RLOG_W("audio", "acoustics off (no EFX)");
        return 0;
    }
#undef GET
    uwacmat_earlier(setting_float(datadir, "acoustics_materials", 0) == 1);   /* (2026-11-19: the Material table row) */
    uwacmat_write_default(datadir);                  /* data\acoustics.txt: the table we ship, when there is none yet */
    if (!uwacmat_load(datadir) && !uwacmat_load_default()) {
        RLOG_W("audio", "acoustics off (no materials: data\\acoustics.txt)");
        return 0;
    }
    uwac_materials();   /* (the review of step 4: the door way's kept answers hold the leaves' through) */
    A.alGetError();
    AC.alGenAuxiliaryEffectSlots(1, &AC.slot);
    AC.alGenEffects(1, &AC.effect);
    AC.alGenFilters(NSRC, AC.filter);
    AC.alGenFilters(NSRC, AC.mute);
    AC.alEffecti(AC.effect, AL_EFFECT_TYPE, AL_EFFECT_EAXREVERB);
    if ((err = A.alGetError()) != 0) {
        RLOG_W("audio", "acoustics off (no EFX reverb: OpenAL error 0x%x)", (unsigned)err);
        return 0;
    }
    ac_settings(datadir);
    AC.alAuxiliaryEffectSlotf(AC.slot, AL_EFFECTSLOT_GAIN, 0);
    for (int k = 0; k < NSRC; k++) {
        AC.alFilteri(AC.filter[k], AL_FILTER_TYPE, AL_FILTER_BANDPASS);
        AC.alFilteri(AC.mute[k], AL_FILTER_TYPE, AL_FILTER_BANDPASS), AC.alFilterf(AC.mute[k], AL_BANDPASS_GAIN, 0);
        AC.copy_muted[k] = 0;
        A.alSource3i(src[k], AL_AUXILIARY_SEND_FILTER, (int)AC.slot, 0, AL_FILTER_NULL);
        AC.g[k][0] = AC.g[k][1] = AC.g[k][2] = AC.gt[k][0] = AC.gt[k][1] = AC.gt[k][2] = 1.0f;
    }
    QueryPerformanceCounter(&AC.clock);
    AC.on = 1;
    fprintf(stderr, "fx: acoustics on (EFX)\n");
    if (want >= 2) hi_start();
    return 1;
}
static void ac_stop(void)   /* (the context current, before the sources go) */
{
    if (!AC.on) return;
    hi_stop();
    for (int k = 0; k < NSRC; k++) {
        A.alSourcei(src[k], AL_DIRECT_FILTER, AL_FILTER_NULL);
        A.alSource3i(src[k], AL_AUXILIARY_SEND_FILTER, AL_EFFECTSLOT_NULL, 0, AL_FILTER_NULL);
    }
    AC.alAuxiliaryEffectSloti(AC.slot, AL_EFFECTSLOT_EFFECT, 0);
    AC.alDeleteAuxiliaryEffectSlots(1, &AC.slot);
    AC.alDeleteEffects(1, &AC.effect);
    AC.alDeleteFilters(NSRC, AC.filter);
    AC.alDeleteFilters(NSRC, AC.mute);
    AC.on = 0;
}

/* the level's tiles and doors (the backend's, on a level's start and a door's change) to both ray codes */
void uwaudio_acoustics(const UwaTile *t, int ceil_mat, const UwaDoor *d, int nd)
{
    if (t) uwac_grid(t, ceil_mat, AC.tile_m > 0 ? AC.tile_m : 2.4f);
    uwac_doors(d, nd);
    if (HI.on) uwst_level(t, ceil_mat, d, nd, AC.tile_m);
}
/* the things standing in the level (furniture, pillars) as boxes, to both ray codes */
void uwaudio_things(const UwaBox *b, int n)
{
    uwac_things(b, n);
    uwst_things(b, n);
}
/* a sound row of the Esc menu changed: the settings read again and heard at once */
void uwaudio_tune(const char *datadir)
{
    if (on) {   /* (the positional sound's own rows: no acoustics needed) */
        const char *fe = getenv("UWPORT_FX_FEET");
        footsteps = setting_get(datadir, "fx_footsteps", 1) != 0;
        if (!fe || !*fe) feet_spread = clampf(setting_float(datadir, "fx_feet_spread", 0.0f) / 100.0f, 0, 8.0f);
        hear_range = (int)clampf(setting_float(datadir, "fx_hear_range", 6.0f), 6.0f, 32.0f);
        hear_curve = setting_get(datadir, "fx_hear_curve", 2);   /* (0 Original, 1 Real, 2 Physics; Physics the default since
                                                                     2026-12-03, the user: "lets use physics") */
        if (hear_curve < 0 || hear_curve > 2) hear_curve = 1;
        step_vol = clampf(setting_float(datadir, "fx_step_volume", 50.0f) / 100.0f, 0, 2.0f);
        step_echo = clampf(setting_float(datadir, "fx_step_echo", 40.0f) / 100.0f, 0, 2.0f);
        step_plain = setting_get(datadir, "fx_step_plain", 0) != 0;
        own_step_vol = clampf(setting_float(datadir, "fx_own_step_volume", 60.0f) / 100.0f, 0, 2.0f);
        feet_below = setting_get(datadir, "fx_feet_below", 1) != 0;
        soft_echo = setting_get(datadir, "fx_soft_floor_echo", 1) != 0;
        rec_on = setting_get(datadir, "fx_step_recorded", 1) != 0;
        soft_on = setting_get(datadir, "fx_soft_creature_steps", 1) != 0;
        soft_same = setting_get(datadir, "fx_soft_same_set", 1) != 0;
        heights_on = setting_get(datadir, "fx_sound_heights", 1) != 0;   /* (2026-12-03: Sound heights) */
        size_on = setting_get(datadir, "fx_creature_size", 1) != 0;   /* (2026-12-03: Creature size loudness) */
        snd_log_row = setting_get(datadir, "fx_sound_log", 1) != 0;   /* (2026-12-03: Sound lines in the AI log) */
        for (int r = 0; r < REC_NROWS; r++) rec_choice[r] = setting_get(datadir, REC_SETS[r].key, REC_DFLT(r));
        for (int i = 0; i < NSRC; i++) A.alSourcef(src[i], AL_MAX_DISTANCE, (float)hear_range);
        if (!AC.on) tune_read(datadir);
    }
    if (!AC.on) { if (on) A.alListenerf(AL_GAIN, listener_gain()); return; }
    ac_settings(datadir);
    A.alListenerf(AL_GAIN, listener_gain());         /* (the makeup's rows) */
    if (HI.on) {
        /* the longest ring is the response's size, taken when Steam Audio starts: started again when the row changed
           (the level's tiles are kept there; the sounds ringing lose their echoes) */
        float want = clampf(setting_float(datadir, "acoustics_echo_ms", 1500.0f) / 1000.0f, 0.25f, 6.0f);
        int again = uwst_length(want);
        if (again || uwst_restart_wanted()) hi_stop(), hi_start();   /* (2026-11-19: the echoes' order, the head) */
    }
    if (HI.on) {
        int err;
        uwst_tile_m(AC.tile_m), A.alSourcei(HI.src, AL_DIRECT_CHANNELS_SOFT, TU.direct && HI.nch > 2 ? 2 : TU.direct), err = A.alGetError();
        if (err) {
            static int said;
            if (!said++) RLOG_W("audio", "the echo stream's setup: OpenAL error 0x%x (it may be placed by OpenAL as well)", (unsigned)err);
        }
    }
    ac_room();
    if (AC.have_room) ac_reverb_apply(1);
    for (int k = 0; k < NSRC; k++) {   /* (High's layer: a sound that ended leaves no muted copy behind) */
        int st;
        A.alGetSourcei(src[k], AL_SOURCE_STATE, &st);
        if (st != AL_PLAYING) AC.copy_muted[k] = 0;
    }
    for (int k = 0; k < NSRC; k++) {   /* the muffling's new strength at once */
        ac_path(k, AC.gt[k]);
        memcpy(AC.g[k], AC.gt[k], sizeof AC.g[k]);
        ac_filter_apply(k);
    }
}
int uwaudio_acoustics_on(void) { return AC.on ? (HI.on ? 2 : 1) : 0; }
int uwaudio_detour_on(void) { return AC.detour; }
/* (2026-11-29) the heads' order: a KEMAR head first (the default, row value 1: its torso is what puts the feet
   below), then by name, case ignored; so any other file added, or the names' spelling, never moves the default */
static int head_kemar(const char *s) { return (s[0] | 32) == 'k' && (s[1] | 32) == 'e' && (s[2] | 32) == 'm'; }
static int head_cmp(const void *a, const void *b)
{
    const char *x = (const char *)a, *y = (const char *)b;
    if (head_kemar(x) != head_kemar(y)) return head_kemar(x) ? -1 : 1;
    for (;; x++, y++) {
        int cx = (unsigned char)*x, cy = (unsigned char)*y;
        if (cx >= 'A' && cx <= 'Z') cx += 32;
        if (cy >= 'A' && cy <= 'Z') cy += 32;
        if (cx != cy || !cx) return cx - cy;
    }
}
int uwaudio_heads(const char *datadir, char names[][96], int max)
{
    char p[800];
    int n = 0;
    if (!datadir || max <= 0) return 0;
#ifdef _WIN32
    WIN32_FIND_DATAA fd;
    HANDLE h;
    snprintf(p, sizeof p, "%s\\hrtf\\*.sofa", datadir);
    if ((h = FindFirstFileA(p, &fd)) != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && strlen(fd.cFileName) < 96 && n < max)
                snprintf(names[n++], 96, "%s", fd.cFileName);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
#else
    DIR *d;
    struct dirent *de;
    snprintf(p, sizeof p, "%s/hrtf", datadir);
    if ((d = opendir(p)) != NULL) {
        while ((de = readdir(d)) != NULL) {
            size_t l = strlen(de->d_name);
            if (l > 5 && l < 96 && (de->d_name[l - 5] == '.' && (de->d_name[l - 4] | 32) == 's' && (de->d_name[l - 3] | 32) == 'o' && (de->d_name[l - 2] | 32) == 'f' && (de->d_name[l - 1] | 32) == 'a') && n < max) snprintf(names[n++], 96, "%s", de->d_name);
        }
        closedir(d);
    }
#endif
    qsort(names, (size_t)n, sizeof names[0], head_cmp);
    return n;
}
/* what our rays measure where the listener stands now (the menu's read-only row; in Acoustics High too, where the
   EFX reverb these numbers drive is silent): the ring time by band, the room's mean free path and the mean distance
   to the first surface, metres. 0: no level yet, or the listener in rock. */
int uwaudio_room(float rt60[3], float *mfp_m, float *first_m)
{
    UwaRoom r;
    if (!on || !uwac_room(lis, &r)) return 0;
    if (rt60) memcpy(rt60, r.rt60, sizeof r.rt60);
    if (mfp_m) *mfp_m = r.mfp_m;
    if (first_m) *first_m = r.first_m;
    return 1;
}
float uwaudio_acoustic_decay(void) { return AC.on && AC.have_room ? AC.cur[0] : 0; }

/* the context made: the sources, the original's falloff */
static int start(const char *datadir)
{
    int err;
    if (!ctx) return 0;
    if (!A.alcMakeContextCurrent(ctx)) { RLOG_E("audio", "OpenAL did not make its context current"); return 0; }
    A.alGetError();
    A.alGenSources(NSRC, src);
    if ((err = A.alGetError()) != 0) { RLOG_E("audio", "OpenAL gave no %d sources (error 0x%x)", NSRC, (unsigned)err); return 0; }
    A.alDistanceModel(AL_LINEAR_DISTANCE_CLAMPED);
    for (int i = 0; i < NSRC; i++) {
        A.alSourcef(src[i], AL_REFERENCE_DISTANCE, 1.0f);   /* full within a tile (play_effect's dist < 8) */
        A.alSourcef(src[i], AL_MAX_DISTANCE, (float)hear_range);         /* nothing beyond six (dist > 0x30) */
        A.alSourcef(src[i], AL_ROLLOFF_FACTOR, 1.0f);       /* linear between: v * (0x30 - dist) / 0x28 */
        A.alSourcef(src[i], AL_MAX_GAIN, 4.0f);             /* (a louder velocity's guess, before its rendering) */
        src_fx[i] = -1;
    }
    snprintf(sfx_dir, sizeof sfx_dir, "%s" UWOS_SEP "sfx", datadir ? datadir : ".");
    snprintf(steps_dir, sizeof steps_dir, "%s" UWOS_SEP "steps", datadir ? datadir : ".");
    memset(rec, 0, sizeof rec), memset(rec_orig, 0, sizeof rec_orig), memset(soft, 0, sizeof soft);
    memset(buf, 0, sizeof buf), memset(buf_state, 0, sizeof buf_state);
    memset(step_buf, 0, sizeof step_buf), memset(step_state, 0, sizeof step_state);
    /* (the data\sfx\NNN.wav files are looked for now and told to the game, uwaudio_taken: the effects that have one
       are ours whatever the device, so the wav and the music driver's own copy never both play) */
    wav_mask = 0;
    for (int fx = 0; fx < 64; fx++) {
        char wp[MAX_PATH];
        snprintf(wp, sizeof wp, "%s" UWOS_SEP "%03d.wav", sfx_dir, fx);
        buf_state[fx] = wav_load(wp, &buf[fx]) ? 1 : -1;
        if (buf_state[fx] == 1) wav_mask |= 1ull << fx;
    }
    {   /* the footsteps' materials: data\acoustics.txt when it is there, else the table in the code (nothing written
           here: the acoustics write the file when they start) */
        char ap[MAX_PATH];
        const char *fe = getenv("UWPORT_FX_FOOTSTEPS");   /* 0 / 1 (the checks) */
        snprintf(ap, sizeof ap, "%s" UWOS_SEP "acoustics.txt", datadir ? datadir : ".");
        if (GetFileAttributesA(ap) == INVALID_FILE_ATTRIBUTES || !uwacmat_load(datadir)) uwacmat_load_default();
        uwac_materials();
        footsteps = fe && *fe ? atoi(fe) != 0 : setting_get(datadir, "fx_footsteps", 1) != 0;
        fe = getenv("UWPORT_FX_FEET");   /* percent of the game's own pan */
        feet_spread = clampf((fe && *fe ? (float)atof(fe) : setting_float(datadir, "fx_feet_spread", 0.0f)) / 100.0f, 0, 8.0f);
        hear_range = (int)clampf(setting_float(datadir, "fx_hear_range", 6.0f), 6.0f, 32.0f);
        hear_curve = setting_get(datadir, "fx_hear_curve", 2);   /* (0 Original, 1 Real, 2 Physics; Physics the default since
                                                                     2026-12-03, the user: "lets use physics") */
        if (hear_curve < 0 || hear_curve > 2) hear_curve = 1;
        step_vol = clampf(setting_float(datadir, "fx_step_volume", 50.0f) / 100.0f, 0, 2.0f);
        step_echo = clampf(setting_float(datadir, "fx_step_echo", 40.0f) / 100.0f, 0, 2.0f);
        step_plain = setting_get(datadir, "fx_step_plain", 0) != 0;
        own_step_vol = clampf(setting_float(datadir, "fx_own_step_volume", 60.0f) / 100.0f, 0, 2.0f);
        feet_below = setting_get(datadir, "fx_feet_below", 1) != 0;
        soft_echo = setting_get(datadir, "fx_soft_floor_echo", 1) != 0;
        rec_on = setting_get(datadir, "fx_step_recorded", 1) != 0;
        soft_on = setting_get(datadir, "fx_soft_creature_steps", 1) != 0;
        soft_same = setting_get(datadir, "fx_soft_same_set", 1) != 0;
        heights_on = setting_get(datadir, "fx_sound_heights", 1) != 0;   /* (2026-12-03: Sound heights) */
        size_on = setting_get(datadir, "fx_creature_size", 1) != 0;   /* (2026-12-03: Creature size loudness) */
        snd_log_row = setting_get(datadir, "fx_sound_log", 1) != 0;   /* (2026-12-03: Sound lines in the AI log) */
        for (int r = 0; r < REC_NROWS; r++) rec_choice[r] = setting_get(datadir, REC_SETS[r].key, REC_DFLT(r));
    }
    tune_read(datadir);
    A.alListenerf(AL_GAIN, listener_gain());   /* (again by hrtf_read, once the device says whether HRTF is on) */
    on = 1;
    mt_start(datadir);
    ac_start(datadir);   /* (the acoustics, when asked for and possible: the sound stands without them) */
    return 1;
}

/* the loopback WAV closed, its header written over the 44 zero bytes */
static void lb_close(void)
{
    if (lbfile) {   /* the header over the 44 zero bytes written at the start */
        unsigned n = lbframes * 4, h[11] = {0x46464952, 36 + n, 0x45564157, 0x20746d66, 16, 0x00020001, lbrate, lbrate * 4, 0x00100004, 0x61746164, n};
        size_t wrote;
        int closed;
        fseek(lbfile, 0, SEEK_SET), wrote = fwrite(h, 4, 11, lbfile), closed = fclose(lbfile), lbfile = NULL;
        if (wrote != 11 || closed != 0) RLOG_E("audio", "the loopback WAV's header not written: %s", rlog_errno());
        RLOG_I("audio", "loopback: %u frames written", lbframes);
    }
}

/* everything stopped and released: Munt, the loopback file, the sources, the acoustics, the buffers, the context */
static void stop_all(void)
{
    mt_stop();
    lb_close();
    if (ctx) {
        A.alcMakeContextCurrent(ctx);
        if (on) {
            for (int i = 0; i < NSRC; i++) A.alSourceStop(src[i]);
            ac_stop();
            pcm_forget();
            for (int i = 0; i < nplain; i++) A.alDeleteBuffers(1, &plain_of[i].stereo);
            nplain = 0;
            A.alDeleteSources(NSRC, src);
            for (int i = 0; i < 256; i++)
                if (buf_state[i] == 1) A.alDeleteBuffers(1, &buf[i]);   /* (a rendering's buffer is the Rend's) */
            for (int i = 0; i < 2 * STEP_PRESETS; i++)
                if (step_state[i] == 1) A.alDeleteBuffers(1, &step_buf[i]);
            for (int i = 0; i < STEP_PRESETS; i++)
                for (int q = 0; q < REC_NSETS; q++)
                    for (int t = 0; t < rec[i][q].n; t++) A.alDeleteBuffers(REC_JIT, rec[i][q].buf[t]);
            memset(rec, 0, sizeof rec);
            for (int i = 0; i < STEP_PRESETS; i++)   /* (the small creatures' soft takes too) */
                for (int q = 0; q <= REC_NSETS; q++)
                    for (int t = 0; t < soft[i][q].n; t++) A.alDeleteBuffers(REC_JIT, soft[i][q].buf[t]);
            memset(soft, 0, sizeof soft);
            for (int i = 0; i < 64; i++)
                for (int v = 0; v < 128; v++)
                    if (rend[i][v].albuf) A.alDeleteBuffers(1, &rend[i][v].albuf), rend[i][v].albuf = 0;
        }
        A.alcMakeContextCurrent(NULL);
        A.alcDestroyContext(ctx);
    }
    if (dev) A.alcCloseDevice(dev);
    ctx = dev = NULL, on = 0;
}

/* the module started on the sound card (a hidden run: only the checks' loopback or null device); 1 when it is on */
int uwaudio_init(const char *bindir, const char *datadir)
{
    if (on) return 1;
    if (!setting_get(datadir, "fx_audio", 1)) return 0;   /* (on unless written 0, since 2026-12-01) */
    if (!A.dll && !load_dll(bindir)) {
        fprintf(stderr, "fx: audio off (no soft_oal.dll)\n");
        return 0;
    }
    /* never in a hidden run (the checks: nothing heard on the machine; tests\uwaudio_test.c has the loopback), unless
       the check asks for the loopback device rendered into a WAV file (UWPORT_FX_LOOPBACK=FILE, uwaudio_pump) */
    if (getenv("UWPORT_OFFSCREEN")) {
        const char *lb = getenv("UWPORT_FX_LOOPBACK");
        if (lb && *lb && uwaudio_init_loopback(bindir, datadir, 48000) && (lbfile = fopen(lb, "wb")) != NULL) {
            static const unsigned char zero[44];
            if (fwrite(zero, 1, 44, lbfile) != 44) RLOG_E("audio", "cannot write %s: %s", lb, rlog_errno());
            lbframes = 0, lbrate = 48000;
            QueryPerformanceFrequency(&lbfreq), QueryPerformanceCounter(&lbtime);
            fprintf(stderr, "fx: audio on (OpenAL Soft loopback to %s)\n", lb);
            return 1;
        }
        if (lb && *lb && on && !lbfile) RLOG_E("audio", "cannot open %s: %s (no loopback WAV)", lb, rlog_errno());
        /* UWPORT_FX_NULLDEV=1 with ALSOFT_DRIVERS=null: OpenAL Soft's "No Output"
           device, which mixes in real time on its own thread and plays nothing, so a hidden run's sound runs as on a
           sound card (the echoes' feed and simulation threads, their dry-outs) and nothing is heard. (2026-12-01) Or
           with ALSOFT_DRIVERS=wave: its "Wave File Writer", the same, the final mix written to the file its alsoft.ini
           names (the live-timing checks, work\ratdbg\rat_wave2.py offscreen). Anything else named by OpenAL is closed
           again at once. */
        {
            const char *nd = getenv("UWPORT_FX_NULLDEV"), *drv = getenv("ALSOFT_DRIVERS"), *name;
            if (nd && *nd == '1' && drv && (!strcmp(drv, "null") || !strcmp(drv, "wave"))) {
                int attrs[16];
                dev = A.alcOpenDevice(NULL);
                name = dev ? A.alcGetString(dev, 0x1013 /* ALC_ALL_DEVICES_SPECIFIER: "OpenAL Soft on No Output" */) : NULL;
                if (dev && (!name || (!strstr(name, "No Output") && !strstr(name, "Wave File Writer")))) {
                    fprintf(stderr, "fx: audio off (UWPORT_FX_NULLDEV: OpenAL opened \"%s\", not its null device)\n", name ? name : "?");
                    A.alcCloseDevice(dev), dev = NULL;
                }
                AC.rate = 0;
                ctx = dev ? A.alcCreateContext(dev, context_attrs(datadir, NULL, attrs)) : NULL;
                if (ctx && start(datadir)) {
                    fprintf(stderr, "fx: audio on (OpenAL Soft's null device, real time, nothing heard)\n");
                    hrtf_read();
                    return 1;
                }
                stop_all();
            }
        }
        if (on) stop_all();
        fprintf(stderr, "fx: audio off (a hidden run)\n");
        return 0;
    }
    {
        int attrs[16];
        dev = A.alcOpenDevice(NULL);
        AC.rate = 0;
        ctx = dev ? A.alcCreateContext(dev, context_attrs(datadir, NULL, attrs)) : NULL;
    }
    if (!ctx || !start(datadir)) {
        stop_all();
        fprintf(stderr, "fx: audio off (no sound device)\n");
        return 0;
    }
    fprintf(stderr, "fx: audio on (OpenAL Soft, %s)\n", sfx_dir);
    hrtf_read();
    return 1;
}

/* the module started on OpenAL Soft's loopback device (the checks render it by hand: uwaudio_render) */
int uwaudio_init_loopback(const char *bindir, const char *datadir, int rate)
{
    PFopen lb;
    int fmt[] = {ALC_FORMAT_CHANNELS_SOFT, ALC_STEREO_SOFT, ALC_FORMAT_TYPE_SOFT, ALC_SHORT_SOFT, ALC_FREQUENCY, rate, 0}, attrs[16];
    if (on) return 1;
    if (!A.dll && !load_dll(bindir)) {
        fprintf(stderr, "fx: audio off (no soft_oal.dll)\n");
        return 0;
    }
    if (!A.alcIsExtensionPresent(NULL, "ALC_SOFT_loopback")) { RLOG_W("audio", "no loopback device in this OpenAL (ALC_SOFT_loopback)"); return 0; }
    lb = (PFopen)A.alcGetProcAddress(NULL, "alcLoopbackOpenDeviceSOFT");
    A.render = (PFrender)A.alcGetProcAddress(NULL, "alcRenderSamplesSOFT");
    if (!lb || !A.render) { RLOG_W("audio", "no loopback device in this OpenAL (its functions)"); return 0; }
    dev = lb(NULL);
    AC.rate = rate;
    ctx = dev ? A.alcCreateContext(dev, context_attrs(datadir, fmt, attrs)) : NULL;
    if (!ctx || !start(datadir)) { RLOG_W("audio", "the loopback device did not start"); stop_all(); return 0; }
    hrtf_read();
    return 1;
}

/* frames through the loopback device; with the acoustics on in slices of 20 ms, their values stepped between (so a
   filter eases inside one call's rendering as it does from frame to frame in the game) */
static void render_frames(short *stereo, int frames)
{
    if (!AC.on || AC.rate <= 0) { A.render(dev, stereo, frames); return; }
    while (frames > 0) {
        int k = frames > AC_SLICE ? AC_SLICE : frames;
        ac_step((float)k / (float)AC.rate);
        double r0 = tm_on > 0 ? tm_now() : 0;
        A.render(dev, stereo, k);
        if (tm_on > 0) tm_render += tm_now() - r0, tm_say((float)k / (float)AC.rate);
        stereo += 2 * k, frames -= k;
    }
}

int uwaudio_render(short *stereo, int frames)
{
    if (!on || !A.render) return 0;
    render_frames(stereo, frames);
    return 1;
}

int uwaudio_error(void) { return on ? A.alGetError() : 0; }
int uwaudio_on(void) { return on; }

int uwaudio_playing(void)
{
    int n = 0, st;
    for (int i = 0; on && i < NSRC; i++) {
        A.alGetSourcei(src[i], AL_SOURCE_STATE, &st);
        n += st == AL_PLAYING;
    }
    return n;
}

/* the listener (the camera) moved: OpenAL's, Steam Audio's and the acoustics' */
void uwaudio_listener(float x, float y, float z, float yaw)
{
    float o[6] = {sinf(yaw), 0, -cosf(yaw), 0, 1, 0};   /* at (north is -z in OpenAL's frame), up */
    if (!on) return;
    /* (the acoustics: a jump of more than a tile, a teleport or a level's stairs, asks for the new room at once) */
    if (AC.on && (x - lis[0]) * (x - lis[0]) + (z - lis[2]) * (z - lis[2]) > 1.0f) AC.acc = AC_PROBE_S;
    lis[0] = x, lis[1] = y, lis[2] = z, lis_yaw = yaw;
    if (HI.on) uwst_listener(x, y, z, yaw);
    A.alListener3f(AL_POSITION, x, y, -z);
    A.alListenerfv(AL_ORIENTATION, o);
}

/* a little-endian RIFF WAVE file, PCM 8 or 16 bits, mono or stereo, into an OpenAL buffer; 0 when it is not one */
static unsigned rd32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }
static int wav_load(const char *path, unsigned *out)
{
    FILE *f = fopen(path, "rb");
    unsigned char *d;
    long n;
    int ok = 0, ch = 0, bits = 0, rate = 0, al_said = 0;
    size_t got;
    if (!f) {
        if (errno != ENOENT) RLOG_W("audio", "cannot open %s: %s", path, rlog_errno());   /* (none: no sound of the user's) */
        return 0;
    }
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    if (n < 44 || n > (64 << 20) || !(d = malloc((size_t)n))) {
        if (n >= 44 && n <= (64 << 20)) RLOG_E("audio", "out of memory (%ld bytes) for %s", n, path);
        else RLOG_W("audio", "%s: %ld bytes, not 44 bytes to 64 MB (not played)", path, n);
        fclose(f);
        return 0;
    }
    got = fread(d, 1, (size_t)n, f);
    if (got != (size_t)n) RLOG_W("audio", "%s: read %zu of %ld bytes: %s", path, got, n, rlog_errno());
    if (got == (size_t)n && !memcmp(d, "RIFF", 4) && !memcmp(d + 8, "WAVE", 4)) {
        long p = 12;
        while (p + 8 <= n) {
            unsigned len = rd32(d + p + 4);
            if (len > (unsigned)(n - p - 8)) len = (unsigned)(n - p - 8);
            if (!memcmp(d + p, "fmt ", 4) && len >= 16) {
                if ((d[p + 8] | d[p + 9] << 8) != 1) break;   /* PCM only */
                ch = d[p + 10] | d[p + 11] << 8, rate = (int)rd32(d + p + 12), bits = d[p + 22] | d[p + 23] << 8;
            } else if (!memcmp(d + p, "data", 4) && ch && rate > 0 && (bits == 8 || bits == 16) && (ch == 1 || ch == 2)) {
                int fmt = ch == 1 ? (bits == 8 ? AL_FORMAT_MONO8 : AL_FORMAT_MONO16) : (bits == 8 ? AL_FORMAT_STEREO8 : AL_FORMAT_STEREO16);
                int err;
                A.alGetError();
                A.alGenBuffers(1, out);
                A.alBufferData(*out, fmt, d + p + 8, (int)len, rate);
                err = A.alGetError(), ok = err == 0;
                if (ok && ch == 1 && bits == 16) pcm_keep(*out, (const short *)(d + p + 8), (int)len / 2, rate, 1);
                if (!ok) {
                    A.alDeleteBuffers(1, out);
                    RLOG_W("audio", "OpenAL did not take %s (error 0x%x)", path, (unsigned)err), al_said = 1;
                }
                if (ok && ch == 2) RLOG_I("audio", "%s is stereo: OpenAL plays it unplaced", path);
                break;
            }
            p += 8 + len + (len & 1);
        }
    }
    if (!ok && got == (size_t)n && !al_said) RLOG_W("audio", "%s: not a PCM WAVE of 8 or 16 bits, mono or stereo (not played)", path);
    free(d), fclose(f);
    return ok;
}

/* the OpenAL buffer of a rendering (made on first use); 0 when it is not rendered yet or cannot be made */
static unsigned rend_buffer(Rend *r)
{
    if (r->state != 2) return 0;
    if (!r->albuf) {
        A.alGetError();
        A.alGenBuffers(1, &r->albuf);
        A.alBufferData(r->albuf, AL_FORMAT_MONO16, r->pcm, r->frames * 2, (int)M.rate);
        int err = A.alGetError();
        if (err != 0) {
            static int said;
            if (!said++) RLOG_W("audio", "OpenAL did not take a Roland rendering (error 0x%x): the music driver's copy plays", (unsigned)err);
            A.alDeleteBuffers(1, &r->albuf), r->albuf = 0;
        }
        else pcm_keep(r->albuf, r->pcm, r->frames, (int)M.rate, 0);
    }
    return r->albuf;
}

/* the stereo copy of mono buffer al (made on first use, 64 at most); 0 when there is none */
static unsigned plain_stereo(unsigned al)
{
    for (int i = 0; i < nplain; i++) if (plain_of[i].mono == al) return plain_of[i].stereo;
    if (nplain >= 64) return 0;
    for (int i = 0; i < npcm; i++)
        if (pcm_of[i].al == al) {
            unsigned b = 0;
            short *st = malloc(sizeof *st * 2 * (size_t)pcm_of[i].frames);
            if (!st) {
                static int said;
                if (!said++) RLOG_E("audio", "out of memory (%zu bytes): the plain step placed as usual", sizeof *st * 2 * (size_t)pcm_of[i].frames);
                return 0;
            }
            for (int k = 0; k < pcm_of[i].frames; k++) st[2 * k] = st[2 * k + 1] = pcm_of[i].pcm[k];
            A.alGetError();
            A.alGenBuffers(1, &b);
            A.alBufferData(b, AL_FORMAT_STEREO16, st, pcm_of[i].frames * 4, pcm_of[i].rate);
            free(st);
            int err = A.alGetError();
            if (err != 0) {
                static int said;
                if (!said++) RLOG_W("audio", "OpenAL did not take a plain step's stereo copy (error 0x%x): placed as usual", (unsigned)err);
                A.alDeleteBuffers(1, &b);
                return 0;
            }
            plain_of[nplain].mono = al, plain_of[nplain++].stereo = b;
            return b;
        }
    return 0;
}
/* the window's thread asks the worker for effect fx at velocity vel (once) */
static void rend_ask(int fx, int vel)
{
    Rend *r = &rend[fx][vel];
    if (InterlockedCompareExchange(&r->state, 1, 0) != 0) return;
    if (ask_head - ask_tail >= ASK_RING) { InterlockedExchange(&r->state, 0); return; }
    ask_fx[ask_head % ASK_RING] = fx, ask_vel[ask_head % ASK_RING] = vel;
    InterlockedIncrement(&ask_head);
    if (M.asked) ReleaseSemaphore(M.asked, 1, NULL);
}

int uwaudio_rendered(int fx, int vel)
{
    return on && fx >= 0 && fx < 64 && vel >= 0 && vel < 128 && rend[fx][vel].state == 2;
}

/* the game silenced effect fx (kill_effect): our copy stops too (the water, 25 s long). The game ends ONE of its four
   slots, so only the copy started longest ago and still sounding goes; one that has rung out by itself is only
   forgotten. */
static void event_stop(int fx)
{
    int st;
    if (lbfile) fprintf(stderr, "fx: al stop %d at frame %u\n", fx, lbframes);   /* (the checks' window) */
    if (fx == 0) {   /* (the swimming's water sound, stopped by the game: out of the water, its 24 s restart) */
        static int said;
        if (said++ < 20) RLOG_I("audio", "the water sound (effect 0) stopped by the game");
    }
    {
        int old = -1;
        for (int i = 0; i < NSRC; i++)
            if (src_fx[i] == fx) {
                A.alGetSourcei(src[i], AL_SOURCE_STATE, &st);
                if (st != AL_PLAYING) src_fx[i] = -1;
                else if (old < 0 || src_used[i] < src_used[old]) old = i;
            }
        if (old >= 0) {
            A.alSourceStop(src[old]);
            src_fx[old] = -1;
            if (HI.on && HI.voice[old] >= 0) uwst_end(HI.voice[old]), HI.voice[old] = -1;
        }
    }
}

/* play_effect's distance, for an effect at a place (x >= 0): nothing beyond the hearing range (six tiles: dist > 0x30,
   in eighths of a tile), and from one tile to the range it is the NOTE'S VELOCITY that falls (v * (0x30 - dist) /
   0x28), fixed when the note starts. The Roland's notes fall far faster than their velocity (about its cube), so the
   rendering at the original's velocity is used (*by_vel) and OpenAL adds no fall of its own. Without a velocity (no
   SOUNDS.DAT, vol -1 and no base) OpenAL's line is used instead. 0: the effect is not heard at all. */
/* (2026-12-03, the user: "things sound close up to me. they should be a little further away", "the real distance of the
   creature/npc needs to be exact ... it needs to be measured in meters not tiles", "make the sound as far as they really
   the default and not allow it to change") Real and Physics, always: the distance exact, in metres, in three dimensions
   (the tiles' size acoustics_tile_m, 2.4 m), and the loudness an exact gain (*dg), no longer the note's velocity (the
   Roland's renderings by velocity followed the synth's own curve, in whole velocity steps, and the distance went in
   eighths of a tile): a sound effect is recorded about 1 m from what makes it, so at 1 m it is as recorded, and at r
   1 m / r (Physics, 6 dB each doubling) or (1 m / r)^0.75 (Real), nearer than 1 m louder (to 25 cm: 4 x at most); both fade softly to nothing over the last
   quarter of the hearing range, as before. Until 2026-12-03 the level was full anywhere within one tile (2.4 m) and things
   sounded 2.4 times closer (7.6 dB too loud) at every distance. The rendering is the one at the game's own velocity.
   Original (the 1992 game's line, by the velocity, in eighths of a tile) is as it was. */
/* (near_m: the nearest a sound counts for its loudness, 0.25 m; a creature's voice at its head VOICE_NEAR_M, "Sound
   heights") */
static int event_distance(float x, float y, float z, int base, int *vol, int *by_vel, float *dg, float near_m)
{
    float dx = x - lis[0], dz = z - lis[2];
    *dg = 1.0f;
    if (*vol < 0 && base >= 0) *vol = base;
    if (hear_curve == 0) {   /* Original: as before */
        int dist = (int)(sqrtf(dx * dx + dz * dz) * 8.0f), far8 = hear_range * 8;   /* (6 tiles: the original's 0x30) */
        if (dist > far8) return 0;
        if (*vol >= 0) {
            *by_vel = 1;
            if (dist >= 8) *vol = *vol * (far8 - dist) / (far8 - 8);
            if (*vol <= 0) return 0;   /* (a note at velocity 0 is no note) */
        }
        return 1;
    }
    float dy = y - lis[1], d = sqrtf(dx * dx + dy * dy + dz * dz), range = (float)hear_range;   /* (tiles, exact) */
    if (d >= range) return 0;
    if (*vol < 0) return 1;              /* (no velocity, no SOUNDS.DAT: OpenAL's own line, as before) */
    *by_vel = 1;
    float m = d * (AC.tile_m > 0 ? AC.tile_m : 2.4f), r = 1.0f / (m > near_m ? m : near_m);   /* (nearer than 1 m louder still, the
                                                       user: "it should change below one meter too"; at most 4 x, 25 cm:
                                                       10 cm / 10 x was tried and taken back, the user: "unbearable and
                                                       kinda unrealistic"; with Sound heights a creature's step is at its
                                                       feet and its voice at its head, never nearer than 0.5 m: 2 x) */
    float g = hear_curve == 2 ? r : powf(r, 0.75f), f0 = 0.75f * range;
    if (d > f0) g *= 0.5f * (1.0f + cosf(3.14159265f * (d - f0) / (range - f0)));   /* (the soft end at the range) */
    *dg = g;
    return g > 1e-6f;
}

/* the loudness of a sound: the RMS of its loudest 30 ms (a step is short: its whole length would count its tail) */
static float rec_loud(const short *pcm, int frames, int rate)
{
    int win = rate * 3 / 100;
    double acc = 0, best = 0;
    if (win < 1 || frames <= 0) return 0;
    for (int i = 0; i < frames; i++) {
        acc += (double)pcm[i] * pcm[i];
        if (i >= win) acc -= (double)pcm[i - win] * pcm[i - win];
        if (acc > best) best = acc;
    }
    return (float)sqrt(best / (win < frames ? win : frames)) / 32768.0f;
}
/* a recorded take: a little-endian RIFF WAVE, PCM 16-bit mono (what make_steps.py writes); malloc'd samples, NULL when
   it is not there (quietly) or not that form (said in the log) */
static short *rec_read(const char *path, int *frames, int *rate)
{
    FILE *f = fopen(path, "rb");
    unsigned char *d;
    short *out = NULL;
    long n;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    if (n < 44 || n > (8 << 20) || !(d = malloc((size_t)n))) { fclose(f); RLOG_W("audio", "%s: %ld bytes, not a footstep (not played)", path, n); return NULL; }
    if (fread(d, 1, (size_t)n, f) == (size_t)n && !memcmp(d, "RIFF", 4) && !memcmp(d + 8, "WAVE", 4)) {
        long p = 12;
        int ch = 0, bits = 0;
        *rate = 0;
        while (p + 8 <= n) {
            unsigned len = rd32(d + p + 4);
            if (len > (unsigned)(n - p - 8)) len = (unsigned)(n - p - 8);
            if (!memcmp(d + p, "fmt ", 4) && len >= 16 && (d[p + 8] | d[p + 9] << 8) == 1)
                ch = d[p + 10] | d[p + 11] << 8, *rate = (int)rd32(d + p + 12), bits = d[p + 22] | d[p + 23] << 8;
            else if (!memcmp(d + p, "data", 4) && ch == 1 && bits == 16 && *rate > 0 && len >= 2) {
                *frames = (int)(len / 2);
                if ((out = malloc(len))) memcpy(out, d + p + 8, len);
                break;
            }
            p += 8 + len + (len & 1);
        }
    }
    if (!out) RLOG_W("audio", "%s: not a 16-bit mono PCM WAVE (not played)", path);
    free(d), fclose(f);
    return out;
}
/* preset fmat's recorded takes loaded (once): each at its three pitches, OpenAL buffers with their samples kept for
   Steam Audio (pcm_keep) */
static void rec_fill(RecSet *rs, const char *dir, const float *pitch, unsigned mask);
static void rec_load(int fmat, int set, const char *name, const char *sub)
{
    static const float pitch[REC_JIT] = {0.96f, 1.0f, 1.04f};
    char dir[MAX_PATH];
    if (sub && *sub) snprintf(dir, sizeof dir, "%s" UWOS_SEP "%s" UWOS_SEP "%s", steps_dir, name, sub);
    else snprintf(dir, sizeof dir, "%s" UWOS_SEP "%s", steps_dir, name);
    rec_fill(&rec[fmat][set], dir, pitch, 0);
    RLOG_I("audio", "footsteps: %d recorded takes for %s (%s)", rec[fmat][set].n, name, dir);
}
/* a set's takes dir\NN.wav (mask: bit n take n + 1 alone, 0 every take there) loaded at the three pitches */
static void rec_fill(RecSet *rs, const char *dir, const float *pitch, unsigned mask)
{
    #define R (*rs)
    R.state = -1, R.last = -1;
    for (int t = 0; t < REC_TAKES; t++) {
        char p[MAX_PATH];
        int frames = 0, rate = 0, ok = 1;
        if (mask && !(mask >> t & 1)) continue;
        snprintf(p, sizeof p, "%s" UWOS_SEP "%02d.wav", dir, t + 1);
        short *pcm = rec_read(p, &frames, &rate);
        if (!pcm) break;
        for (int j = 0; j < REC_JIT && ok; j++) {   /* (higher: shorter, read faster; linear between samples) */
            int m = (int)((float)frames / pitch[j]);
            short *y = m > 0 ? malloc(sizeof *y * (size_t)m) : NULL;
            if (!y) { ok = 0; break; }
            for (int i = 0; i < m; i++) {
                float at = (float)i * pitch[j];
                int a = (int)at;
                float w = at - (float)a;
                int b = a + 1 < frames ? a + 1 : frames - 1;
                y[i] = (short)((float)pcm[a < frames ? a : frames - 1] * (1.0f - w) + (float)pcm[b] * w);
            }
            A.alGetError();
            A.alGenBuffers(1, &R.buf[R.n][j]);
            A.alBufferData(R.buf[R.n][j], AL_FORMAT_MONO16, y, m * 2, rate);
            if (A.alGetError()) { ok = 0, RLOG_W("audio", "OpenAL did not take %s", p); A.alDeleteBuffers(1, &R.buf[R.n][j]); }
            else pcm_keep(R.buf[R.n][j], y, m, rate, 1);
            if (!ok) for (int q = 0; q < j; q++) A.alDeleteBuffers(1, &R.buf[R.n][q]);
            free(y);
        }
        if (ok) R.loud[R.n] = rec_loud(pcm, frames, rate);
        free(pcm);
        if (!ok) break;
        R.num[R.n] = (unsigned char)(t + 1), R.n++;
    }
    if (R.n) R.state = 1;
    #undef R
}
/* a recorded step for effect fx on preset fmat: a take at random but never the one before, at a random pitch; *g
   times the original's loudness over the take's (the original's own rendering once it is made; until then the takes'
   level, -9 dBFS, a little down). 0: none (no takes for this floor, or the row off) */
/* the loudness a recorded step of effect fx (1, 2) is brought to: the original's step at its own velocity, once Munt
   has made it; until then the takes' level, -9 dBFS, a little down */
static float rec_ref(int fx)
{
    if (!rec_orig[fx]) {   /* (the original's step at its own velocity, once Munt has made it) */
        int base = fx < M.nsounds ? M.sounds[1 + fx * 5 + 2] : -1;
        if (base >= 0 && base < 128 && rend[fx][base].state == 2) rec_orig[fx] = rec_loud(rend[fx][base].pcm, rend[fx][base].frames, (int)M.rate);
    }
    return rec_orig[fx] > 0 ? rec_orig[fx] : 0.25f;
}
static unsigned rec_pick(int fx, int fmat, const char *name, float *g)
{
    if (!rec_on || fmat < 0 || fmat >= STEP_PRESETS) return 0;
    int set = 0;
    const char *sub = "";
    for (int r = 0; r < REC_NROWS; r++)
        if (!strcmp(REC_SETS[r].preset, name)) {   /* (the floor's row: 0 the original's step, else its set) */
            int c = rec_choice[r], n = uwaudio_step_sets(r);
            if (c <= 0) return 0;
            set = (c > n ? n : c) - 1, sub = REC_SETS[r].dir[set];
            break;
        }
    #define R rec[fmat][set]
    if (!R.state) rec_load(fmat, set, name, sub);
    if (R.state != 1) return 0;
    rec_seed = rec_seed * 1664525u + 1013904223u;
    int n = R.n, t = (int)((rec_seed >> 8) % (unsigned)n);
    if (n > 1 && t == R.last) t = (t + 1 + (int)((rec_seed >> 20) % (unsigned)(n - 1))) % n;
    R.last = t;
    int j = (int)((rec_seed >> 4) % REC_JIT);
    float want = rec_ref(fx);
    if (R.loud[t] > 0) *g *= want / R.loud[t];
    return R.buf[t][j];
    #undef R
}

/* a footstep (effects 1 and 2), by the floor under the one who steps: its material preset (*fmat), NULL when the
   effect is no footstep, footsteps by floor are off, or the player's own step plays plain */
static const UwaMaterial *event_floor(int fx, float x, float y, float z, int plain, int *fmat)
{
    const UwaMaterial *floor = NULL;
    if ((fx == 1 || fx == 2) && footsteps && !plain) {
        float at[3] = {x < 0 ? lis[0] : x, x < 0 ? lis[1] : y, x < 0 ? lis[2] : z};
        *fmat = uwac_floor_mat(at);
        if (*fmat >= 0 && *fmat < STEP_PRESETS) floor = uwacmat_get(*fmat);
    }
    return floor;
}

/* a small creature's soft step on preset fmat (its floor, name): a take of the floor's soft set (SOFT_SETS) at
   random but never the one before, its own seed; *g the human step's reference over the take's loudness times
   SOFT_GAIN; *set, *take which (for the log). 0: none (the row off, Original sounds, the floor's row Original, a
   floor with no soft set or no takes): the step as before */
static unsigned soft_pick(int fmat, const char *name, float *g, const char **set, int *take)
{
    int r = 0, s = 0;
    if (!soft_on || !rec_on || fmat < 0 || fmat >= STEP_PRESETS) return 0;
    while (r < REC_NROWS && strcmp(REC_SETS[r].preset, name)) r++;
    while (s < SOFT_NSETS && strcmp(SOFT_SETS[s].preset, name)) s++;
    if (r == REC_NROWS || s == SOFT_NSETS || rec_choice[r] <= 0) return 0;
    int si = SOFT_SETS[s].set, slot = REC_NSETS;
    unsigned takes = SOFT_SETS[s].takes;
    if (soft_same) {   /* (your own feet's set on this floor, every take: rec_pick's choice) */
        int c = rec_choice[r], n = uwaudio_step_sets(r);
        si = slot = (c > n ? n : c) - 1, takes = 0;
    }
    const char *sub = REC_SETS[r].dir[si];
    RecSet *R = &soft[fmat][slot];
    if (!R->state) {
        char dir[MAX_PATH];
        if (sub && *sub) snprintf(dir, sizeof dir, "%s" UWOS_SEP "%s" UWOS_SEP "%s", steps_dir, name, sub);
        else snprintf(dir, sizeof dir, "%s" UWOS_SEP "%s", steps_dir, name);
        rec_fill(R, dir, soft_pitch, takes);
        RLOG_I("audio", "footsteps: %d soft takes for small creatures on %s (%s)", R->n, name, dir);
    }
    if (R->state != 1) return 0;
    soft_seed = soft_seed * 1664525u + 1013904223u;
    int n = R->n, t = (int)((soft_seed >> 8) % (unsigned)n);
    if (n > 1 && t == R->last) t = (t + 1 + (int)((soft_seed >> 20) % (unsigned)(n - 1))) % n;
    R->last = t;
    int j = (int)((soft_seed >> 4) % REC_JIT);
    if (R->loud[t] > 0) *g *= rec_ref(1) / R->loud[t];
    *g *= SOFT_GAIN;
    *set = sub && *sub ? sub : REC_SETS[r].name[0], *take = R->num[t];
    return R->buf[t][j];
}

/* the OpenAL buffer effect fx plays from, first found of: the user's wav for this floor, the user's NNN.wav, Munt's
   rendering (for the floor's note, at the game's velocity, or the effect's own one); *g the gain that stands for a
   velocity no rendering has yet. 0: nothing to play (the music driver's copy plays it). */
static unsigned event_buffer(int fx, int vol, int base, const UwaMaterial *floor, int fmat, float *g)
{
    char p[MAX_PATH];
    unsigned use = 0;
    if (floor) {   /* the user's own sound for that floor */
        int i = (fx - 1) * STEP_PRESETS + fmat;
        if (!step_state[i]) {
            snprintf(p, sizeof p, "%s" UWOS_SEP "%03d-%s.wav", sfx_dir, fx, floor->name);
            step_state[i] = wav_load(p, &step_buf[i]) ? 1 : -1;
        }
        if (step_state[i] == 1) use = step_buf[i];
        if (!use && (use = rec_pick(fx, fmat, floor->name, g))) {   /* our recorded takes: the velocity as a gain too */
            if (vol >= 0 && base > 0 && vol != base) *g *= powf((float)vol / (float)base, VEL_GAIN);
            return use;
        }
    }
    if (!buf_state[fx]) {
        snprintf(p, sizeof p, "%s" UWOS_SEP "%03d.wav", sfx_dir, fx);
        buf_state[fx] = wav_load(p, &buf[fx]) ? 1 : -1;
    }
    if (use) {   /* (the floor's own wav: the velocity as a gain by the same guess) */
        if (vol >= 0 && base > 0 && vol != base) *g = powf((float)vol / (float)base, VEL_GAIN);
    } else if (buf_state[fx] == 1) {   /* a wav of the user's: the velocity as a gain by the guess below */
        use = buf[fx];
        if (vol >= 0 && base > 0 && vol != base) *g = powf((float)vol / (float)base, VEL_GAIN);
    } else if (fx < 64 && base >= 0 && !stand_down && (InterlockedOr64(&M.ready, 0) >> fx & 1)) {   /* Munt's renderings */
        if (floor && floor->step) {   /* the note moved for this floor: its own rendering (until it is made, the usual one) */
            int v = vol >= 0 ? vol : base;
            if (floor->absorb[2] > 0.5f) v /= 2;
            use = rend_buffer(&rend[STEP_SLOT(fx, fmat)][v]);
            if (!use) rend_ask(STEP_SLOT(fx, fmat), v);
        }
        if (use) buf_state[fx] = 2;
        else
        if (vol >= 0 && vol != base) {   /* the game's velocity: its own rendering, or until that is made the base one scaled by a guess */
            use = rend_buffer(&rend[fx][vol]);
            if (!use) rend_ask(fx, vol), *g = powf((float)vol / (float)(base > 0 ? base : 1), VEL_GAIN);
        }
        if (!use) use = rend_buffer(&rend[fx][base]);
        if (use) buf_state[fx] = 2;
    }
    return use;
}

/* a free source for effect fx, else the one started longest ago (stopped: a sound still playing cut short, which a
   long one such as the swimming's water, effect 0, 25 s, often is) */
static int event_source(int fx)
{
    int k = -1, st;
    for (int i = 0; i < NSRC && k < 0; i++) {
        A.alGetSourcei(src[i], AL_SOURCE_STATE, &st);
        if (st != AL_PLAYING) k = i;
    }
    if (k < 0) {
        k = 0;
        for (int i = 1; i < NSRC; i++) if (src_used[i] < src_used[k]) k = i;
        {   /* (a sound cut short for a new one: in the log) */
            static int said;
            if (said++ < 20) RLOG_W("audio", "all %d sources busy: effect %d (still playing) cut short for effect %d", NSRC, src_fx[k], fx);
        }
        A.alSourceStop(src[k]);
    }
    return k;
}

/* Where a sound the game plays at the player (play_effect_here) is heard, against the ears, in tiles: right, up,
   ahead (the listener's own frame). The two feet's steps (fx 1, 2) with fx_feet_below on: at the feet, so the HRTF
   puts them below the listener. The eye is 0xA4 / 256 = 0.64 tiles above the feet (uwfront.c fx_pump1), so 0.54
   down leaves the place a tenth of a tile off the floor (Steam Audio's rays for its echoes start in open air); 0.12
   ahead; the pan's side a quarter tile out at most (the game's own pan, 0x48 / 0x38, gives 3 cm). Otherwise as before
   2026-11-19: the pan's side a third of a tile out, at ear height (no pan, 0x40: at the listener itself, 0 0 0).
   Returns 0 for "at the listener". */
static int own_place(int fx, int pan, float *right, float *up, float *ahead)
{
    float s = pan >= 0 ? clampf(((float)pan - 64.0f) / 64.0f * feet_spread, -1, 1) : 0;
    *right = *up = *ahead = 0;
    if (feet_below && (fx == 1 || fx == 2)) {
        *right = s * 0.25f, *up = -0.54f, *ahead = 0.12f;
        return 1;
    }
    if (s == 0) return 0;
    *right = s * 0.33f, *ahead = sqrtf(1.0f - s * s) * 0.33f;
    return 1;
}
/* source k given effect fx's buffer, its level (the footsteps' own, the player's own steps' on top) and its place:
   at the listener for play_effect_here (x < 0, turned a little to the side its pan says), else where the game
   put it. Returns the gain given. */
static float event_source_set(int k, int fx, float x, float y, float z, int pan, int vol, int by_vel, unsigned use, float g)
{
    if (fx == 0) {   /* (the swimming's water sound: its starts in the log, the stops in event_stop) */
        static int said;
        if (said++ < 20) RLOG_I("audio", "the water sound (effect 0) starts");
    }
    src_used[k] = ++src_clock, src_fx[k] = fx;
    if (lbfile) fprintf(stderr, "fx: al %d at frame %u (%.2f, %.2f) from (%.2f, %.2f) vol %d gain %.2f\n", fx, lbframes, x, z, lis[0], lis[2], vol, g);   /* (the checks' window) */
    A.alSourcei(src[k], AL_BUFFER, (int)use);
    A.alSourcei(src[k], AL_LOOPING, 0);
    if (fx == 1 || fx == 2 || ev_soft) g *= step_vol;   /* (a footstep's own level; a small creature's soft step too) */
    if ((fx == 1 || fx == 2) && x < 0) g *= own_step_vol;   /* (the player's own steps, play_effect_here's, on their own row) */
    A.alSourcef(src[k], AL_GAIN, g > 4.0f ? 4.0f : g);
    A.alSourcef(src[k], AL_ROLLOFF_FACTOR, by_vel ? 0.0f : 1.0f);   /* (the distance is in the velocity already) */
    if (x < 0) {   /* play_effect_here: at the listener */
        /* its pan: the player's two feet are play_effect_here(1, 0x48) and (2, 0x38), a little right and a little
           left of the middle (0x40). The side is the pan's share of the way to a side, a little ahead (a direction
           is all OpenAL needs; a relative source ignores the listener's turn). 0x40 and no pan: at the listener. */
        /* (own_place: at the feet for the steps. Only the direction is given, a tile out as before, so the level
           by distance stays what it was) */
        float r, u, a;
        A.alSourcei(src[k], AL_SOURCE_RELATIVE, 1);
        if (own_place(fx, pan, &r, &u, &a)) {
            float l = sqrtf(r * r + u * u + a * a);
            A.alSource3f(src[k], AL_POSITION, r / l, u / l, -a / l);
        } else A.alSource3f(src[k], AL_POSITION, 0, 0, 0);
    } else {
        A.alSourcei(src[k], AL_SOURCE_RELATIVE, 0);
        A.alSource3f(src[k], AL_POSITION, x, y, -z);
    }
    return g;
}

/* after the acoustics' first filter: a plain step (fx_step_plain) gets the stereo copy of its samples straight to the
   two channels (no HRTF, no filter, no reverb, no echoes); any other sound gets its Steam Audio voice (Acoustics
   High: its echoes, and on headphones the sound itself, our OpenAL copy then silent) */
static void event_plain_or_echoes(int k, int fx, float x, float y, float z, int pan, int plain, unsigned use, float g, const UwaMaterial *floor)
{
    {
        unsigned st = plain ? plain_stereo(use) : 0;
        if (!st) plain = 0;
        int err;
        A.alSourcei(src[k], AL_DIRECT_CHANNELS_SOFT_, plain ? 1 : 0), err = A.alGetError();
        if (err) {
            static int said;
            if (!said++) RLOG_W("audio", "OpenAL error 0x%x while starting effect %d (it plays on)", (unsigned)err, fx);
        }
        if (plain) {
            /* both channels whole: at the level a sound in the middle has without the HRTF (0.707 a side at the
               stereo makeup), whatever the makeup in force */
            float pg = g * 0.7071f * TU.makeup_stereo / makeup();
            A.alSourcei(src[k], AL_BUFFER, (int)st);
            A.alSourcef(src[k], AL_GAIN, pg > 4.0f ? 4.0f : pg);
        }
    }
    if (plain) {
        A.alSource3f(src[k], AL_POSITION, 0, 0, 0);
        if (AC.on) A.alSourcei(src[k], AL_DIRECT_FILTER, AL_FILTER_NULL), A.alSource3i(src[k], AL_AUXILIARY_SEND_FILTER, AL_EFFECTSLOT_NULL, 0, AL_FILTER_NULL);
        if (HI.on && HI.voice[k] >= 0) uwst_end(HI.voice[k]), HI.voice[k] = -1;
    } else {   /* Acoustics High: its echoes, and on headphones the sound itself (then our OpenAL copy plays silent) */
        float at[3] = {x, y, z}, sd = 0, up = 0, fw = 0;
        if (x < 0) {   /* at the listener: fixed to the head (own_place: the steps at the feet) */
            own_place(fx, pan, &sd, &up, &fw);
            at[0] = lis[0] + cosf(lis_yaw) * sd + sinf(lis_yaw) * fw, at[1] = lis[1] + up;
            at[2] = lis[2] - sinf(lis_yaw) * sd + cosf(lis_yaw) * fw;
        } else if (ev_feet) uwac_lift_by(at, 0.1f);   /* (Sound heights: a creature's step at its feet, a tenth of a tile up) */
        else uwac_lift(at);
        float echo = fx == 1 || fx == 2 || ev_soft ? step_echo * (soft_echo ? uwacmat_step_echo(floor) : 1.0f) : 1.0f;
        if (x < 0 && HI.on) uwst_next_relative(1, sd, fw, -up);   /* (fixed to the head from its first block) */
        int took = hi_voice(k, use, at[0], at[1], at[2], g, echo);
        if (x < 0 && HI.on) uwst_next_relative(0, 0, 0, 0);
        if (x < 0 && HI.on && HI.voice[k] >= 0) uwst_relative(HI.voice[k], sd, fw, -up);
        if (took && ac_layer()) {   /* (2026-12-02, EAX reverb on High: the copy feeds the reverb, its own sound silent) */
            AC.copy_muted[k] = 1;
            ac_filter_apply(k);
        } else if (took) A.alSourcef(src[k], AL_GAIN, 0);
    }
}

/* the game plays (or stops) effect fx (fxevent.c, from SOUND.C's play_effect / play_effect_here): x < 0 at the
   listener, else at (x, y, z); vol the note's velocity (-1: the effect's own); kind's low byte FX_STOP or the
   event's kind, FX_MUTED when the game's effects are off, bits 16-23 play_effect_here's pan plus one (0 none) */
void uwaudio_event(int kind, float x, float y, float z, int fx, int vol) { uwaudio_event_who(kind, x, y, z, fx, vol, -1, 0); }
/* (item, small: the critter whose step this is, fxevent.c's; -1, 0 none) */
/* (2026-12-03) Ctrl+L's sound line for a sound just started on source k at (x, z): what, how far and which way from
   your facing, its level, the muffling on its way (the middle band; "blocked": nothing gets through), how it comes
   (round a corner: placed at the opening) and who plays it (Steam Audio, the EAX layer's copy, OpenAL). The same
   sound from about the same place within half a second is left out (a walk is one line a step otherwise) */
static void snd_event_line(int k, int fx, float x, float z, float g, int soft)
{
    static struct { int fx; float x, z; unsigned long long t; } last[8];
    static int nlast;
    unsigned long long now = GetTickCount64();
    for (int i = 0; i < 8; i++)
        if (last[i].t && last[i].fx == fx && now - last[i].t < 500 && fabsf(last[i].x - x) < 1.0f && fabsf(last[i].z - z) < 1.0f) {
            last[i].t = now, last[i].x = x, last[i].z = z;
            return;
        }
    last[nlast].fx = fx, last[nlast].x = x, last[nlast].z = z, last[nlast].t = now, nlast = (nlast + 1) % 8;
    float dx = x - lis[0], dz = z - lis[2], dist = sqrtf(dx * dx + dz * dz);
    float fw = dx * sinf(lis_yaw) + dz * cosf(lis_yaw), sd = dx * cosf(lis_yaw) - dz * sinf(lis_yaw);
    static const char *WAY[8] = {"ahead", "ahead right", "right", "behind right", "behind", "behind left", "left", "ahead left"};
    int w = ((int)floorf(atan2f(sd, fw) / 0.785398163f + 0.5f) % 8 + 8) % 8;
    const char *what = fx == 1 || fx == 2 ? (soft ? "soft steps" : "steps") : fx == 0xE ? "small steps" : NULL;
    char name[16], lvl[24], who[40];
    if (what) snprintf(name, sizeof name, "%s", what);
    else snprintf(name, sizeof name, "sound %d", fx);
    float mid = AC.on ? AC.gt[k][1] : 1.0f, top = AC.on ? fmaxf(AC.gt[k][0], fmaxf(AC.gt[k][1], AC.gt[k][2])) : 1.0f;
    if (top * g < 1e-3f) snprintf(lvl, sizeof lvl, "blocked");   /* (under -60 dB: nothing to hear) */
    else snprintf(lvl, sizeof lvl, "%+.0f dB%s", 20.0f * log10f(fmaxf(g * mid, 1e-6f)), mid < 0.5f ? " muffled" : "");
    int steam = HI.on && HI.voice[k] >= 0;
    snprintf(who, sizeof who, "%s%s%s", steam ? "steam" : "openal", AC.copy_muted[k] ? "+eax" : "", AC.moved[k] ? ", via opening" : "");
    char at[48] = "";   /* (Sound heights, Creature size loudness: where on the creature, its size's gain) */
    if (ev_place) snprintf(at, sizeof at, ", %s %+.1f m", ev_place == 1 ? "feet" : "head", ev_dy * (AC.tile_m > 0 ? AC.tile_m : 2.4f));
    if (ev_sg != 1.0f) snprintf(at + strlen(at), sizeof at - strlen(at), ", size %+.0f dB", 20.0f * log10f(ev_sg));
    snd_line("snd: %s %.1f sq %s, %s, %s%s", name, dist, WAY[w], lvl, who, at);
    if (steam) {   /* (what Steam Audio really mixes of it: uwst_watch's line half a second on) */
        char lab[40];
        snprintf(lab, sizeof lab, "%s %.1f sq %s", name, dist, WAY[w]);
        uwst_watch(HI.voice[k], lab);
    }
}

void uwaudio_event_who(int kind, float x, float y, float z, int fx, int vol, int item, int small)
{
    uwaudio_event_from(kind, x, y, z, fx, vol, item, small, 0, -1.0f, -1);
}
void uwaudio_event_from(int kind, float x, float y, float z, int fx, int vol, int item, int small, int place, float py, int mass)
{
    int k, base = -1, by_vel = 0, pan = (kind >> 16 & 0xFF) - 1;   /* (pan: play_effect_here's, -1 none) */
    unsigned use;
    float g = 1.0f;
    if (!on || fx < 0 || fx > 255) return;
    if ((kind & 0xFF) == FX_STOP) { event_stop(fx); return; }
    if (kind & FX_MUTED) return;
    if (fx < M.nsounds) base = M.sounds[1 + fx * 5 + 2];
    if (vol > 0x7F) vol = 0x7F;
    float dg = 1.0f, near_m = 0.25f, sg = 1.0f;   /* (the distance's exact gain, event_distance; the creature's size's) */
    ev_feet = ev_place = 0;
    if (x >= 0 && hear_curve != 0) {   /* (a creature's sound: Sound heights, Creature size loudness; never in Original) */
        if (heights_on && place && py >= 0) {
            y = py, ev_feet = place == 1, ev_place = place;
            if (place == 2) near_m = VOICE_NEAR_M;
        }
        if (size_on && mass >= 0 && place && !(place == 2 && (fx == 3 || fx == 4 || fx == 7 || fx == 8))) sg = size_gain(mass);
    }
    ev_dy = y - lis[1], ev_sg = sg;
    if (x >= 0 && !event_distance(x, y, z, base, &vol, &by_vel, &dg, near_m)) return;
    int fmat = -1;
    int plain = step_plain && (fx == 1 || fx == 2) && x < 0;   /* the player's own step, as the rendering is */
    const UwaMaterial *floor = event_floor(fx, x, y, z, plain, &fmat);
    const char *soft_set = NULL;
    int soft_take = 0;
    use = 0, ev_soft = 0;
    if (small && soft_on && x >= 0 && (fx == 1 || fx == 2 || fx == 0xE)) {   /* a small creature's walking step */
        int sm = -1;
        float sg = 1.0f;
        const UwaMaterial *sf = event_floor(1, x, y, z, 0, &sm);   /* (its floor, as a step's: Footsteps by floor on) */
        if (sf && (use = soft_pick(sm, sf->name, &sg, &soft_set, &soft_take)) != 0) {
            floor = sf, fmat = sm, g = sg, ev_soft = 1;
            if (vol >= 0 && base > 0 && vol != base) g *= powf((float)vol / (float)base, VEL_GAIN);   /* (as every step) */
        }
    }
    if (!use) use = event_buffer(fx, vol, base, floor, fmat, &g);
    g *= dg;   /* (the distance: exact, in metres) */
    if (sg != 1.0f) g *= ev_soft ? sg / SOFT_GAIN : sg;   /* (Creature size loudness: its size's gain, a soft step's in place of SOFT_GAIN) */
    if (fx == 1 || fx == 2 || ev_soft) {   /* UWPORT_STEP_LOG=1 (the checks): every footstep, whose, the floor it took, its level */
        static int sl = -1;
        if (sl < 0) { const char *e = getenv("UWPORT_STEP_LOG"); sl = e && *e == '1'; }
        if (sl && ev_soft) RLOG_I("audio", "step: creature soft (item 0x%02X) fx %d at (%.2f, %.2f) from (%.2f, %.2f) floor %s take %s/%02d vol %d gain %.4f (x %.2f)",
                                  item & 0xFF, fx, x, z, lis[0], lis[2], floor->name, soft_set, soft_take, vol, g, SOFT_GAIN);
        else if (sl) RLOG_I("audio", "step: %s fx %d at (%.2f, %.2f) from (%.2f, %.2f) floor %s vol %d gain %.4f%s",
                       x < 0 ? "player" : "creature", fx, x, z, lis[0], lis[2], floor ? floor->name : "(none)", vol, g, use ? "" : " (not played)");
    }
    if (!use) return;
    k = event_source(fx);
    g = event_source_set(k, fx, x, y, z, pan, vol, by_vel, use, g);
    ac_source_start(k, x, y, z, x < 0);   /* (the acoustics: its own first filter, before it sounds) */
    event_plain_or_echoes(k, fx, x, y, z, pan, plain, use, g, floor);
    A.alSourcePlay(src[k]);
    if (snd_log_on() && x >= 0) snd_event_line(k, fx, x, z, g, ev_soft);   /* (Ctrl+L: the sound heard, not your own) */
    {   /* (the checks: UWPORT_SRC_LOG=1, each sound as it starts: why it is heard or not) */
        static int sl = -1;
        if (sl < 0) { const char *e = getenv("UWPORT_SRC_LOG"); sl = e && *e == '1'; }
        if (sl) {
            float gain_now = g;   /* (the gain the event set) */
            RLOG_I("audio", "src: fx %d source %d %s at (%.2f, %.2f) from (%.2f, %.2f) gain %.4f wanted %.4f %.4f %.4f now %.4f %.4f %.4f raised %d steam %d delay %.1f ms",
                   fx, k, x < 0 ? "here" : "placed", x, z, lis[0], lis[2], gain_now, AC.gt[k][0], AC.gt[k][1], AC.gt[k][2],
                   AC.g[k][0], AC.g[k][1], AC.g[k][2], AC.raised[k], HI.on ? HI.voice[k] : -2, AC.dly[k] * 1000.0f);
        }
    }
}

/* everything stopped and soft_oal.dll let go */
void uwaudio_shutdown(void)
{
    stop_all();
    if (A.dll) FreeLibrary(A.dll);
    memset(&A, 0, sizeof A);
}

/* the effects our audio plays itself now (bit n: SOUNDS.DAT entry n rendered and the module on): the backend hands it
   to the game (port_fx_control) so that the music driver's copy is silent */
/* uwaudio_stand_down(1): the game's own sound device is not the Roland (the Esc menu's "Music and effects device":
   Ad Lib, a Sound Blaster, the PC speaker), so the effects are that device's and our Roland renderings stay out of
   it: nothing is taken, the game's driver plays every effect itself (unplaced, as the original) */
void uwaudio_stand_down(int yes) { InterlockedExchange(&stand_down, yes != 0); }
unsigned long long uwaudio_taken(void)
{
    if (!on) return 0;
    return wav_mask | (stand_down ? 0 : (unsigned long long)InterlockedOr64(&M.ready, 0));
}

void uwaudio_level_change(void) { if (HI.on) uwst_level_change(); }
void uwaudio_volume(float g)
{
    gain = g < 0 ? 0 : g > 1 ? 1 : g;
    if (on) A.alListenerf(AL_GAIN, listener_gain());
}

/* the loopback WAV of a hidden check (UWPORT_FX_LOOPBACK): the frames of the time passed since the last call rendered
   through OpenAL into the file (a second at most a call) */
void uwaudio_pump(void)
{
    static short blk[4096 * 2];
    LARGE_INTEGER now;
    unsigned frames;
    if (on && AC.on && !lbfile) {   /* a sound card: the acoustics stepped by the clock (a tenth of a second at most a call) */
        QueryPerformanceFrequency(&lbfreq), QueryPerformanceCounter(&now);
        double dt = (double)(now.QuadPart - AC.clock.QuadPart) / (double)lbfreq.QuadPart;
        AC.clock = now;
        ac_step(dt > 0.1 ? 0.1f : (float)dt);
        return;
    }
    if (!on || !lbfile || !A.render) return;
    QueryPerformanceCounter(&now);
    frames = (unsigned)((double)(now.QuadPart - lbtime.QuadPart) * lbrate / (double)lbfreq.QuadPart);
    if (frames > lbrate) frames = lbrate;
    lbtime = now;
    while (frames) {
        unsigned k = frames > 4096 ? 4096 : frames;
        render_frames(blk, (int)k);
        if (fwrite(blk, 4, k, lbfile) != k) {
            static int said;
            if (!said++) RLOG_E("audio", "the loopback WAV: write failed: %s", rlog_errno());
        }
        lbframes += k, frames -= k;
    }
}

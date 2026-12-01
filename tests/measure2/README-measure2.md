# Harness 2 (measure2): the sound test harness for PLAN-rays-paths.md step 1

The old harness (measure.c, run.py, build.sh / build_merge.sh, uwsteam_m.c) is untouched and still reproduces its
tables. Harness 2 sits beside it.

## Files

| file | what it is |
|---|---|
| measure2.c | the harness: the scenes, the signals, the renders, the stereo capture, the band filters, the onset, the geometry probe and the CPU scene |
| make_m2.py | makes uwsteam_m2.c from the game's own X:\uwr\port\win32\uwsteam.c: make_m.py's read-only hooks, plus a hook on the direction handed to the binaural effect (be.direction), plus the FNV-1a hashes of every game source the build uses |
| build2.sh | runs make_m2.py, then clang (the same command as build_merge.sh) to make measure2.exe |
| run2.py | runs every scene hidden, one process each, one at a time; reads the WAVs (ITD, ILD, early direction); writes results2-LABEL.md / .json / .txt and out2\LABEL\*.wav |
| rules2.py | the fixed pass/fail rules, read from results2-LABEL.json; exit code 1 on any counted FAIL |
| wavenv.py | a helper: a WAV's energy envelope, 10 ms a line |

## Build and run (Git Bash; hidden, no GPU, one run at a time)

```
sh X:/uwr/work/steps/measure/build2.sh
python -I X:/uwr/work/steps/measure/run2.py base                                     # the game as it comes
MEASURE_CORNER_OFF=1 python -I X:/uwr/work/steps/measure/run2.py base_off --old cornoff
python -I X:/uwr/work/steps/measure/rules2.py base
python -I X:/uwr/work/steps/measure/rules2.py NEWLABEL --ref base                    # a later step, rows Off: must equal base
```

run2.py sets UWPORT_OFFSCREEN=1 and UWPORT_FX_SIMTHREADS=2 for every run. The other MEASURE_ switches of measure.c
pass through (MEASURE_CORNER_OFF, MEASURE_SET_LEVELS, MEASURE_DOOR, MEASURE_PLANK_DB, ...). A full run is about 40
processes, a few minutes.

**Stale builds are refused.** measure2.exe hashes uwsteam.c, uwsteam.h, uwacoustic.c/.h, uwacmat.c/.h, uwnear.c/.h,
rlog.c/.h at start and exits 3 ("stale: ...") when any differs from the build. Run build2.sh again then.

Other modes of measure2.exe: `measure2.exe <dir> geom` prints where each scene's sound is heard from by
uwacoustic.c alone (no Steam Audio, instant); `measure2.exe <dir> cpu N` is the CPU scene.

Step 2 (2026-11-30): every scene (and geom) also prints "PN" / "P" lines, the paths uwac_paths finds (type, id,
arrival point and its azimuth, length, gains, bends); results2-LABEL.md lists them under "Paths". In the CPU scene
`MEASURE2_PATHS=1` works out each source's paths every tick and counts the id changes where the topology (the
paths' types and bends) stayed the same ("PID" line); run2.py runs it as a third CPU run.

## Scenes

Grid 64 x 64, one tile 2.4 m, the ear 0.64 tile up, the source lifted 0.3 off the floor (uwac_lift). Each scene has
a reference: the five old scenes use the old clear line at the same distance (as the old harness); every new
scene has a **clear twin**, the same source, listener and facing with every tile of its box open and no door.

| # | name | sizes | what |
|---|---|---|---|
| 0-4 | rock, shut, open, clear, corner | 3, 7 tiles apart | measure.c's five, unchanged (facing east, the source behind). corner is the "gap corner" |
| 5 | lcorner | 3, 5 tiles from the corner | a 1-tile corridor bending 90 deg, facing the corner |
| 6 | tjunc | 3, 5 | the same with a third arm |
| 7 | plank | 2 m | a shut plank door, listener 2 m in front, source 2 m behind, in line |
| 8 | winding | 3, 5 | a 1-tile way east, north, east (two bends) |
| 9 | offaxis | 3, 5 | an open doorway, the source seen through it 2 in 3 off the door's axis |
| 10 | wide | 0.6, 1.5 tiles past the corner | a 3-wide corridor bending 90 deg, the listener hugging the inner wall (the walked way's tile middle is far from the edge here) |
| 11 | doorside | 1.5, 2.5 tiles beside the door | an open doorway, the source round its side, the listener hugging the wall |
| 12 | plankside | 1, 2 tiles aside | the shut plank door, the rat behind it and to the side |
| 13 | sweep | -2 to 2 tiles across, quarter steps | (step 4) the shut door (MEASURE_DOOR planks or iron), listener 2 m in front, the rat 2 m behind and moved across; run2.py runs 17 positions for each door and one clear twin (the rat in line, no door) that every position is read against; the table "Sweep behind a shut door". Scene lines "S" give the door's slot from the geometry (the plane x 16.5, the opening z 14.25-14.75, the floor 0: the point nearest the straight line) |

## Signals

- b300, b2k5, b12k: seeded white noise through an octave band-pass (4th-order slopes, fc/sqrt2 to fc*sqrt2), 125 ms
  under a footstep's envelope (2 ms attack, 35 ms decay). Read back through the same octave filter.
- burst: 2 ms of seeded white noise under a Hann window, with 200 ms of silence after it. Read broadband. (A sound
  of only about two blocks gets **no echo at all** in uwsteam.c: the burst with 10 ms after it rang at -450 dB.
  MEASURE2_BURST_TAIL=10 shows it.)
- step: the game's stone step (step01.wav), read broadband.

Each signal is rendered three ways at the game's echo timing (the listener's response for 3 blocks, then a run every
7: the old "game3"): **dry** (the sound itself at 0.80, echo off), **echo** (the echoes at 0.08, the sound off),
**both** (the user's mix). Echo and both are the mean of three renders (the echoes vary with the threads); dry is one.

## The table (results2-LABEL.md)

| column | meaning |
|---|---|
| case, d | the scene and its size (see above) |
| band | the signal (and so the band it is read in) |
| dry / echo / both | energy in dB against the reference's **both**-mix, same band. So dry and echo are the two parts of one scale, and their power sum is the both |
| echo-dry | echo less dry over the whole render (dB): positive means the echo is the louder part |
| early echo-dry | the same over the first 50 ms only (the Haas window: a lag more than about 10 dB above the lead takes the direction) |
| az handed | the azimuth the game hands to Steam Audio's binaural effect for the sound itself (be.direction, logged by the hook), deg, 0 ahead, + right, +-180 behind. "raised": our way round a corner raised it; "+paths": Steam Audio's paths play too (their direction is in their ambisonics, not this number) |
| az src / az edge | the azimuth of the source itself, and of the opening or edge the sound should come from (the inner corner, the door's middle, the gap's last corner) |
| el handed | the elevation handed, deg |
| ITD dry us (lat) | GCC-PHAT ITD of the dry burst, 200-1500 Hz, the first 6 ms after onset, + right; in brackets the lateral angle by the Woodworth sphere, its scale fitted on this run's dry renders. **Circular**: our own renderer, the direction we passed in. A sanity check only |
| ILD dry dB | left less right over the same 6 ms, + left louder |
| mix 0-50 ms lat | the lateral angle (ITD ruler as above) of the both-mix's first 50 ms: the one non-circular direction here, since the echo's direction comes from Steam Audio's ambisonic IR, not from a number we pass |
| echo first lat (ms) | the lateral angle of the echo-only render's first strong 6 ms, and when that part starts |
| onset ms (vs clear) | the first arrival in the both-mix (the 1 ms RMS reaching -20 dB of its peak), ms after the sound starts, and against the reference. The game delays nothing by distance, so this is the renderer's own latency |

Lateral angles are what ITD/ILD can see: front and back look the same. The old scenes face away from the source
(as measure.c), so their lateral angles are near 0.

Below the table: the five old scenes against the old harness's json (tones there, noise here; only the step is the
same signal), and the CPU table.

## The CPU scene

`measure2.exe <dir> cpu N`: N sources walking up and down the wide corridor's west arm, the listener walking up and
down its north arm, both at 2 m/s, every source within the way finder's 10 tiles; on each 100 ms tick uwaudio.c's
work for each source (uwac_lift, uwac_path_round, uwac_waypoint when raised), timed by QueryPerformanceCounter,
150 ticks. run2.py runs it twice: once for the times, once with UWPORT_TAUT_LOG=1 to count taut cache misses per
tick (each "taut:" line on stderr is one taut_pull, which is a miss).

## The rules (rules2.py), fixed before any tuning

| # | rule | cases |
|---|---|---|
| 1 | the old harness reproduced: the step's dry within 0.2 dB of the old direct (+paths); with --ref, every case's dry within 0.2 dB and echoes within 1 dB of the ref run | the old five; all |
| 2 | a solid wall at least 60 dB below clear, every band, burst and step, dry and both | rock |
| 3 | round a corner: handed azimuth within 15 deg of the edge and at least 30 deg from the source (SKIP when the source and edge are under 30 deg apart) | lcorner, tjunc, corner, wide, doorside |
| 4 | the plank door no louder than af2859c (-20.5 / -26.1 / -32.2, +0.5 dB) in any band; high less low at least 6 dB under open's; [step 4, not counted] heard within 15 deg of the door and from below | shut, plank, plankside |
| 5 | an open doorway straight through: 0 dB within 0.2, every band | open |
| 6 | the longer way quieter than the L-corner (mid band, both-mix) at the same legs | winding against lcorner |
| 7 | Haas: in the first 50 ms the echo at most 10 dB above the dry (each band and the step; SKIP when both are under -60) | all |
| 8 | through rock, the first 50 ms of the mix and the echo's own first strong part never within 15 deg (lateral) of the source (SKIP when the source and the edge are under 15 deg apart laterally, or silent) | the scenes with rock on the straight line |
| 9 | the CPU scene's worst tick at most 1 ms, misses included | 8 and 16 sources |
| 10 | (step 4, written before its code) the sweep: no two neighbouring positions more than 6 dB apart in any band (dry and both); none more than 1 dB louder than the rat in line | sweep, planks and iron |
| 11 | (step 4, written before its code) heard from under the door: the handed direction within 15 deg (3D) of the slot, its elevation under 0, nearer the slot than the source where those are 15 deg apart or more; the high band at least 6 dB under an open door's and high less low 6 dB under open's; a plank door no louder than af2859c's plank_2 (+0.5) in any band | shut, plank, plankside, the sweep |

## Step 4 switches (after the review of step 4)

MEASURE2_DOOR_GAP_OFF=1, MEASURE2_DOOR_WAY_OFF=1: the rows Sound under doors and Ways through doors Off (On as they
come). Each bend counts is Off as it comes (until the user's ear test): MEASURE2_BEND_EACH_ON=1 turns it On
(MEASURE2_BEND_EACH_OFF=1 is still read, and keeps it Off). MEASURE2_DOOR_GAP_LEVEL=0/1/2: Sound under doors level
Today / -4 dB / Physics. Scene 14 (sweeploop): the sweep with a corridor over the top joining the rooms, a rat beside
the door with a long way round as well; run2.py runs it for the plank door ("loopplanks" in the json). The CPU scene
with MEASURE2_CPU_DOOR=1: the sources walk room A behind the shut plank door, the listener room B; run2.py runs it
for 8 and 16 sources after the corner's ("8 by a door", "16 by a door"). geomsweep.sh prints our gains across the
sweeps from uwacoustic.c alone (no Steam Audio; run it in work\steps\measure, where measure2.exe is).
UWPORT_TAUT_LOG=1 also prints each "slot way" (the way to the slot and from it) when it is worked out, and why a kept
door way was not used ("door way: ...").

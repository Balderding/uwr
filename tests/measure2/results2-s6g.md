# Harness 2 results: s6g

Environment: as it comes (no MEASURE_ switches)

Levels: dB against the reference's both-mix (the old clear line at the same distance for the five old scenes, else the scene's clear twin), each band read through its own octave filter. ITD ruler: Woodworth scale k = none s (fitted on this run's dry renders, so the dry ITD column is circular: a check only).

| case | d | band | dry | echo | both | echo-dry | early echo-dry | az handed | az src | az edge | el handed | ITD dry us (lat) | ILD dry dB | mix 0-50 ms lat | echo first lat (ms) | onset ms (vs clear) |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|

## The five old scenes against the old harness (results-cornon3.json)

Old: tone bursts at 250 Hz / 2.5 kHz / 14 kHz, direct (+paths) against the clear direct, and the final mix (game3 timing) against the clear final. New: noise octaves at 300 Hz / 2.5 kHz / 12 kHz, dry against the clear dry, both against the clear both. Only the step is the same signal in both.

| case | d | band (old tone / new noise) | old direct | new dry | diff | old final game3 | new both | diff |
|---|---|---|---|---|---|---|---|---|

## CPU: sources walking a corridor round a corner, the listener walking too (100 ms ticks, 15 s)

| sources | mean tick ms | worst tick ms | mean uwac_path_round ms | worst uwac_path_round ms | taut misses (all) | worst misses in a tick | ticks with a miss |
|---|---|---|---|---|---|---|---|
| 8 | 0.158 | 0.278 | 0.146 | 0.264 | 828 | 8 | 149 of 150 |
| 16 | 0.284 | 0.540 | 0.271 | 0.527 | 1646 | 15 | 149 of 150 |
| 8 by a door | 0.128 | 0.390 | 0.116 | 0.377 | 121 | 8 | 53 of 150 |
| 16 by a door | 0.218 | 0.537 | 0.206 | 0.525 | 144 | 12 | 48 of 150 |

The paths' ids (uwac_paths, step 2), each source tick to tick: a tick whose ways keep their types and bends (the same topology) should keep their ids.

| sources | source-ticks compared | topology changed | paths with the same topology | their id changed |
|---|---|---|---|---|
| 8 | 1192 | 45 | 2031 | 0 |
| 16 | 2384 | 85 | 4114 | 0 |
| 8 by a door | 1192 | 24 | 1168 | 0 |
| 16 by a door | 2384 | 44 | 2340 | 0 |

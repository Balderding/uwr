# Harness 2 results: tl_pre

Environment: MEASURE2_NOSIM=1, MEASURE2_TICK_LATE=1

Levels: dB against the reference's both-mix (the old clear line at the same distance for the five old scenes, else the scene's clear twin), each band read through its own octave filter. ITD ruler: Woodworth scale k = 85687681279.016312 s (fitted on this run's dry renders, so the dry ITD column is circular: a check only).

| case | d | band | dry | echo | both | echo-dry | early echo-dry | az handed | az src | az edge | el handed | ITD dry us (lat) | ILD dry dB | mix 0-50 ms lat | echo first lat (ms) | onset ms (vs clear) |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| rock | 3 | b300 | -0.9 | -300.0 | -0.9 | -299.1 | -309.8 | -180.0 | -180.0 | -180.0 | -6.5 | -23 (-0) | 0.8 | -0.0 |  | 3.38 (+0.00) |
| rock | 3 | b2k5 | -2.9 | -300.0 | -2.9 | -297.1 | -308.4 |  |  |  |  |  |  |  |  |  |
| rock | 3 | b12k | -2.7 | -300.0 | -2.7 | -297.3 | -307.4 |  |  |  |  |  |  |  |  |  |
| rock | 3 | burst | 0.0 | -300.0 | 0.0 | -300.0 | -305.6 |  |  |  |  |  |  |  |  |  |
| rock | 3 | step | -1.2 | -300.0 | -1.2 | -298.8 | -320.1 |  |  |  |  |  |  |  |  |  |
| rock | 7 | b300 | -0.9 | -300.0 | -0.9 | -299.1 | -309.9 | -180.0 | -180.0 | -180.0 | -2.8 | -19 (-0) | 0.6 | -0.0 |  | 3.38 (+0.00) |
| rock | 7 | b2k5 | -2.9 | -300.0 | -2.9 | -297.1 | -308.3 |  |  |  |  |  |  |  |  |  |
| rock | 7 | b12k | -2.7 | -300.0 | -2.7 | -297.3 | -307.3 |  |  |  |  |  |  |  |  |  |
| rock | 7 | burst | 0.0 | -300.0 | 0.0 | -300.0 | -305.5 |  |  |  |  |  |  |  |  |  |
| rock | 7 | step | -1.2 | -300.0 | -1.2 | -298.8 | -320.3 |  |  |  |  |  |  |  |  |  |
| clear | 3 | b300 | 0.0 | -300.0 | 0.0 | -300.0 | -310.5 | -180.0 | -180.0 | -180.0 | -6.5 | -23 (-0) | 0.8 | -0.0 |  | 3.38 (+0.00) |
| clear | 3 | b2k5 | 0.0 | -300.0 | 0.0 | -300.0 | -311.0 |  |  |  |  |  |  |  |  |  |
| clear | 3 | b12k | 0.0 | -300.0 | 0.0 | -300.0 | -309.7 |  |  |  |  |  |  |  |  |  |
| clear | 3 | burst | 0.0 | -300.0 | 0.0 | -300.0 | -305.6 |  |  |  |  |  |  |  |  |  |
| clear | 3 | step | 0.0 | -300.0 | 0.0 | -300.0 | -321.2 |  |  |  |  |  |  |  |  |  |
| clear | 7 | b300 | 0.0 | -300.0 | 0.0 | -300.0 | -310.6 | -180.0 | -180.0 | -180.0 | -2.8 | -19 (-0) | 0.6 | -0.0 |  | 3.38 (+0.00) |
| clear | 7 | b2k5 | 0.0 | -300.0 | 0.0 | -300.0 | -310.9 |  |  |  |  |  |  |  |  |  |
| clear | 7 | b12k | 0.0 | -300.0 | 0.0 | -300.0 | -309.7 |  |  |  |  |  |  |  |  |  |
| clear | 7 | burst | 0.0 | -300.0 | 0.0 | -300.0 | -305.5 |  |  |  |  |  |  |  |  |  |
| clear | 7 | step | 0.0 | -300.0 | 0.0 | -300.0 | -321.5 |  |  |  |  |  |  |  |  |  |

## The five old scenes against the old harness (results-cornon3.json)

Old: tone bursts at 250 Hz / 2.5 kHz / 14 kHz, direct (+paths) against the clear direct, and the final mix (game3 timing) against the clear final. New: noise octaves at 300 Hz / 2.5 kHz / 12 kHz, dry against the clear dry, both against the clear both. Only the step is the same signal in both.

| case | d | band (old tone / new noise) | old direct | new dry | diff | old final game3 | new both | diff |
|---|---|---|---|---|---|---|---|---|
| rock | 3 | low / b300 | -90.9 | -0.9 | +89.92 | -90.9 | -0.9 | +89.91 |
| rock | 3 | mid / b2k5 | -100.1 | -2.9 | +97.19 | -100.1 | -2.9 | +97.19 |
| rock | 3 | high / b12k | -100.9 | -2.7 | +98.22 | -100.9 | -2.7 | +98.22 |
| rock | 3 | step / step | -90.8 | -1.2 | +89.62 | -90.8 | -1.2 | +89.60 |
| rock | 7 | low / b300 | -90.9 | -0.9 | +89.92 | -90.9 | -0.9 | +89.91 |
| rock | 7 | mid / b2k5 | -100.1 | -2.9 | +97.18 | -100.1 | -2.9 | +97.18 |
| rock | 7 | high / b12k | -100.9 | -2.7 | +98.22 | -100.9 | -2.7 | +98.22 |
| rock | 7 | step / step | -90.8 | -1.2 | +89.56 | -90.8 | -1.2 | +89.55 |
| clear | 3 | low / b300 | 0.0 | 0.0 | +0.00 | 0.0 | 0.0 | +0.00 |
| clear | 3 | mid / b2k5 | 0.0 | 0.0 | +0.00 | 0.0 | 0.0 | +0.00 |
| clear | 3 | high / b12k | 0.0 | 0.0 | +0.00 | 0.0 | 0.0 | +0.00 |
| clear | 3 | step / step | 0.0 | 0.0 | +0.00 | 0.0 | 0.0 | +0.00 |
| clear | 7 | low / b300 | 0.0 | 0.0 | +0.00 | 0.0 | 0.0 | +0.00 |
| clear | 7 | mid / b2k5 | 0.0 | 0.0 | +0.00 | 0.0 | 0.0 | +0.00 |
| clear | 7 | high / b12k | 0.0 | 0.0 | +0.00 | 0.0 | 0.0 | +0.00 |
| clear | 7 | step / step | 0.0 | 0.0 | +0.00 | 0.0 | 0.0 | +0.00 |

## Paths (uwac_paths, step 2: logged only)

Type 0 the straight line (clear or through rock), 1 through a shut leaf, 2 round the edges (heard from the last edge, nudged 0.05 tile into the open), 3 under a door. Azimuth in the listener's frame (0 ahead, + right); length in tiles; gains by band as today's sums give them.

| case | d | way | type | id | arrive az (el) | az src | az edge | length | gain dB (300 / 2.5k / 12k) | bends |
|---|---|---|---|---|---|---|---|---|---|---|
| rock | 3 | 0 | 0 | 050c5d1f | -180.0 (-6.5) | -180.0 | -180.0 | 3.02 | -120.0 / -inf / -inf | 0 |
| rock | 7 | 0 | 0 | 050c5d1f | -180.0 (-2.8) | -180.0 | -180.0 | 7.01 | -120.0 / -inf / -inf | 0 |
| clear | 3 | 0 | 0 | 050c5d1f | -180.0 (-6.5) | -180.0 | -180.0 | 3.02 | 0.0 / 0.0 / 0.0 | 0 |
| clear | 7 | 0 | 0 | 050c5d1f | -180.0 (-2.8) | -180.0 | -180.0 | 7.01 | 0.0 / 0.0 / 0.0 | 0 |

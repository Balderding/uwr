# Harness 2 results: tl_post

Environment: MEASURE2_NOSIM=1, MEASURE2_TICK_LATE=1

Levels: dB against the reference's both-mix (the old clear line at the same distance for the five old scenes, else the scene's clear twin), each band read through its own octave filter. ITD ruler: Woodworth scale k = 85687670356.518463 s (fitted on this run's dry renders, so the dry ITD column is circular: a check only).

| case | d | band | dry | echo | both | echo-dry | early echo-dry | az handed | az src | az edge | el handed | ITD dry us (lat) | ILD dry dB | mix 0-50 ms lat | echo first lat (ms) | onset ms (vs clear) |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| rock | 3 | b300 | -98.2 | -300.0 | -98.2 | -201.8 | -211.6 | -180.0 | -180.0 | -180.0 | -6.5 | -23 (-0) | 0.8 | -0.0 |  | 3.38 (+0.00) |
| rock | 3 | b2k5 | -101.4 | -300.0 | -101.4 | -198.6 | -209.6 |  |  |  |  |  |  |  |  |  |
| rock | 3 | b12k | -101.4 | -300.0 | -101.4 | -198.6 | -208.4 |  |  |  |  |  |  |  |  |  |
| rock | 3 | burst | -100.0 | -300.0 | -100.0 | -200.0 | -205.6 |  |  |  |  |  |  |  |  |  |
| rock | 3 | step | -97.6 | -300.0 | -97.6 | -202.4 | -223.5 |  |  |  |  |  |  |  |  |  |
| rock | 7 | b300 | -98.2 | -300.0 | -98.2 | -201.8 | -211.7 | -180.0 | -180.0 | -180.0 | -2.8 | -19 (-0) | 0.6 | -0.0 |  | 3.38 (+0.00) |
| rock | 7 | b2k5 | -101.4 | -300.0 | -101.4 | -198.6 | -209.5 |  |  |  |  |  |  |  |  |  |
| rock | 7 | b12k | -101.4 | -300.0 | -101.4 | -198.6 | -208.3 |  |  |  |  |  |  |  |  |  |
| rock | 7 | burst | -100.0 | -300.0 | -100.0 | -200.0 | -205.5 |  |  |  |  |  |  |  |  |  |
| rock | 7 | step | -97.5 | -300.0 | -97.5 | -202.5 | -223.8 |  |  |  |  |  |  |  |  |  |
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
| rock | 3 | low / b300 | -90.9 | -98.2 | -7.34 | -90.9 | -98.2 | -7.35 |
| rock | 3 | mid / b2k5 | -100.1 | -101.4 | -1.36 | -100.1 | -101.4 | -1.36 |
| rock | 3 | high / b12k | -100.9 | -101.4 | -0.50 | -100.9 | -101.4 | -0.50 |
| rock | 3 | step / step | -90.8 | -97.6 | -6.74 | -90.8 | -97.6 | -6.76 |
| rock | 7 | low / b300 | -90.9 | -98.2 | -7.34 | -90.9 | -98.2 | -7.35 |
| rock | 7 | mid / b2k5 | -100.1 | -101.4 | -1.36 | -100.1 | -101.4 | -1.36 |
| rock | 7 | high / b12k | -100.9 | -101.4 | -0.50 | -100.9 | -101.4 | -0.50 |
| rock | 7 | step / step | -90.8 | -97.5 | -6.71 | -90.8 | -97.5 | -6.73 |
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

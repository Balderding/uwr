# EAX reverb on High, and classic EAX rooms: design (2026-12-02)

## Why

The user remembers their old Sound Blaster with EAX as sounding "way better than today's sound" and said "I wish we had
EAX back". Today uwr has two separate room sounds. **Acoustics On** uses OpenAL Soft's EAX reverb (the same reverb
model Creative's cards ran), set from what the room rays measure. **Acoustics High** switches that reverb off and uses
Steam Audio's traced echoes, which are accurate but can sound drier and smaller. The user chose **option 3**: the
classic EAX room sound, played as a layer under High's walls, corners, muffling and traced echoes, with their own rows.

## Goals

1. **EAX reverb on High:** OpenAL Soft's EAX reverb plays as a layer together with Steam Audio's echoes, with a row
   for how much.
2. **Classic EAX rooms:** like the late-90s games, each place is given one of the named EAX presets (Cave, Stone
   corridor, Hall, Sewer pipe...). The preset is chosen automatically from what the room rays measure, not placed by
   hand.
3. Both work on Acoustics On too (On already has the reverb; the style row applies there).
4. The rich, "designed" feel the user remembers, without losing High's accuracy: a sound hidden by rock still does not
   ring in your room, and a muffled sound's reverb is muffled the same way.

## Non-goals

- Hardware EAX, or the EAX programming interface for other games (DSOAL does that for old games; separate from uwr).
- Changing Steam Audio's own echoes.
- Presets placed by hand per area of the map.
- Any change to the game's rules, or to how sounds are muffled or found round corners.

## Anti-goals (a failure even if it works)

- A muddy double reverb that hides footsteps and voices.
- Reverb heard from a sound behind solid rock (the 12-01 "rock leak" must not come back through the reverb).
- Any new crackle in a crowd: the layer must not add work to Steam Audio's echo feed.
- Any change with the rows Off: Off must sound exactly as today.
- Taking focus or making sound during checks (runs stay offscreen and silent).

## The approaches considered

1. **EAX layer on High** (measured values only): smallest change; the reverb follows the room rays as On does today.
2. **Classic EAX rooms** (named presets chosen from the measurements): the old-games sound; needs a choice table.
3. **Both (chosen by the user, 2026-12-02):** option 2's presets as option 1's layer, plus the measured style kept as
   a choice. Two rows, each Off = today.

## The design

### Rows (Esc menu, Sound tuning, "With Acoustics On or High")

| Row | Values | Default | Off / today |
|---|---|---|---|
| **EAX reverb on High** | Off, 10% to 200% (steps of 10) | Off until the user's ear test, then the user picks | Off: High exactly as today |
| **Reverb style** | Measured / Classic EAX rooms | Measured | Measured: today's reverb from the rays |

- "EAX reverb on High" is shown on High only. On already plays the reverb (its level is the existing Reverb level).
- "Reverb style" is shown on On and High (on High it only matters with the EAX row above Off).
- Settings keys (settings.txt): `acoustics_eax_high` (0 = Off, else percent) and `acoustics_reverb_style`
  (0 Measured, 1 Classic). Builder's call if they fit the existing names better.

### The layer on High

- `ac_room()` returns early on High today ([uwaudio.c ac_room](../../../port/win32/uwaudio.c)). With the EAX row above
  Off, it runs on High too, and the slot's gain is the row's level.
- **The silent copy problem:** on High, OpenAL's copy of a sound Steam Audio plays is silenced with `AL_GAIN 0`
  (`event_plain_or_echoes`, `if (took)`). That also silences its send into the reverb. With the layer on, the copy
  must instead keep its gain and have its **direct path** silenced (a direct filter at gain 0), while its **send**
  keeps the occlusion filter (`ac_filter_apply`), so the reverb hears it muffled exactly as the walls say. With the
  layer Off, the `AL_GAIN 0` line runs as today.
- The direct-off filter and the occlusion send filter must both be kept up to date where `ac_filter_apply` runs
  today, so a sound moving behind a wall mid-play loses its reverb too.
- OpenAL Soft renders the reverb through its own headphone head (HRTF) or the speakers; Steam Audio's stream is
  untouched.

### Classic EAX rooms

- The presets come from OpenAL Soft's `efx-presets.h` (OpenAL Soft 1.25.2, include/AL/efx-presets.h, LGPL header of preset numbers:
  credit in THIRD-PARTY-NOTICES.md). All of a preset's EAX reverb fields are applied, not only today's five
  (decay, decay HF/LF ratio, reflections delay, late delay).
- **The choice table** (a proposal; the builder settles the exact limits and logs every choice): from the room
  probe's measurements (`uwac_room`: rt60 low/mid/high, mean free path, first echo distance) and the room's main
  material (rock, dressed stone, wood, water, as `uwacmat` knows):
  - rock, small → CASTLE_ALCOVE / CASTLE_CUPBOARD; rock, medium → STONEROOM; rock, large → CAVE
  - long narrow passage (if the probe can tell; see below) → STONECORRIDOR or CASTLE_LONGPASSAGE
  - dressed stone or marble, large → CASTLE_HALL, very large/high → CHAPEL or DOME_TOMB
  - much water → SMALLWATERROOM, or SEWERPIPE in a narrow wet passage
  - wood → WOODEN_SMALLROOM / WOODEN_MEDIUMROOM
  - fallback → GENERIC
- **Passages:** `UwaRoom` may not say whether a space is long and narrow. If not, the probe's rays get a length
  spread (shortest against longest ray before its first hit) added to `UwaRoom`, inside the existing probe, no new
  rays. The builder may leave passages out of the first step if this grows.
- **Changes between rooms** are eased with the existing Room change time row (`TU.ease`), over every field, never
  a jump. A choice changes only after the listener has been in the new room a moment (hysteresis), so a doorway does
  not flip between two presets.
- Each new choice is logged once: `audio: eax room: CAVE (rt60 2.1 s, path 6.3 m, rock)`.
- On High, the existing Ring time / delay dials stay hidden; the presets are used as they are (only the level row
  scales them).

### Checks and pass marks (written before the code; the user's rule: compile and launch, the ear test is theirs)

1. It compiles (Windows, and the Linux cross-build).
2. The exe launches hidden and silent (offscreen, loopback to a file, `--no-audio`) and runs 30 s with exit 0, once
   with both rows Off and once with EAX reverb on High 100% and Classic rooms.
3. With both rows Off, the log shows no `eax room:` line and no EAX slot activity on High (today's path).
4. With the rows on, a hidden walk through the rat2 test save logs at least one `eax room:` choice, and the loopback
   file has a reverb tail after a step (energy 200-800 ms after it above the rows-Off run).
5. A sound behind solid rock gives no reverb tail (the rock-leak check, rat2's wall position, rows on).
6. The crowd stress mark (crowd_run.py, 6 alternating pairs) shows no more dry-outs with the layer on than off.

Then the user listens, sets the default level, and says whether Classic or Measured becomes the default.

## Settled after the builder check (2026-12-02; the designer's calls, for the user to check)

1. **Levels.** "EAX reverb on High" is the layer's own level and does not depend on Reverb level (`acoustics_wet`):
   on High the slot runs whenever this row is above Off, even at Reverb level 0. That gate stays as today when the row
   is Off. 100% means as loud as On's reverb at its defaults (reverb gain 32%, Reverb level 100%). 110-200% raises
   the effect's own gain, the slot staying at 1; where that gain is already 1 the rest goes on the layer's send to the
   reverb (per source), so 200% really is louder. In Classic, a preset's own gain is multiplied by 32% / GENERIC's
   gain, so presets keep their differences against each other while sitting at today's level.
2. **Classic on Acoustics On.** Classic uses the presets as they are on On too: the Ring time and delay dials
   (decay, decay HF/LF, reflections delay, late delay) are hidden while Classic is picked, and come back with
   Measured, keeping the user's values. Reverb level and Reverb strength still apply. **One path** in `ac_room` for
   both modes. Switching back to Measured sets every field Classic touched back to OpenAL's defaults, then today's
   five, so Measured stays exactly today.
3. **The probe's material.** Approved as part of Classic: the existing room rays also count which material each
   first hit is (walls and floor), no new rays. The values the probe returns today stay the same, so On's measured
   reverb is unchanged. Classes: rock = rock and dirt; dressed stone = stone, brick, marble, plaster and metal;
   wood = wood; water = water and lava floor hits. "Much water" = at least a third of floor hits. The main class
   is the one with most hits.
4. **Checks with Steam Audio taking the sound.** Checks 2, 4 and 5 run with headphones forced
   (`UWPORT_FX_HRTF=1`), and the log shows Steam Audio taking each sound (`took`), so the new direct-off and
   send-filter path is the one checked. The `--no-audio` flag in rat2.py doesn't stop OpenAL's loopback (the 12-01
   runs used it and wrote al.wav), so it stays.
5. The crowd mark (check 6) runs only when the user isn't using the machine (it is heavy). Otherwise it waits.

## Left to the builder

- The exact choice table limits, and whether passages make the first step.
- Exact key names, and where the presets' numbers live in our code (a copied table, with credit).
- Whether the layer's slot is the existing `AC.slot` / `AC.effect` (likely) or a second one.

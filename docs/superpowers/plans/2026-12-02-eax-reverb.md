# EAX reverb on High and classic EAX rooms: Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** OpenAL Soft's EAX reverb plays as a level-controlled layer under Steam Audio on Acoustics High, and a "Classic EAX rooms" style picks a named EAX preset per room from the room probe's measurements, on On and High.

**Architecture:** The room probe (`uwac_room`) also counts what its first rays hit. A new module `uweax.c` holds the EAX presets (copied from OpenAL Soft's `efx-presets.h`) and picks one for a room. `uwaudio.c`'s `ac_room` / `ac_reverb_apply` drive the existing EFX slot from either the measured values (today) or the chosen preset; on High, with the new row above Off, the slot runs too, and the OpenAL copy of a sound Steam Audio took keeps its gain with its direct path silenced by a zero-gain filter, so its occlusion-filtered send still feeds the reverb.

**Tech Stack:** C (clang via tools/portwin32.py and tools/portlinux.py), OpenAL Soft 1.25.2 EFX, Steam Audio 4.8.1.

**Spec:** docs/superpowers/specs/2026-12-02-eax-reverb-design.md

## Global Constraints

- Both rows Off = today, exactly: no `eax room:` log line, `ac_room` returns early on High, the `AL_GAIN 0` silencing in `event_plain_or_echoes` runs as now, and On's measured reverb sets the same five fields as now.
- Rows: dial 88 **EAX reverb on High** key `acoustics_eax_high`, 0 = Off, 10-200 step 10, default 0, shown on High only (DN_HIGH). Dial 89 **Reverb style** key `acoustics_reverb_style`, 0 Measured / 1 Classic EAX rooms, default 0, shown on On and High (DN_AC).
- 100% on dial 88 = as loud as On's reverb at its defaults: effect gain 0.32 (acoustics_reverb_gain 32%), slot gain 1.
- Classic: a preset's gain is scaled by 0.32 / GENERIC's gain (0.3162), clamped to [0, 1].
- Class mapping (material names from acoustics.txt): rock = rock, dirt; dressed = stone, brick, marble, plaster, metal; wood = wood; water = water, lava. "Much water" = at least 1/3 of FLOOR first hits are water class. Main class = most first hits.
- Room changes eased by the existing Room change time (TU.ease) over every preset field; a new preset is taken only after the same choice holds for 1.0 s.
- Log once per change: `audio: eax room: <NAME> (rt60 <mid> s, path <mfp> m, <class>)`.
- Project rules: build in UWR_AREA=opus; checks are hidden and silent (UWPORT_OFFSCREEN=1, UWPORT_FX_LOOPBACK=file, `--no-audio`); proof = compiles + launches + the log/loopback marks below (the user's "compile and launch only" rule: no other test suites); commit dates in UTC (`GIT_AUTHOR_DATE`/`GIT_COMMITTER_DATE` = `date -u +%Y-%m-%dT%H:%M:%S+0000`); never run while the user's uwr.exe runs; no push without the user's or MCP's word.
- Credit: OpenAL Soft's preset numbers, in THIRD-PARTY-NOTICES.md's existing OpenAL Soft section.

## Review Focus

1. A sound behind solid rock with the layer on: its send is filtered to 0, so no tail (check in Task 5).
2. Switching Classic -> Measured mid-game: every extra field back to OpenAL defaults, then today's five (Task 4).
3. Standing in a doorway between two rooms: hysteresis keeps one preset (Task 4, 1.0 s hold).
4. Acoustics High -> On -> High while the layer is on: the slot's effect and gains re-applied, no stuck silent copies (Task 5: re-run ac_reverb_apply(1) on mode change).
5. Speakers (no HRTF) on High: Steam Audio may not take the direct sound (`took` 0); then the copy plays as today and its send already feeds the slot (Task 5: no special path needed, logged).

---

### Task 1: The room probe counts its first hits by class

**Files:**
- Modify: `port/win32/uwacoustic.h:21` (UwaRoom)
- Modify: `port/win32/uwacoustic.c:387-425` (uwac_room)

**Interfaces:**
- Produces: `UwaRoom` gains `int first_mat[UWAC_ROOM_MATS]` (first-ray hit count per material preset index, `UWAC_ROOM_MATS 32`, indices >= 32 not counted) and `int first_floor[UWAC_ROOM_MATS]` (the same, floor hits only, `h.kind == UWA_FLOOR`). Existing fields unchanged in value.

- [ ] **Step 1:** Add the fields and `#define UWAC_ROOM_MATS 32`; in the `k == 0 && got == 1` case count `h.mat` into both arrays (floor only for the second). Zero them at the start.
- [ ] **Step 2:** Build: `UWR_AREA=opus <py313> -I tools/portwin32.py > work/eax-build.log 2>&1`; expect exit 0, no new warnings in uwacoustic.c.
- [ ] **Step 3:** Commit (UTC): `Acoustics: the room probe counts its first hits by material (for classic EAX rooms)`.

### Task 2: uweax: the EAX presets and the room's choice

**Files:**
- Create: `port/win32/uweax.h`, `port/win32/uweax.c` (picked up by portwin32.py's directory copy and portbuild; check the build log lists it)
- Modify: `THIRD-PARTY-NOTICES.md` (OpenAL Soft section: "the EAX reverb presets' numbers in port/win32/uweax.c are from OpenAL Soft's efx-presets.h")

**Interfaces:**
- Produces:
  - `typedef struct { const char *name; float density, diffusion, gain, gainhf, gainlf, decay, decay_hfratio, decay_lfratio, refl_gain, refl_delay, late_gain, late_delay, echo_time, echo_depth, mod_time, mod_depth, air_hf, hf_ref, lf_ref, rolloff; int hf_limit; } UweaxPreset;` (EFXEAXREVERBPROPERTIES' order, pans left out: always 0)
  - `enum { UWEAX_ROCK, UWEAX_DRESSED, UWEAX_WOOD, UWEAX_WATER, UWEAX_NCLASS };`
  - `int uweax_class_of(const char *mat_name);` (-1 none)
  - `int uweax_choose(const UwaRoom *r, int *cls);` returns a preset id; `*cls` the main class
  - `const UweaxPreset *uweax_get(int id);` and `extern const UweaxPreset UWEAX_GENERIC;`
- The table holds exactly: GENERIC, CASTLE_ALCOVE, CASTLE_CUPBOARD, STONEROOM, CAVE, STONECORRIDOR, CASTLE_LONGPASSAGE, CASTLE_HALL, CHAPEL, DOME_TOMB, SMALLWATERROOM, SEWERPIPE, WOODEN_SMALLROOM, WOODEN_MEDIUMROOM: numbers copied from OpenAL Soft 1.25.2, include/AL/efx-presets.h.

- [ ] **Step 1:** Write the table and `uweax_class_of` (names as in Global Constraints; compare case-insensitively on the preset's `name`).
- [ ] **Step 2:** Write `uweax_choose`. Class shares from `first_mat` via `uwacmat_get(i)->name`; water if water floor hits >= 1/3 of all floor hits. Size from `mfp_m` and `rt60[1]`; limits are the builder's (spec), starting points: small `mfp_m < 2.5`, large `mfp_m > 6` or `rt60[1] > 2.0`, very large `mfp_m > 10`. Table: rock small CASTLE_ALCOVE (CASTLE_CUPBOARD if `mfp_m < 1.5`), medium STONEROOM, large CAVE; dressed small CASTLE_ALCOVE, medium STONEROOM, large CASTLE_HALL, very large CHAPEL (DOME_TOMB if `rt60[1] > 4`); water SMALLWATERROOM (SEWERPIPE if small); wood WOODEN_SMALLROOM / MEDIUMROOM; nothing hit or no class GENERIC. Passages (STONECORRIDOR / CASTLE_LONGPASSAGE) are left out of this step (the spec allows it) unless `UwaRoom` gains a length spread later.
- [ ] **Step 3:** Build as Task 1; expect exit 0 and `uweax.c` compiled in the log.
- [ ] **Step 4:** Commit (UTC): `Acoustics: the classic EAX presets and a room's choice (uweax.c, OpenAL Soft's numbers)`.

### Task 3: The two rows

**Files:**
- Modify: `port/win32/uwfront.c` (SOUND_DIALS after [87]; the DK enum at 1688; the value text at ~1887; `dial_shown` ~1869; the menu rows table near the other Sound tuning rows; the Footsteps-style preset tables if Sound tuning has a Default preset listing dials)
- Modify: `docs/ESC_MENU.md` (two rows under "With Acoustics On or High"; note on the Ring time rows: hidden with Classic)

**Interfaces:**
- Produces: `[88] = {"acoustics_eax_high", 0, 0, 200, 10, DK_OFFPCT, DN_HIGH, "%"}`, `[89] = {"acoustics_reverb_style", 0, 0, 1, 1, DK_STYLE, DN_AC, ""}`. New kinds: `DK_OFFPCT` (0 "Off", else "N%"), `DK_STYLE` (0 "Measured", 1 "Classic EAX rooms"). `dial_shown`: dials 5-9 hidden while dial 89 is 1.
- Row help texts: 88 "Old-style EAX reverb (as Sound Blaster cards had) under the traced echoes: the room's ring, warm and full. Off: High as before. 100%: as loud as Acoustics On's reverb. Walls muffle it as they muffle the sound. Acoustics High only. Default Off." 89 "Measured: the reverb follows what the sound rays measure in the room. Classic EAX rooms: each place gets one of the classic EAX rooms (Cave, Stone room, Castle hall, Chapel, Small water room...) chosen from what the rays measure, as late-90s games sounded. Default Measured."

- [ ] **Step 1:** Add the kinds, the dials, the visibility rule and the rows.
- [ ] **Step 2:** Build; expect exit 0.
- [ ] **Step 3:** Commit (UTC): `Esc menu: EAX reverb on High and Reverb style rows (no effect yet)`.

### Task 4: Classic rooms in ac_room (On and High share one path)

**Files:**
- Modify: `port/win32/uwaudio.c` (ac_settings ~1665: read both keys; AC struct: `int eax_level; int style; int preset, cand; float cand_t; float pcur[N], ptgt[N]`; ac_room ~1334; ac_reverb_apply ~1322; the easing in ac_step; uwaudio_tune re-read)

**Interfaces:**
- Consumes: `uweax_choose`, `uweax_get`, `UWEAX_GENERIC`, `UwaRoom.first_mat/first_floor`.
- Produces: `static void ac_reverb_full(const UweaxPreset *p, float level)` sets every EAX field; `static void ac_reverb_defaults(void)` sets every field to OpenAL's EAX defaults (GENERIC's struct values as `AL_EAXREVERB_*` defaults); the existing five-field path untouched for Measured.

- [ ] **Step 1:** `ac_room`: the early return on High becomes `if (HI.on && AC.eax_level <= 0) return;`. Measured: as today. Classic: `uweax_choose`; when it differs from `AC.preset`, keep it as `AC.cand` and take it only once it has held 1.0 s (dt from ac_step); then set `ptgt` from the preset and log the `eax room:` line.
- [ ] **Step 2:** Ease `pcur` toward `ptgt` with the same time constant and code shape the five fields use; apply with `ac_reverb_full` when a field moved by more than 1 % (as `ac_reverb_apply` does).
- [ ] **Step 3:** Style change Classic -> Measured (in ac_settings / tune): `ac_reverb_defaults()`, then `ac_reverb_apply(1)`.
- [ ] **Step 4:** Effect gain in Classic: `clampf(0.32f * p->gain / 0.3162f * lvl, 0, 1)`, with `lvl` = `AC.wet` on On (as today) and `AC.eax_level / 100` on High.
- [ ] **Step 5:** Build; expect exit 0. Hidden run (rat2.py with `set:acoustics=1` [On] `set:acoustics_reverb_style=1`, `env:UWPORT_FX_HRTF=1`, 30 s): log has >= 1 `eax room:` line, exit 0. Run with both rows 0: no `eax room:` line.
- [ ] **Step 6:** Commit (UTC): `Acoustics: Reverb style Classic EAX rooms (the presets chosen from the room's rays, eased)`.

### Task 5: The layer on High

**Files:**
- Modify: `port/win32/uwaudio.c` (ac_start: one more filter per source `AC.mute[k]`, a band-pass at gain 0; ac_filter_apply ~1459; event_plain_or_echoes ~2635; ac_reverb_apply gate; the Acoustics mode change path)

**Interfaces:**
- Consumes: Task 4's `AC.eax_level`, `ac_reverb_full`.

- [ ] **Step 1:** `ac_reverb_apply`: on High the slot carries the effect when `AC.eax_level > 0` (not gated by `AC.wet`), slot gain 1, effect gain `clampf(0.32f * AC.eax_level / 100.0f, 0, 1)` in Measured (Task 4 Step 4 in Classic).
- [ ] **Step 2:** `event_plain_or_echoes`: when `took` and `HI.on && AC.eax_level > 0`, do not set `AL_GAIN 0`; mark `AC.copy_muted[k] = 1`. Else as today (`AC.copy_muted[k] = 0`).
- [ ] **Step 3:** `ac_filter_apply`: when `AC.copy_muted[k]`, `AL_DIRECT_FILTER` = `AC.mute[k]` (gain 0), and the send keeps `AC.filter[k]` (the occlusion filter, as now). Also in the `AC.occl <= 0` branch.
- [ ] **Step 4:** On a change of Acoustics mode or of dial 88 (tune), call `ac_reverb_apply(1)` and clear `copy_muted` for sources whose sounds ended.
- [ ] **Step 5:** Build; expect exit 0.
- [ ] **Step 6:** Commit (UTC): `Acoustics High: the EAX reverb as a layer under Steam Audio (Esc: EAX reverb on High)`.

### Task 6: The checks (the spec's marks), Linux, handoff

**Files:**
- Create: `work/ratdbg/eax_tail.py` (reads a run's al.wav and err.txt: RMS dB of 200-800 ms after each `fx: al` step line, mean over steps)
- Modify: `work/HANDOFF-2026-12-02.md`

- [ ] **Step 1:** Linux: `UWR_AREA=opus <py313> -I tools/portlinux.py`; exit 0; `wsl -d ubuntu-noble -- bash /mnt/x/uwr/work/wsl-launch.sh 20` (MSYS_NO_PATHCONV=1): exit code 0.
- [ ] **Step 2:** install_build.py, then hidden runs, one after another (light load), all with `env:UWPORT_FX_HRTF=1 env:UWPORT_STEP_LOG=1`, 30 s:
  - `eax_off`: rows 0, 0 (Acoustics High). Expect exit 0, no `eax room:` line.
  - `eax_on`: `set:acoustics_eax_high=100 set:acoustics_reverb_style=1`. Expect exit 0, >= 1 `eax room:` line, and the log shows Steam Audio took the steps.
  - Mark: `eax_tail.py eax_on` mean tail >= 3 dB above `eax_tail.py eax_off`.
  - Rock: the rat2 wall position (as soft_on2: rat behind rock), rows on. Mark: the tail after the rat's steps is no louder than the rows-off run (within 1 dB; both at the noise floor).
- [ ] **Step 3:** Crowd mark only when the user is away from the PC: crowd_run.py, 6 alternating pairs layer off/on, layer on no more dry-outs. Otherwise write "crowd mark pending" in the handoff.
- [ ] **Step 4:** Handoff: what was built, commits (from git log), the marks' numbers, open: the user's ear test (default level, Classic or Measured default).
- [ ] **Step 5:** Commit (UTC) the docs/handoff-free parts (the script); report to MCP. Push only on the user's or MCP's word.

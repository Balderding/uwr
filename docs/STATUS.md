# Where uwr stands (2026-11-30)

A plain report on the project: what is in it, what works best, what did not pay off, where the time went, and how
close the game's rules are to the 1992 original.

## In short

- Ultima Underworld 1 as a 64-bit program for Windows and Linux, built with LLVM clang. The game's rules are
  [Underworld Exhumed](https://github.com/abedegno/underworld-exhumed)'s byte-matching C rebuild of UW.EXE; the
  picture, the sound and the controls are ours.
- 526 commits in this repository since 2026-11-07, plus our additions on Exhumed's code (`underworld-exhumed/`).
- Releases: pre-releases on the [releases page](https://github.com/Balderding/uwr/releases); the newest is about how sound gets through walls
  and doors.
- Linux: runs on a real Linux PC (2026-11-30), not only under WSL.
- Not yet done: listening tests of the newest sound work.

## What is in it

- **Picture.** Our own renderer, Vulkan by default (Direct3D 12 as the fallback on Windows); 1080p and up with DLSS /
  DLAA, HDR on Windows; hardware ray tracing (shadows, bounced light, objects and creatures cast shadows); normal
  maps, joint shadows and relief shadows; upscaled textures at 256 and 512 pixels; water waves and caustics,
  particles, decals; the game's own 3D models (doors, portcullises, benches, the shrine's ankh) decoded from
  UW.EXE and drawn.
- **Light.** Only real light sources, as in the original. Torches, candles and campfires are flames simulated as
  rising puffs, coloured by their temperature (Planck's law), flickering and slowly breathing; how far a light
  reaches follows the original's own light tables.
- **Sound.**
  - The Roland MT-32 music and effects through Munt, with the original's own driver ported and checked byte for
    byte.
  - 3D sound with OpenAL Soft; with Steam Audio, ray-traced echoes and routes round corners.
  - Recorded footsteps for each kind of floor.
  - The real distance fall, and a measured head (KEMAR, SADIE II) for headphones, with your own feet heard below
    you.
  - **The rays decide** how much of a sound gets through (the default; Esc menu, Sound tuning, "How sound gets
    through"). Rays from your head to the sound lose only what each surface they cross lets through, by its
    material: solid rock about -91 dB, a shut iron door about -45 dB, a wooden plank door about -9 dB (its gaps
    pass the highs), a portcullis is real bars and the sound between them passes. An open doorway is air. Round a
    corner the sound bends by the extra distance (Maekawa's formula), duller the further round. Echoes are fed only
    what you hear. "Set levels" brings back the fixed muffling levels of the earlier preview.
- **Interface.** A full-screen 3D view with our HUD (rune shelf, active spells, the gargoyle), our inventory panel in
  the original's art (drag, throw with the mouse's swing, stack split), the conversation screen and the map in the
  original's look but sharp, our save and load pages, mouse-look, every key rebindable in a Keys tab, and the Esc
  menu, where every new part has its own row ([ESC_MENU.md](ESC_MENU.md)).
- **Creatures.** Three AI levels (Original, Devious, Monstrous), level hunters that track you across a level and bring
  their pack, and rare fights between rival kinds.
- **Linux.** An SDL3 build of the same game and renderer, cross-built on Windows
  ([LINUX_BUILD.md](LINUX_BUILD.md)).

## The best parts

1. **The rays decide the sound.** It is physical, not a fixed cut in dB: walls, doors and bars pass what their
   material passes, and corners bend sound by the shape of the place.
2. **Firelight from physics.** The most alive thing in the picture.
3. **Our renderer takes the original's 3D view over completely.** The camera, the lens and the shading were measured
   against the 1992 picture, so the place feels the same, only sharper.
4. **One switch between the two games.** The Esc menu's Display row flips to the untouched 1992 screen at any time.
5. **Level hunters.** Creatures that search where they last saw you, and come to a noise, make the dungeon feel
   inhabited.
6. **The measured head for headphones**, with the feet below the head.

## What did not pay off (as much)

- **A trained language model for creatures.** We fine-tuned LFM2.5-350M into a creature decider (94.5% agreement on
  unseen questions), then set it aside: it only imitated a rulebook we had written, and code follows that rulebook
  exactly. The story is in [tools/finetune/README.md](../tools/finetune/README.md).
- **DLSS 5.** In the Direct3D 12 renderer only, off by default, not carried on.
- **Fog and smoke.** A full day's work ([FOG.md](FOG.md)), not in the downloads yet.
- **Upscaled textures.** Built, not yet in the downloads.
- **Drawn weapon swings.** Tried and dropped; the original's art stays.
- **The readable-code and logging pass (2026-11-19).** Good for the code's health, invisible in the game.

## Where the time went

By commits, which is only a rough measure:

1. **An engine of our own, 2026-11-07 to 11-09 (about 100 commits).** Routines decoded from UW.EXE and proved
   against the original in an emulator. On 2026-11-10 we moved to Exhumed's complete port, and most of that engine
   was set aside; its decoders, the 3D models and the sound driver's port live on.
2. **Rendering and light (about 130 commits, 11-07 to 11-17),** including the Vulkan renderer in seven milestones.
3. **Sound (about 80 commits, 11-08 to 11-30).** Fewer commits than the picture, but the hardest each: research
   with sources, a measuring harness, and several rounds (one muffling pipeline, door kinds, the rays).
4. **Inventory and input (about 90 commits together).** Lost clicks, focus and Alt-Tab took several rewrites.

Quick ones: HDR output, the light fade, campfire and lava tuning, the door kinds, shipping the measured heads, the
crash at quit (once found), most single Esc menu rows.

## How exact is the game itself

**The rules are the original's, with a few switches, some of them on by default.**

- Every rule (combat numbers, skills, levelling, movement, physics, spells, traps, conversations) runs on Exhumed's
  port of UW.EXE; we have not rewritten any. We take Exhumed's code as correct and do not re-run its replay tests,
  so the exactness is their work, not a proof of ours.
- Our edits inside Exhumed's rule files are small hooks: 47 files are touched, but most of the 7,900 lines are new
  files of ours (hunters, feuds, the start menu, the sound driver). In the rule files themselves the edits are a few
  lines each (6 in COMBAT.C, 12 in PHYSICS.C), and with a hook's switch off the original rule runs. The list is in
  [underworld-exhumed-additions.md](../underworld-exhumed-additions.md).
- **Defaults that change play:**
  - Creature AI is **Devious**, not Original.
  - Level hunters: 2 a level.
  - Rival creatures fight: Rare.
  - Shut doors from close up: On (in the original, a door you shut while standing just inside its swing bounces
    open again).
  - A thrown thing's speed comes from the mouse's swing.
  - The inventory's clicks are ours; the original's routines do the moving.
- **To play the rules exactly as shipped:** the AI tab's **Original** preset, Rival creatures fight Off, Shut doors
  from close up Off. For the whole 1992 game, the Display row's **The original's**.
- **Ours entirely, by design:** picture, sound, menus and HUD. None of them changes an outcome.

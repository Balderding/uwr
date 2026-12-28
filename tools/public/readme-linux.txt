uwr: Ultima Underworld: The Stygian Abyss (1992) on Linux
=========================================================

Preview of @PREVIEW@.  Source, pictures and news: https://github.com/Balderding/uwr

uwr plays the 1992 game by its own rules, with a new renderer, sound and interface. Every new part has a switch in
the Esc menu, back to the 1992 screen as it was.

YOU NEED YOUR OWN COPY OF THE GAME. None of its files are in this package.

The Linux package is built and started on Ubuntu 24.04, but not yet played on a Linux PC with a real
graphics card: please tell us how it goes (the address is at the end).


1. Put it in your game's folder
-------------------------------
Copy everything in this package into the folder of your own Ultima Underworld: the folder that holds UW.EXE and
CRIT, CUTS, DATA, SOUND (the GOG copy works as it is, also from a Windows disk).
Nothing of the game's own is changed or replaced: uwr keeps everything of its own in the uwr/ folder it brings.

No copy yet? The game is still sold as a download (for example on GOG, together with Ultima Underworld II).

Only the GOG release works: uwr reads the game's own program, UW.EXE, and starts only with the GOG release's
(547,248 bytes). With another UW.EXE (an older disk or CD copy) it says so and stops.

2. Install once
---------------
Made for Linux Mint 22 / Ubuntu 24.04 (64-bit) or newer. In a terminal:

  sudo apt install libopenal1 libvulkan1 libdecor-0-0 libpipewire-0.3-0t64 libpulse0 libasound2t64 libxss1 \
      libxcursor1 libxi6 libxrandr2 libxfixes3 libxkbcommon0 libwayland-client0 libwayland-cursor0 \
      libwayland-egl1 libgbm1 libdrm2

(apt skips what is already there.) libopenal1 is needed for the 3D sound, the footsteps and the room echoes:
without it the game plays the music card's sounds only, as the original did. SDL3 and the other libraries the
game needs are in the package.

For the graphics: a card with a Vulkan driver. On an NVIDIA card use NVIDIA's own driver ("nvidia-driver" in Linux
Mint's Driver Manager, not "nouveau") for ray tracing and DLSS.

3. Start
--------
A terminal in the game's folder:

  sh uwr.sh

The first start takes longer: the game makes its relief maps (the shading of walls, floors and sprites) from your
copy's pictures, into uwr/laigter/. That happens once: some seconds on a fast computer, a minute or two on a slow
one.

Everything is switched on as it comes: the Vulkan renderer with ray tracing and DLSS, the effects (particles,
decals, water, simulated fog and smoke), and the 3D sound with room acoustics. What your machine cannot do is left
out by the game itself, and each part has its own row in the Esc menu to turn it off (uwr/settings.txt keeps your
choices). There are no saved games in the package: the game starts at its menu.

Saved games and settings go in uwr/home/. F11 opens the settings. Esc opens the menu. The keys are in
keybindings.txt, and every one of them can be changed in the Esc menu's Keys tab.

New in this preview
-------------------
- The original art is back as the way the game comes: every creature, item, door and wall picture is your own copy's,
  with relief (normal maps), joint shadows and drop shadows made from it on the first start. The redrawn pictures of
  the last previews are no longer in the package.
- Raytracing: a new tab in the Esc menu, with the ray tracing rows together and five new switches.
- Lights: every light now has the same even falloff, and ends at six tiles as in the original.
- Path tracing is on, with 2 bounces. It is the slowest effect: on a slower graphics card turn it Off (Raytracing tab).
New in the preview of 2026-12-24:
Each has its own row in the Esc menu, and all are on:
- Things in reflections (Graphics): creatures, objects, doors and fires show in water and wet stone.
- Steady shadows (Graphics): the shadow of a creature or object no longer changes as you walk round it.
- Texture smoothing and Smooth gradients (Graphics): slightly calmer stone, and fewer rings where light fades to black.
- Particle style (Effects): smoke, mist and sparks drawn with real pictures of smoke and sparks.
- Wet stone and metal: stone is now wet near water, and only faintly polished elsewhere.
There is one renderer now, on Vulkan. The DirectX 12 one is gone, so Windows needs a graphics card with Vulkan.
New in the second preview of 2026-12-23:
Six new graphics effects, each with its own row in the Esc menu:
- Glow (Effects): a soft glow round lava, fires and other bright things.
- Heat shimmer (Effects): the hot air over lava and fires bends what you see through it.
- Raised stone (Graphics): the stones of walls and floors stand out as real shapes. Levels take a second or two
  longer to load with it; Off gives the flat walls back.
- Wet stone and metal (Graphics): stone near water, and metal things, shine and mirror the light round them.
- Contact shadows (Graphics): the floor darkens under and beside objects. Needs ray tracing.
- Path tracing (Graphics): every pixel's light followed through 2, 4 or 8 bounces. Off unless you turn it on; the
  slowest. Needs ray tracing and DLSS Ray Reconstruction.
The first five are on. On a slower graphics card, choose the Graphics tab's preset Fastest, and Raised stone Off.
New in the preview of 2026-12-22:
- Your settings file is safe: a settings.txt that could not be read for a moment was written again with one line
  in it, and every other choice was lost. It is now left alone, and a crash while saving keeps the old file.
- Blood and scorch marks lie along slopes. Half of a mark on a slope used to be buried in it.
- When DLSS cannot run, the picture still fills the window.
- The inventory (Tab): rings sit where the game puts them, the empty hand and ring places no longer wipe the
  gauntlets' fingers, and stack counts look as in the original.
- Pressing Tab in the first moment of a game no longer leaves the 1992 screen stuck.
- Shift + right click no longer destroys the thing you hold, and a container dropped where there is no room keeps
  what is in it.
- About forty smaller fixes: several possible crashes, mouse movement with fast (1000 Hz) mice, the mouse wheel,
  quicker level building, and steadier echoes when the game quits.
- For your own art: the Esc menu's Sprites tab can also draw items as 3D models or voxels, and creatures from
  larger pictures. None of those are in this package; esc-menu.md has the file names.
Also new since the first days of December:
- Calmer fires by default: Flame swell (torches, braziers) is now 0.05 and Campfire swell 0.15 (Esc, Effects).
  A settings file that already has its own values keeps them.
- The map with the inventory open: opening the map (M) while the inventory was up showed no pointer at all, so
  you could not see where to write a note or where Close was. The quill now shows there, as it always did
  from the 3D view.
- Conversation journal (T): every conversation's text is kept with the game you play (saved with your saves).
  T opens it, with the game paused. On by default.
- Mini-map: a small map of the places round you in the top-right corner of the view, north up. Off by default.
- Quick save keys: Shift+F5 saves to the slot you last saved to or loaded from, Shift+F9 loads it. On by default.
- Key card (F12): a card of the most useful keys, made from your own keys. It shows by itself once, the first
  time you play. On by default.
- Auto-run (Num Lock): walk forward by itself; any movement key, or Num Lock again, stops it. On by default.
- Menu order: the Esc menu as tabs, or as one A-Z list where typing letters finds a row.
- The Esc menu opens much faster (its rows are built in a fraction of a millisecond).
- The Linux renderer is up to date with the Windows one (it lacked the newest drawing in the last two
  previews).
- EAX by default: "EAX reverb on High" is now 100% and "Reverb style" is now Classic EAX rooms (Esc, Sound
  tuning). Each place gets one of the classic EAX rooms (Cave, Stone room, Castle hall, Stone corridor...)
  chosen from what the sound rays measure, under the traced echoes. Set them back to Off / Measured for the
  2026-12-04 sound. A settings file you already have keeps its own values.
- Sound heights: a creature's footsteps sound from its feet, and its other sounds (its cries, the blows that
  land on it) from its head, while your ears stay at standing height. A step beside you is now heard from the
  floor, below you, as far away as it really is. A creature's voice never counts as nearer than half a metre.
- Creature size loudness: a creature is as loud as its size. Anyone of a person's size is exactly as loud as
  your own steps; a giant rat is much quieter (about -10 dB), a troll a little louder, a golem up to twice as
  loud (+6 dB).
Each of these has its own row in the Esc menu (esc-menu.md lists them).
Also new: the tools in the source no longer name folders of one machine (for anyone building it themselves).

The Esc menu
------------
The menu has a tab for each group of options (Tab or Page Down: the next tab; Shift+Tab or Page Up: the one
before). Each tab has a Preset row and a Default settings row; change any row and the preset reads Custom. The line
at the foot of the menu says what the row under the pointer does. Every row is explained in esc-menu.md.
The Display row is the one switch between everything of ours and the 1992 game as it was.

4. Roland MT-32 music (optional)
--------------------------------
With the two CM-32L ROM files in roms/ the music and effects are the Roland's. They are not included; see
roms/put-your-roms-here.txt. Without them the game plays its other sound.

What does not work yet on Linux
-------------------------------
- No HDR (Linux Mint's Cinnamon desktop runs X11, which has none).
- Shift+P's video recording (P's screenshot works).
- Linux Mint 21 and other older systems (too old for this SDL3).
- Left out of this preview, as on Windows: the upscaled textures, the small language model for the creatures (the
  creature levels Original, Devious and Monstrous work without it, by rules).

If something goes wrong
-----------------------
Send these with a report: https://github.com/Balderding/uwr/issues
  - uwr/logs/uwr.log (everything the game prints)
  - what the terminal shows, if the game does not start
  - if it says a library is missing: the output of   ldd ./uwr-linux

In this package
---------------
  uwr.sh                  starts the game
  uwr-linux               the game
  readme.txt, esc-menu.md, keybindings.txt    the directions
  libuwview.so            the Vulkan renderer
  libSDL3.so.0, libsndio.so.7    SDL3 (window, keys, mouse, sound) and a library it needs
  libmt32emu.so.2         Munt, the Roland emulator (LGPL)
  bin/libphonon.so        Steam Audio, for the room acoustics, with its notices
  dlss/                   NVIDIA DLSS for Linux, under nvidia-dlss-sdk-license.txt
  freefonts/              the fonts, with their licences
  laigter/                the program that makes the relief maps on the first start (GPL v3; laigter/readme.txt)
  uwr/settings.txt        the settings it starts with
  uwr/steps/              the recorded footsteps, with CREDITS.txt
  uwr/hrtf/               the two measured heads (SADIE II, Apache 2.0) for the binaural sound
  uwr/licenses/           the licence texts of Munt and Nuked OPL3 (LGPL 2.1), SDL3 and sndio
  roms/                   where your own Roland ROMs can go

Licences
--------
Our own code: MIT (LICENSE.txt). The rules core is Underworld Exhumed by abedegno (MIT). Everything used from
others, and where each licence text is: THIRD-PARTY-NOTICES.md.

Ultima Underworld belongs to its owners (Electronic Arts). This project is not affiliated with or endorsed by them.

Something plays differently from the original? That is a bug: https://github.com/Balderding/uwr/issues

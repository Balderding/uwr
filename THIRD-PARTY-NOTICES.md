# Third-party code in uo-new

## Underworld Exhumed (MIT)

Some of uo-new's game-rule code is adapted from Underworld Exhumed's matched decompilation of UW.EXE
(https://github.com/abedegno/underworld-exhumed, the copy in underworld-exhumed\, uw1\src). Each adapted routine names
its source file and line in a comment ("underworld-exhumed COMBAT.C:830"). Every one is proved against UW.EXE in the
emulator before it counts (CLAUDE.md).

    MIT License

    Copyright (c) 2026 abedegno

    Permission is hereby granted, free of charge, to any person obtaining a copy
    of this software and associated documentation files (the "Software"), to deal
    in the Software without restriction, including without limitation the rights
    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
    copies of the Software, and to permit persons to whom the Software is
    furnished to do so, subject to the following conditions:

    The above copyright notice and this permission notice shall be included in all
    copies or substantial portions of the Software.

    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
    SOFTWARE.

The decompiled code is derived from UW.EXE; Ultima Underworld's copyright belongs to its owners (Electronic Arts).
Neither project includes game data: uo-new reads the user's own copy.

## Ultima Underworld Editor (MIT): testing only

Our test tool `uwcheck` (tools\uwcheck, a repository of its own, not part of the game) is built on the core library
of Karl Clinckspoor's Ultima Underworld Editor (https://github.com/KarlClinckspoor/UltimaUnderworldEditorAvalonia,
MIT License, Copyright (c) 2026 Karl Clinckspoor). It runs the editor's level checks on games saved by our port.
None of the editor's code is in the game or in this repository.

## Others

Nuked OPL3 and Munt (mt32emu) are LGPL, in external\ with their own licence files.

Munt (libmt32emu 2.8.6, LGPL 2.1 or later) is shipped as a shared library, on Windows mt32emu.dll and on Linux
libmt32emu.so.2 (tools\buildmunt_linux.py, from the same source in external\mt32emu). It is loaded at run time and can
be replaced by any compatible build.

## Exhume (MIT)

external/exhume holds Exhume's portability headers unchanged (https://github.com/abedegno/Exhume, commit
e6dba84517f11357f7bd15640d5cb782202f88f3; runtime/include/portable.h, runtime/port/compat.h, runtime/port/include,
runtime/port/sys/enhance.h and cheat.h), with which underworld-exhumed's C compiles here as our rules core
(tools/core.py). Licence: external/exhume/LICENSE (MIT, Copyright (c) 2026 abedegno).

## Laigter 1.14.0 (GPL v3) and CImg (CeCILL-C), in tools\laigter-cli
tools\laigter-cli\laigter_cli.cpp is a port of Laigter's map maker (https://github.com/azagaya/laigter,
Copyright (C) 2019 Pablo Ivan Fonovich) without Qt, so it is GPL v3 (tools\laigter-cli\LICENSE-GPL3.txt).
It is a separate program: uw.exe never links it, it only reads the PNG files it writes.
The public download carries it as laigter\laigter-cli.exe (Windows) and laigter\laigter-cli (Linux) with
license-gpl3.txt beside them: the game starts it once, on the first run, to make its relief maps from the
player's own game files (src\mapsmake.h). Its source is this repository's tools\laigter-cli with src\base.c,
png.c, gr.c, audio.c, conv.c and extract.c (ours, MIT, compiled into it); CImg.h is taken from Laigter's source.
tools\laigter-cli\thirdparty\CImg.h is CImg 2.9.1 (David Tschumperle), CeCILL-C, as shipped in Laigter.

## OpenAL Soft 1.25.2 (LGPL 2.1) and Steam Audio 4.8.1 (Apache 2.0): the effects' audio (fx_audio, fx_acoustics)
Neither is linked: port\win32\uwaudio.c loads each DLL at run time (LoadLibrary, GetProcAddress) only when its
setting is on, and runs without it. Both are kept outside the repository, unpacked as released:
- OpenAL Soft 1.25.2 (Chris Robinson and contributors, LGPL 2.1: COPYING in the release), the 64-bit Windows binary
  release https://github.com/kcat/openal-soft/releases/download/1.25.2/openal-soft-1.25.2-bin.zip,
  SHA-256 67a0c4b800bd860c93c04f38caf8cbe4875f9c84700ac430efc451f70e265434, in
  a folder of its own outside the repository (archive\ the zip, extracted\ its contents). We use bin\Win64\soft_oal.dll
  (SHA-256 3963b06e319180700be0bcc0d027336664bb3a4975876b4a5442f10746fab5b4) and its headers include\AL\*.h
  (the types and constants only). Being a separate DLL it can be replaced by any OpenAL Soft build (LGPL 2.1 s. 6).
  The EAX reverb presets' numbers in port\win32\uweax.c (the Esc menu's "Reverb style: Classic EAX rooms") are
  from OpenAL Soft's include\AL\efx-presets.h (14 of its presets, copied 2026-12-03).
- Steam Audio 4.8.1 (Valve Corporation, Apache License 2.0), the C API release
  https://github.com/ValveSoftware/steam-audio/releases/download/v4.8.1/steamaudio_4.8.1.zip,
  SHA-256 4a0aa5ec1176f38f0b0993a37c2259d9e86f27e22d5e24f83ec4c3cb9a1d5449, in a folder of its own outside the repository
  (archive\ the zip; extracted\ its lib\windows-x64, include and THIRDPARTY.md). We use
  lib\windows-x64\phonon.dll (SHA-256 ca3dbc01dbc24492717011e80f6a51404ca143ae344ca660971d2c983f1e058d) and
  include\phonon.h. Its third-party notices: steamaudio\THIRDPARTY.md in the release.
  Two of its headers ARE in the repository, unchanged, with Valve's Apache 2.0 notice at their head:
  port\win32\phonon.h and port\win32\phonon_version.h (copied 2026-11-14 from the release's include\; the types and
  constants port\win32\uwsteam.c is compiled against; phonon.dll itself is loaded at run time by that file, for
  "Acoustics: High", fx_acoustics 2).
The two DLLs (and those licence files) are in the game's bin\ folder; tools\release.py packs them from there.

## Kenney's Particle Pack (CC0): the pictures of sparks, mist and puffs of smoke
By Kenney Vleugels (www.kenney.nl), in the public domain (http://creativecommons.org/publicdomain/zero/1.0/). Eight of its pictures,
made smaller, are built into the program (src/particle_pics.h, made by tools/particlepics.py).

## The recorded footsteps (CC BY 3.0 and CC0): sounds\steps, the Esc menu's "Footstep sounds: Recorded"
The takes in sounds\steps\<floor>\NN.wav (shipped as uwr\steps\) were cut, levelled and resampled to mono 16-bit
44.1 kHz by tools\make_steps.py from two free packs (2026-11-28); sounds\steps\SOURCES.txt names the pack file of each
take. Changes: cut to the one step, faded at its ends, its loudness brought to the set's; the game plays each at
three pitches (4% apart).
- "Footsteps on different surfaces", collected and mastered by congusbongus for C-Dogs SDL,
  https://opengameart.org/content/footsteps-on-different-surfaces (footsteps.zip, SHA-256
  542564e7f6b3a0b89a0d08542438e030e77a46303855fe5bf1644a48185861e9), each folder from these Freesound sounds:
  - stone (the pack's boots): "footstep-concrete.wav" by swuing, https://freesound.org/people/swuing/sounds/38873/,
    CC BY 3.0;
  - marble (tile): "footstep-concrete.wav" by swuing (as above) and "Squeaky footstep.wav" by ceberation,
    https://freesound.org/people/ceberation/sounds/235524/, CC BY 3.0;
  - dirt (grass): "footstep-grass.wav" by swuing, https://freesound.org/people/swuing/sounds/38874/, CC BY 3.0;
  - water: "Water Footsteps" by EminYILDIRIM, https://freesound.org/people/EminYILDIRIM/sounds/608663/, and
    "footstep-concrete.wav" by swuing, CC BY 3.0;
  - wood: "footstep-wood.wav" by swuing, https://freesound.org/people/swuing/sounds/38876/, CC BY 3.0;
  - metal: "fboots on aluminum ladder 01" by Eelke, https://freesound.org/people/Eelke/sounds/462598/, CC BY 3.0;
  - rock (gravel): "Pack: Gravel Footsteps" by Ali_6868, https://freesound.org/people/Ali_6868/packs/21608/, CC0.
  CC BY 3.0: https://creativecommons.org/licenses/by/3.0/
- "Impact Sounds" 1.0 by Kenney (www.kenney.nl), https://kenney.nl/assets/impact-sounds (kenney_impact-sounds.zip,
  SHA-256 029d734af1582474edf3a694d1b0cebc97c1c152f2f39fa34d4c2bafc5de77f8), CC0
  (https://creativecommons.org/publicdomain/zero/1.0/): the straw bed (footstep_carpet_000 to 004) and, as other sets
  (2026-11-29), stone\kenney (footstep_concrete), dirt\kenney (footstep_grass), carpet\kenney-snow (footstep_snow), carpet\kenney-grass (footstep_grass, the straw bed's default).
- (2026-11-29, other sets) "Fantozzi's Footsteps (Grass/Sand & Stone)" by Fantozzi, published by qubodup,
  https://opengameart.org/content/fantozzis-footsteps-grasssand-stone, CC0: stone\fantozzi and marble\fantozzi
  (Fantozzi-Stone), dirt\fantozzi (Fantozzi-Sand).
- (2026-11-29, another set) "42 Snow and Gravel Footsteps": snow steps recorded by Corsica_S (Freesound sounds 28661
  and 28662, released under CC0 with the recordist's permission), extracted and published by Iwan Gabovitch
  (qubodup), https://opengameart.org/content/42-snow-and-gravel-footsteps, CC0: rock\corsica (the first 16).
The Esc menu's rows by floor (Stone floor steps, Dirt steps, ...) choose among these sets.

## The SADIE II heads (Apache 2.0): uwr\hrtf, the Esc menu's "Head shape"
The two measured heads the binaural sound uses (KEMAR is the default; Steam Audio's own head is the third choice) are
the SADIE II database's D1 (Neumann KU 100) and D2 (KEMAR) dummy-head HRIRs, 48 kHz, 256 taps, unchanged and only
renamed: D1_48K_24bit_256tap_FIR_SOFA.sofa is "KU100 head (SADIE II).sofa" (SHA-256
9af7cb19531e52fb7ae8ec92621e6ab62b1d5fe584b3742be36699a0ddb0ccd4), D2_48K_24bit_256tap_FIR_SOFA.sofa is
"KEMAR head (SADIE II).sofa" (SHA-256 bb4f3d4126e686f438c4dcd8c11541e62393c0d90db1da6f17d1dd13d01c8ef7).
SADIE Database Copyright 2018 The University of York. Recorded and developed at The Audio Lab, University of York,
by Cal Armstrong, Lewis Thresh and Gavin Kearney. Licensed under the Apache License, Version 2.0 (the text is shipped
as uwr\hrtf\LICENSE-Apache-2.0.txt; http://www.apache.org/licenses/LICENSE-2.0).
Source: https://www.york.ac.uk/sadie-project/database.html (https://zenodo.org/records/12092466).
Paper: C. Armstrong, L. Thresh, D. Murphy, G. Kearney, "A Perceptual Evaluation of Individual and Non-Individual
HRTFs: A Case Study of the SADIE II Database", Applied Sciences 8(11), 2029 (2018), doi 10.3390/app8112029.
They are kept outside the repository (git-ignored, like the game's files) and go into the release packages.

# uwr: what this package holds from others, and where each licence is

This file goes into the Windows and the Linux packages as THIRD-PARTY-NOTICES.md (tools/release.py). Paths are inside the package, from its top folder (the game's folder, once copied there).
Where a line names one system, that file is in that system's package only.

Nothing of Ultima Underworld itself is in the package: uwr reads the player's own copy. Ultima Underworld belongs to
its owners (Electronic Arts); this project is not affiliated with or endorsed by them.

## The redrawn item pictures

uwr/newart/8x/objects/: 113 item pictures, drawn anew for uwr with AI tools after the look of the game's own small item
pictures. None of the game's own picture files are here. They are not under the MIT licence: the look of the items they
follow belongs to the owners of Ultima Underworld. If the owners ask, the pictures will be taken out. The game plays the
same without them: delete the folder, or choose Sprites in the Esc menu (Sprites tab, Item style).

## The redrawn doors and wall pictures

uwr/newsprites/: 13 doors, 16 pictures of buttons, levers and pull rings, and 10 of writings and gravestones, drawn anew
for uwr with AI tools after the look of the game's own small pictures. None of the game's own picture files are here.
They are not under the MIT licence: the look they follow belongs to the owners of Ultima Underworld. If the owners ask,
the pictures will be taken out. The game plays the same without them: delete the folder, or choose Original at Door art
and Wall art in the Esc menu (Sprites tab).

## uwr's own code (MIT)

uwr.exe (Windows), uwr-linux and libuwview.so (Linux), uwview.dll
(Windows), uwr.sh (Linux). Licence: LICENSE.txt. Source: https://github.com/Balderding/uwr

## Underworld Exhumed (MIT): the rules core, in uwr.exe / uwr-linux

The game's rules are Underworld Exhumed's matched decompilation of UW.EXE
(https://github.com/abedegno/underworld-exhumed), with Exhume's portability headers (https://github.com/abedegno/Exhume,
MIT, Copyright (c) 2026 abedegno). The decompiled code is derived from UW.EXE; Ultima Underworld's copyright belongs
to its owners (Electronic Arts).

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

## Nuked OPL3 1.8 (LGPL 2.1 or later): the FM music, in uwr.exe / uwr-linux

Copyright (C) 2013-2020 Nuke.YKT, https://github.com/nukeykt/Nuked-OPL3. Compiled into the game program unchanged.
Licence: uwr/licenses/nuked-opl3-LGPL-2.1.txt. The whole program's source and its build scripts are public
(https://github.com/Balderding/uwr, with underworld-exhumed), so it can be rebuilt with a changed Nuked OPL3.

## Munt, libmt32emu 2.8.6 (LGPL 2.1 or later): the Roland MT-32 / CM-32L emulator

mt32emu.dll (Windows), libmt32emu.so.2 (Linux). Copyright (C) 2003-2026 Dean Beeler, Jerome Fisher, Sergey V.
Mikayev and the Munt authors (uwr/licenses/munt-AUTHORS.txt), https://github.com/munt/munt. Built unchanged from its
source (in uwr's repository, external/mt32emu) as a shared library, loaded at run time; any compatible build can
replace it. Licence: uwr/licenses/munt-LGPL-2.1.txt. No Roland ROM is included (roms/put-your-roms-here.txt).

## OpenAL Soft 1.25.2 (LGPL 2.1): 3D sound (Windows)

bin/soft_oal.dll, the official 64-bit Windows binary release (Chris Robinson and contributors,
https://github.com/kcat/openal-soft), loaded at run time; any OpenAL Soft build can replace it. Licence:
bin/openal-soft-copying.txt. On Linux the system's own OpenAL (libopenal1) is used; none is in that package.
The Esc menu's "Classic EAX rooms" use the numbers of 14 of OpenAL Soft's EAX reverb presets (efx-presets.h).

## Steam Audio 4.8.1 (Apache 2.0): room acoustics

bin/phonon.dll (Windows), bin/libphonon.so (Linux), Valve Corporation, https://github.com/ValveSoftware/steam-audio,
the official release, loaded at run time. Licence: the Apache License 2.0, uwr/hrtf/LICENSE-Apache-2.0.txt. Its own
third-party notices: bin/steamaudio-thirdparty.md.

## NVIDIA DLSS 310.9.16

dlss/nvngx_dlss.dll and dlss/nvngx_dlssd.dll (Windows), dlss/libnvidia-ngx-dlss.so.310.9.16 and
dlss/libnvidia-ngx-dlssd.so.310.9.16 (Linux), from the NVIDIA DLSS SDK, under its licence:
dlss/nvidia-dlss-sdk-license.txt. Used only on an NVIDIA RTX card.

## SDL 3.2.10 (zlib licence) and sndio 1.10.0 (ISC licence): window, keys, mouse and sound (Linux)

libSDL3.so.0 and libsndio.so.7 (a library SDL3 is linked against), the Ubuntu / Debian builds (libsdl3 3.2.10+ds-1,
sndio 1.10.0-0.1), unchanged. SDL: Copyright (C) 1997-2025 Sam Lantinga and its contributors, https://libsdl.org;
sndio: Copyright 2003-2020 Alexandre Ratchov and its contributors, https://www.sndio.org. Their licences, with every
part's copyright as Debian lists it: uwr/licenses/SDL3-copyright.txt and uwr/licenses/sndio-copyright.txt.

## stb_truetype 1.28 (public domain or MIT): the text in libuwview.so (Linux)

Sean Barrett / RAD Game Tools, https://github.com/nothings/stb, under the public domain dedication or, where that
is not recognised, this licence: Copyright (c) 2017 Sean Barrett. Permission is hereby granted, free of charge, to
any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the
Software without restriction, including without limitation the rights to use, copy, modify, merge, publish,
distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished
to do so, subject to the following conditions: The above copyright notice and this permission notice shall be
included in all copies or substantial portions of the Software. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF
ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR
PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR
OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

## Laigter 1.14.0 (GPL v3) with CImg 2.9.1 (CeCILL-C): the relief-map maker

laigter/laigter-cli.exe (Windows), laigter/laigter-cli (Linux): a port of Laigter's map maker without Qt
(https://github.com/azagaya/laigter, Copyright (C) 2019 Pablo Ivan Fonovich), so it is GPL v3: laigter/license-gpl3.txt.
A separate program: the game only starts it once, on the first run, and reads the pictures it writes. Its source is
uwr's repository, tools/laigter-cli. It holds CImg 2.9.1 (David Tschumperle, https://cimg.eu), under CeCILL-C or
CeCILL v2.1 (http://cecill.info/licences/Licence_CeCILL-C_V1-en.html). laigter/readme.txt tells what it does.

## The fonts

freefonts/: Selawik, DejaVu Sans, Gelasio, Carlito, Caladea and Inconsolata, each with its licence beside it
(freefonts/license-*.txt).

## Kenney's Particle Pack (CC0): the pictures of sparks, mist and puffs of smoke
By Kenney Vleugels (www.kenney.nl), in the public domain (http://creativecommons.org/publicdomain/zero/1.0/). Eight of its pictures,
made smaller, are built into the program (src/particle_pics.h, made by tools/particlepics.py).

## The recorded footsteps (CC BY 3.0 and CC0)

uwr/steps/: takes cut from free packs by congusbongus (from Freesound sounds by swuing, ceberation, EminYILDIRIM,
Eelke, CC BY 3.0, and Ali_6868, CC0), Kenney (CC0), Fantozzi (published by qubodup, CC0) and Corsica_S (published
by Iwan Gabovitch, CC0). Each maker, source and licence: uwr/steps/CREDITS.txt; each take's source file:
uwr/steps/SOURCES.txt. CC BY 3.0: https://creativecommons.org/licenses/by/3.0/

## The SADIE II heads (Apache 2.0)

uwr/hrtf/KEMAR head (SADIE II).sofa and uwr/hrtf/KU100 head (SADIE II).sofa: the SADIE II database's D2 and D1
HRIRs, unchanged and renamed. SADIE Database Copyright 2018 The University of York; recorded and developed at The
Audio Lab, University of York, by Cal Armstrong, Lewis Thresh and Gavin Kearney
(https://www.york.ac.uk/sadie-project/database.html). Licence: uwr/hrtf/LICENSE-Apache-2.0.txt; more in
uwr/hrtf/README.txt.

# tools/mkrelease_linux.py (2026-11-29, the user: "build the packages for windows and [linux] and make a release on
# github"): the Linux package of a GitHub release, beside tools/mkrelease.py's Windows one, in the same one-folder
# layout: everything copied into the player's own game folder (beside UW.EXE / uw.exe), ours in uwr/. Only named
# files are copied; nothing of the game's own, no ROMs, no player's files, nothing made from the game's art, no
# language model. Refuses when the target exists, without the footsteps' credits, and when anything looks like a game
# file, a ROM, a model or a picture. The zip keeps the programs' "may run" mark (uwr-linux, uwr.sh, laigter-cli).
# Usage: python -I tools/mkrelease_linux.py NAME README PUBLIC_COMMIT   (NAME e.g. uwr-preview-2026-11-29-linux)
import os, sys, shutil, zipfile, subprocess, hashlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uwr_paths import ROOT, TOOLS   # the compilers and SDKs: UWR_TOOLS (tools\uwr_paths.py)
import keylist                      # keybindings.txt from the key table (tools\keylist.py)
# (2026-12-04) UWR_RELEASE_OUT: the folder the package and its zip go to (default <repo>/release); UWR_BUILD_ROOT: the
# checkout whose built files (dist/uwr, build/, underworld-exhumed's build) are packed (default this repository), so a
# worktree can make a trial package from the main checkout's build without writing there. The texts come from here.
BUILD = os.environ.get('UWR_BUILD_ROOT') or ROOT
# (2026-12-04) UWR_DIST: the one-folder build to pack, when dist\uwr is in use (default <build>/dist/uwr)
DIST = os.environ.get('UWR_DIST') or os.path.join(BUILD, 'dist', 'uwr')
if len(sys.argv) != 4: sys.exit('usage: tools/mkrelease_linux.py NAME README PUBLIC_COMMIT')
NAME, README, PUBLIC = sys.argv[1], sys.argv[2], sys.argv[3]
OUTD = os.path.join(os.environ.get('UWR_RELEASE_OUT') or os.path.join(ROOT, 'release'), NAME)
ZIP = OUTD + '.zip'
if os.path.exists(OUTD) or os.path.exists(ZIP): sys.exit('refused: %s exists' % OUTD)
OUT = os.path.join(OUTD, 'uwr')
SYSLIB = os.path.join(TOOLS, 'linux-sysroot', 'usr', 'lib', 'x86_64-linux-gnu')
RUN = {'uwr-linux', 'uwr.sh', 'laigter/laigter-cli'}   # (the programs: mode 755 in the zip)

def put(src, rel):
    if not os.path.isfile(src): sys.exit('refused: missing %s' % src)
    dst = os.path.join(OUT, rel)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copyfile(src, dst)

put(os.path.join(BUILD, 'underworld-exhumed', 'uw1', 'build', 'port-linux', 'uw1port'), 'uwr-linux')   # (not 'uwr': that is our files' folder)
put(os.path.join(SYSLIB, 'libSDL3.so.0'), 'libSDL3.so.0')
put(os.path.join(SYSLIB, 'libsndio.so.7'), 'libsndio.so.7')
put(os.path.join(BUILD, 'build', 'munt-linux', 'libmt32emu.so.2'), 'libmt32emu.so.2')
put(os.path.join(BUILD, 'build', 'linux', 'libuwview.so'), 'libuwview.so')
# (2026-12-04) the keys from the program's own key table, not dist's old hand-written Windows list
open(os.path.join(OUT, 'keybindings.txt'), 'w', encoding='utf-8', newline='\n').write(keylist.text(ROOT))
put(os.path.join(TOOLS, 'steam-audio', '4.8.1', 'extracted', 'steamaudio', 'lib', 'linux-x64', 'libphonon.so'), r'bin\libphonon.so')
put(os.path.join(DIST, 'bin', 'steamaudio-thirdparty.md'), r'bin\steamaudio-thirdparty.md')
for f in ('libnvidia-ngx-dlss.so.310.9.16', 'libnvidia-ngx-dlssd.so.310.9.16'):
    put(os.path.join(TOOLS, 'dlss-sdk', 'lib', 'Linux_x86_64', 'rel', f), os.path.join('dlss', f))
put(os.path.join(DIST, 'dlss', 'nvidia-dlss-sdk-license.txt'), r'dlss\nvidia-dlss-sdk-license.txt')
for f in sorted(os.listdir(os.path.join(DIST, 'freefonts'))):
    put(os.path.join(DIST, 'freefonts', f), os.path.join('freefonts', f))
# the map maker (Linux) and its presets (src/mapsmake.h: <root>/laigter/laigter-cli)
put(os.path.join(BUILD, 'build', 'linux', 'laigter-cli'), r'laigter\laigter-cli')
for f in ('creature.preset', 'item.preset', 'sprite_op.preset', 'texture.preset'):
    put(os.path.join(ROOT, 'tools', 'laigter-cli', f), os.path.join('laigter', f))
lic = [p for p in (os.path.join(ROOT, 'tools', 'laigter-cli', 'LICENSE'), os.path.join(ROOT, 'tools', 'laigter-cli', 'license-gpl3.txt'))
       if os.path.exists(p)]
if lic: put(lic[0], os.path.join('laigter', 'license-gpl3.txt'))   # (the GPL text in the repository, as mkrelease.py)
else:   # (the first release's copy of the GPL text)
    z0 = zipfile.ZipFile(os.path.join(BUILD, 'release', 'uwr-preview-2026-11-17.zip'))
    open(os.path.join(OUT, 'laigter', 'license-gpl3.txt'), 'wb').write(z0.read('uwr/laigter/license-gpl3.txt'))
t = open(os.path.join(ROOT, 'tools', 'public', 'laigter', 'readme.txt'), encoding='utf-8').read()
t = t.replace("It reads the pictures from YOUR OWN copy of the game in game\\\nand writes the maps to data\\laigter\\.",
              "It reads the pictures from YOUR OWN copy of the game (the folder uwr-linux is in)\nand writes the maps to uwr/laigter/.")
t = t.replace("delete the\ndata\\laigter folder", "delete the\nuwr/laigter folder")
t = t.replace("    laigter-cli.exe     for Windows\n", "")
assert 'data\\laigter' not in t and 'game\\' not in t, t
open(os.path.join(OUT, 'laigter', 'readme.txt'), 'w', encoding='utf-8', newline='\n').write(t)
put(os.path.join(ROOT, 'tools', 'public', 'settings.txt'), r'uwr\settings.txt')
put(os.path.join(ROOT, 'tools', 'public', 'put-your-roms-here.txt'), r'roms\put-your-roms-here.txt')
put(os.path.join(ROOT, 'LICENSE'), 'LICENSE.txt')
# (2026-12-04) the package's own notices (what this zip holds and where each licence is; the repository's file is
# about the source tree), and the licence texts that were missing: Munt's and Nuked OPL3's (in uwr-linux) LGPL 2.1,
# and SDL3's (zlib and the rest) and sndio's (ISC) as the Debian packages these two libraries come from list them
NOTICES = os.path.join(ROOT, 'tools', 'public', 'THIRD-PARTY-NOTICES-package.md')
put(NOTICES, 'THIRD-PARTY-NOTICES.md')
put(os.path.join(ROOT, 'external', 'mt32emu', 'COPYING.LESSER.txt'), os.path.join('uwr', 'licenses', 'munt-LGPL-2.1.txt'))
put(os.path.join(ROOT, 'external', 'mt32emu', 'AUTHORS.txt'), os.path.join('uwr', 'licenses', 'munt-AUTHORS.txt'))
put(os.path.join(ROOT, 'external', 'nuked-opl3', 'LICENSE'), os.path.join('uwr', 'licenses', 'nuked-opl3-LGPL-2.1.txt'))
SYSDOC = os.path.join(TOOLS, 'linux-sysroot', 'usr', 'share', 'doc')
put(os.path.join(SYSDOC, 'libsdl3-0', 'copyright'), os.path.join('uwr', 'licenses', 'SDL3-copyright.txt'))
put(os.path.join(SYSDOC, 'libsndio7.0', 'copyright'), os.path.join('uwr', 'licenses', 'sndio-copyright.txt'))
put(os.path.join(ROOT, 'docs', 'ESC_MENU.md'), 'esc-menu.md')
# (2026-12-23, the user: include the art) the 128px item pictures (Item style), and only those: uwr/newart/8x/objects/NNN.png
ART = os.path.join(DIST, 'uwr', 'newart', '8x', 'objects')
# (only the pictures the user approved for release, by checksum: tools/public/item-pictures.md5, not whatever dist has)
PICS = dict(reversed(l.split()) for l in open(os.path.join(ROOT, 'tools', 'public', 'item-pictures.md5'), encoding='utf-8') if l.strip())
for f in PICS:
    if hashlib.md5(open(os.path.join(ART, f), 'rb').read()).hexdigest() != PICS[f]: sys.exit('refused: %s is not the approved picture' % f)
if not PICS or b'## The redrawn item pictures' not in open(NOTICES, 'rb').read():
    sys.exit('refused: no item pictures, or THIRD-PARTY-NOTICES.md has no section for them')
for f in PICS: put(os.path.join(ART, f), os.path.join('uwr', 'newart', '8x', 'objects', f))
STEPS = os.path.join(DIST, 'uwr', 'steps')
if not os.path.isfile(os.path.join(STEPS, 'CREDITS.txt')): sys.exit('refused: %s has no CREDITS.txt' % STEPS)
if b'## The recorded footsteps' not in open(NOTICES, 'rb').read():
    sys.exit('refused: THIRD-PARTY-NOTICES.md has no section for the recorded footsteps')
nsteps = 0
for d, ds, fs in os.walk(STEPS):
    for f in fs:
        if f.lower().endswith(('.wav', '.txt')):
            put(os.path.join(d, f), os.path.join('uwr', 'steps', os.path.relpath(os.path.join(d, f), STEPS)))
            nsteps += f.lower().endswith('.wav')
if not nsteps: sys.exit('refused: no recorded footsteps in %s' % STEPS)
# the measured heads (2026-11-29, the user: ship them): both SADIE II heads, their README and the Apache 2.0 text;
# never without the notices' section (KEMAR is the default head; without it the game falls back to Steam's own)
HRTF = os.path.join(DIST, 'uwr', 'hrtf')
HEADS = ('KEMAR head (SADIE II).sofa', 'KU100 head (SADIE II).sofa')
if b'## The SADIE II heads' not in open(NOTICES, 'rb').read():
    sys.exit('refused: THIRD-PARTY-NOTICES.md has no section for the SADIE II heads')
for f in HEADS + ('README.txt',):
    if not os.path.isfile(os.path.join(HRTF, f)): sys.exit('refused: missing %s' % os.path.join(HRTF, f))
    put(os.path.join(HRTF, f), os.path.join('uwr', 'hrtf', f))
put(os.path.join(ROOT, 'tools', 'public', 'apache-2.0.txt'), os.path.join('uwr', 'hrtf', 'LICENSE-Apache-2.0.txt'))
open(os.path.join(OUT, 'uwr.sh'), 'w', encoding='utf-8', newline='\n').write('''#!/bin/sh
# uwr.sh: uwr on Linux, started from the game's own folder (the one with uw.exe / UW.EXE). Everything it prints is
# shown here and added to uwr/logs/uwr.log (past 5 MB that becomes uwr.1.log). Start it with: sh uwr.sh
here=$(cd "$(dirname "$0")" && pwd)
cd "$here" || exit 1
chmod +x ./uwr-linux ./laigter/laigter-cli 2>/dev/null   # (a copy from a Windows disk may have lost the "may run" mark)
mkdir -p uwr/logs
if [ -f uwr/logs/uwr.log ] && [ "$(wc -c < uwr/logs/uwr.log)" -gt 5242880 ]; then
    mv -f uwr/logs/uwr.log uwr/logs/uwr.1.log
fi
LD_LIBRARY_PATH="$here${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" ./uwr-linux "$@" 2>&1 | tee -a uwr/logs/uwr.log
''')
# (2026-12-04) tools/public/readme-linux.txt names the preview as @PREVIEW@: NAME's date (uwr-preview-<date>-linux)
readme = open(README, encoding='utf-8').read().replace('@PREVIEW@', NAME.replace('uwr-preview-', '').replace('-linux', ''))
assert '@PREVIEW@' not in readme
open(os.path.join(OUT, 'readme.txt'), 'w', encoding='utf-8', newline='\n').write(readme)
head = subprocess.run(['git', '-C', BUILD, 'log', '-1', '--format=%h'], capture_output=True, text=True).stdout.strip()
exh = subprocess.run(['git', '-C', os.path.join(BUILD, 'underworld-exhumed'), 'log', '-1', '--format=%h'], capture_output=True, text=True).stdout.strip()
open(os.path.join(OUT, 'VERSION.txt'), 'w', encoding='utf-8', newline='\n').write(
    'uwr, %s (Linux)\nBuilt from uwr %s (public repository snapshot %s), underworld-exhumed uw-new %s.\n'
    'Source: https://github.com/Balderding/uwr\n' % (NAME, head, PUBLIC, exh))
BAD = ('.ark', '.gr', '.tr', '.byt', '.pak', '.voc', '.xmi', '.rom', '.gguf', '.png', '.jpg', '.sav', '.bmp', '.dat', '.exe', '.dll')
files = []
for d, ds, fs in os.walk(OUT):
    for f in fs:
        p = os.path.join(d, f)
        art = os.path.relpath(p, OUT).replace(os.sep, '/') in ['uwr/newart/8x/objects/' + a for a in PICS]
        assert art or not f.lower().endswith(BAD), p
        assert not f.lower().endswith('.sofa') or os.path.relpath(p, OUT).replace(os.sep, '/') in ['uwr/hrtf/' + h for h in HEADS], p
        files.append(p)
z = zipfile.ZipFile(ZIP, 'w', zipfile.ZIP_DEFLATED, compresslevel=9)
for p in sorted(files):
    rel = os.path.relpath(p, OUTD).replace('\\', '/')
    i = zipfile.ZipInfo.from_file(p, rel)
    i.create_system = 3   # (Unix: unzip keeps the modes)
    i.external_attr = ((0o100755 if rel.split('/', 1)[1] in RUN else 0o100644) << 16)
    i.compress_type = zipfile.ZIP_DEFLATED
    with open(p, 'rb') as f: z.writestr(i, f.read(), compresslevel=9)
z.close()
names = zipfile.ZipFile(ZIP).namelist()
for h in HEADS: assert 'uwr/uwr/hrtf/' + h in names, 'the zip lacks ' + h
print('wrote %s: %d files, %d MB' % (ZIP, len(files), os.path.getsize(ZIP) >> 20))

# tools/mkrelease.py (2026-11-28, from mkrelease_2026_11_23.py): the NEXT GitHub release, the same files plus the
# recorded footsteps (uwr\steps\ with CREDITS.txt; refused without them). Usage: python -I tools/mkrelease.py NAME
# README PUBLIC_COMMIT (NAME e.g. uwr-preview-2026-12-01; README the release's readme text; PUBLIC_COMMIT the public
# repository's snapshot commit). Below, the 11-23 script's own description:
# mkrelease_2026_11_23.py: the second GitHub release (the user, 2026-11-23: "gotta put the next build up there", "or
# the one you just pushed"): the programs of dist\uwr (built from uwr 81e7ef3, the commit pushed as public f02d571),
# for Windows, in the one-folder layout (copied into the player's own game folder, beside UW.EXE). Only named files
# are copied; nothing of the game's own, no ROMs, no player's files, nothing made from the game's art. Refuses when the
# target exists, and when anything looks like a game file, a ROM, a model or a picture.
import os, sys, shutil, zipfile, subprocess, hashlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uwr_paths import ROOT   # the repository (tools\uwr_paths.py)
import keylist               # keybindings.txt from the key table (tools\keylist.py)
# (2026-12-04) UWR_RELEASE_OUT: the folder the package and its zip go to (default <repo>/release); UWR_BUILD_ROOT: the
# checkout whose built files (dist/uwr, build/, underworld-exhumed's build) are packed (default this repository), so a
# worktree can make a trial package from the main checkout's build without writing there. The texts come from here.
BUILD = os.environ.get('UWR_BUILD_ROOT') or ROOT
# (2026-12-04) UWR_DIST: the one-folder build to pack, when dist\uwr is in use (default <build>/dist/uwr)
DIST = os.environ.get('UWR_DIST') or os.path.join(BUILD, 'dist', 'uwr')
if len(sys.argv) != 4: sys.exit(__doc__ or 'usage: tools/mkrelease.py NAME README PUBLIC_COMMIT')
NAME, README, PUBLIC = sys.argv[1], sys.argv[2], sys.argv[3]
OUTD = os.path.join(os.environ.get('UWR_RELEASE_OUT') or os.path.join(ROOT, 'release'), NAME)
ZIP = OUTD + '.zip'
if os.path.exists(OUTD) or os.path.exists(ZIP): sys.exit('refused: %s exists' % OUTD)
OUT = os.path.join(OUTD, 'uwr')

def put(src, rel):
    dst = os.path.join(OUT, rel)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copyfile(src, dst)

for f in ('uwr.exe', 'uwr-vulkan.exe', 'uwview.dll', 'uwview_vk.dll', 'uw_nvngx.dll', 'mt32emu.dll'):
    put(os.path.join(DIST, f), f)
# (2026-12-04) the keys from the program's own key table, not dist's old hand-written list (it named uw-new.exe,
# Play.cmd and folders the package does not have)
open(os.path.join(OUT, 'keybindings.txt'), 'w', encoding='utf-8', newline='\r\n').write(keylist.text(ROOT))
for f in ('phonon.dll', 'soft_oal.dll', 'openal-soft-copying.txt', 'steamaudio-thirdparty.md'):
    put(os.path.join(DIST, 'bin', f), os.path.join('bin', f))
for f in ('nvngx_dlss.dll', 'nvngx_dlssd.dll', 'nvidia-dlss-sdk-license.txt'):   # (not nvngx_dlssnr.dll: DLSS 5, licence unknown)
    put(os.path.join(DIST, 'dlss', f), os.path.join('dlss', f))
for f in sorted(os.listdir(os.path.join(DIST, 'freefonts'))):
    put(os.path.join(DIST, 'freefonts', f), os.path.join('freefonts', f))
# the map maker (Windows) and its presets, beside dlss\ where the renderer looks for it (mapsmake.h)
put(os.path.join(BUILD, 'build', 'laigter-cli.exe'), r'laigter\laigter-cli.exe')
for f in ('creature.preset', 'item.preset', 'sprite_op.preset', 'texture.preset'):
    put(os.path.join(ROOT, 'tools', 'laigter-cli', f), os.path.join('laigter', f))
lic = [p for p in (os.path.join(ROOT, 'tools', 'laigter-cli', 'LICENSE'), os.path.join(ROOT, 'tools', 'laigter-cli', 'license-gpl3.txt'))
       if os.path.exists(p)]
if lic: put(lic[0], r'laigter\license-gpl3.txt')
else:   # (the first release's copy of the GPL text)
    z = zipfile.ZipFile(os.path.join(BUILD, 'release', 'uwr-preview-2026-11-17.zip'))
    os.makedirs(os.path.join(OUT, 'laigter'), exist_ok=True)
    open(os.path.join(OUT, 'laigter', 'license-gpl3.txt'), 'wb').write(z.read('uwr/laigter/license-gpl3.txt'))
t = open(os.path.join(ROOT, 'tools', 'public', 'laigter', 'readme.txt'), encoding='utf-8').read()
t = t.replace("It reads the pictures from YOUR OWN copy of the game in game\\\nand writes the maps to data\\laigter\\.",
              "It reads the pictures from YOUR OWN copy of the game (the folder uwr.exe is in)\nand writes the maps to uwr\\laigter\\.")
t = t.replace("delete the\ndata\\laigter folder", "delete the\nuwr\\laigter folder")
t = t.replace("    laigter-cli         for Linux\n", "")
assert 'data\\laigter' not in t and 'game\\' not in t, t
open(os.path.join(OUT, 'laigter', 'readme.txt'), 'w', encoding='utf-8', newline='\r\n').write(t)
# the settings it starts with, the ROMs' note, the texts
put(os.path.join(ROOT, 'tools', 'public', 'settings.txt'), r'uwr\settings.txt')
put(os.path.join(ROOT, 'tools', 'public', 'put-your-roms-here.txt'), r'roms\put-your-roms-here.txt')
put(os.path.join(ROOT, 'LICENSE'), 'LICENSE.txt')
# (2026-12-04) the package's own notices (what this zip holds and where each licence is; the repository's file is
# about the source tree), and the licence texts that were missing: Munt's and Nuked OPL3's (in uwr.exe) LGPL 2.1
NOTICES = os.path.join(ROOT, 'tools', 'public', 'THIRD-PARTY-NOTICES-package.md')
put(NOTICES, 'THIRD-PARTY-NOTICES.md')
put(os.path.join(ROOT, 'external', 'mt32emu', 'COPYING.LESSER.txt'), os.path.join('uwr', 'licenses', 'munt-LGPL-2.1.txt'))
put(os.path.join(ROOT, 'external', 'mt32emu', 'AUTHORS.txt'), os.path.join('uwr', 'licenses', 'munt-AUTHORS.txt'))
put(os.path.join(ROOT, 'external', 'nuked-opl3', 'LICENSE'), os.path.join('uwr', 'licenses', 'nuked-opl3-LGPL-2.1.txt'))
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
# the recorded footsteps (2026-11-28): every take, SOURCES.txt and CREDITS.txt; never without the credits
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
readme = open(README, encoding='utf-8').read()
# (2026-12-04) tools\public\readme-windows.txt names the preview as @PREVIEW@: NAME's date (uwr-preview-<date>-windows)
readme = readme.replace('@PREVIEW@', NAME.replace('uwr-preview-', '').replace('-windows', ''))
assert '@PREVIEW@' not in readme
open(os.path.join(OUT, 'readme.txt'), 'w', encoding='utf-8', newline='\r\n').write(readme)
head = subprocess.run(['git', '-C', BUILD, 'log', '-1', '--format=%h'], capture_output=True, text=True).stdout.strip()
exh = subprocess.run(['git', '-C', os.path.join(BUILD, 'underworld-exhumed'), 'log', '-1', '--format=%h'], capture_output=True, text=True).stdout.strip()
open(os.path.join(OUT, 'VERSION.txt'), 'w', encoding='utf-8', newline='\r\n').write(
    'uwr, %s (Windows)\nBuilt from uwr %s (public repository snapshot %s), underworld-exhumed uw-new %s.\n'
    'Source: https://github.com/Balderding/uwr\n' % (NAME, head, PUBLIC, exh))
# the checks: nothing of the game's, no ROM, no model, no picture
BAD = ('.ark', '.gr', '.tr', '.byt', '.pak', '.voc', '.xmi', '.rom', '.gguf', '.png', '.jpg', '.sav', '.bmp', '.dat')
files = []
for d, ds, fs in os.walk(OUT):
    for f in fs:
        p = os.path.join(d, f)
        low = f.lower()
        art = os.path.relpath(p, OUT).replace(os.sep, '/') in ['uwr/newart/8x/objects/' + a for a in PICS]
        assert (art or not low.endswith(BAD)) and low not in ('uw.exe', 'uwsound.exe', 'uinstall.exe', 'lha.exe', 'install.olb'), p
        assert not low.endswith('.sofa') or os.path.relpath(p, OUT).replace(os.sep, '/') in ['uwr/hrtf/' + h for h in HEADS], p
        files.append(p)
z = zipfile.ZipFile(ZIP, 'w', zipfile.ZIP_DEFLATED, compresslevel=9)
for p in sorted(files):
    z.write(p, os.path.relpath(p, OUTD).replace('\\', '/'))
z.close()
names = zipfile.ZipFile(ZIP).namelist()
for h in HEADS: assert 'uwr/uwr/hrtf/' + h in names, 'the zip lacks ' + h
print('wrote %s: %d files, %d MB' % (ZIP, len(files), os.path.getsize(ZIP) >> 20))

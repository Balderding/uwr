"""release.py windows|linux DATE COMMIT: the zip of a GitHub release, release/uwr-preview-DATE-windows.zip or -linux.zip (uwr.py release
makes both). The player copies everything in it into their own game folder, beside UW.EXE.

Only files named here go in: our programs, the libraries they use with their licences, our texts, the recorded footsteps, the measured
heads and the pictures approved in tools/public/item-pictures.md5 and wall-pictures.md5 (doors, switches, writings, gravestones). Nothing of the game's own, no ROMs, nobody's saves or settings.
It stops when something is missing, when a notice for others' work is missing, when anything looks like a game file, a ROM, a model or
a picture that is not on the list, and when the zip is there already.

COMMIT is the public repository's snapshot commit (VERSION.txt names it). What we do not build comes from the game folder UWR_GAME and
the SDKs in UWR_TOOLS; UWR_AREA names the Windows build; UWR_RELEASE_OUT: another folder for the zips.
"""
import hashlib, os, re, subprocess, sys, zipfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uwr_paths import ROOT, TOOLS, setting
import keylist

if len(sys.argv) != 4 or sys.argv[1] not in ('windows', 'linux'): sys.exit(__doc__)
SYSTEM, DATE, PUBLIC = sys.argv[1:]
LINUX = SYSTEM == 'linux'
NAME = 'uwr-preview-%s-%s' % (DATE, SYSTEM)
OUT = setting('UWR_RELEASE_OUT', os.path.join(ROOT, 'release'))
ZIP = os.path.join(OUT, NAME + '.zip')
GAME = setting('UWR_GAME', os.path.join(ROOT, 'dist', 'uwr'))
PUB = os.path.join(ROOT, 'tools', 'public')
PORT = os.path.join(ROOT, 'underworld-exhumed', 'uw1', 'build', 'port-' + ('linux' if LINUX else setting('UWR_AREA', 'dev')))
SYSROOT = os.path.join(TOOLS, 'linux-sysroot', 'usr')
RUN = ('uwr-linux', 'uwr.sh', 'laigter/laigter-cli')   # Linux: the files that may run
HEADS = ('KEMAR head (SADIE II).sofa', 'KU100 head (SADIE II).sofa')
files = {}   # name in the zip: bytes


def stop(why): sys.exit('release.py: %s: nothing written' % why)


def put(rel, *path):
    p = os.path.join(*path)
    if not os.path.isfile(p): stop('missing ' + p)
    files[rel] = open(p, 'rb').read()


def text(rel, t): files[rel] = t.encode('utf-8')


def read(*path): return open(os.path.join(*path), encoding='utf-8').read()


def made(name):
    """something built once and rarely: build/ here, or of the repository's main folder when this is a second working folder of it"""
    git = subprocess.run(['git', '-C', ROOT, 'rev-parse', '--path-format=absolute', '--git-common-dir'], capture_output=True, text=True).stdout.strip()
    for r in (ROOT, os.path.dirname(git)):
        if os.path.isfile(os.path.join(r, 'build', name)): return os.path.join(r, 'build', name)
    stop('missing build/' + name)


if os.path.exists(ZIP): stop(ZIP + ' is there already')
# the programs and the libraries beside them
if LINUX:
    lib = os.path.join(SYSROOT, 'lib', 'x86_64-linux-gnu')
    put('uwr-linux', PORT, 'uw1port')
    put('libuwview.so', ROOT, 'build', 'linux', 'libuwview.so')
    put('libmt32emu.so.2', ROOT, 'build', 'munt-linux', 'libmt32emu.so.2')
    for f in ('libSDL3.so.0', 'libsndio.so.7'): put(f, lib, f)
    put('bin/libphonon.so', TOOLS, 'steam-audio', '4.8.1', 'extracted', 'steamaudio', 'lib', 'linux-x64', 'libphonon.so')
    for f in ('libnvidia-ngx-dlss.so.310.9.16', 'libnvidia-ngx-dlssd.so.310.9.16'): put('dlss/' + f, TOOLS, 'dlss-sdk', 'lib', 'Linux_x86_64', 'rel', f)
    put('laigter/laigter-cli', made(os.path.join('linux', 'laigter-cli')))
    text('uwr.sh', read(PUB, 'uwr.sh'))
    for f, d in (('SDL3', 'libsdl3-0'), ('sndio', 'libsndio7.0')): put('uwr/licenses/%s-copyright.txt' % f, SYSROOT, 'share', 'doc', d, 'copyright')
else:
    put('uwr.exe', PORT, 'uw1port.exe'), put('uwview.dll', PORT, 'uwview.dll'), put('mt32emu.dll', PORT, 'mt32emu.dll')
    for f in ('phonon.dll', 'soft_oal.dll', 'openal-soft-copying.txt'): put('bin/' + f, GAME, 'bin', f)
    for f in ('nvngx_dlss.dll', 'nvngx_dlssd.dll'): put('dlss/' + f, GAME, 'dlss', f)
    put('laigter/laigter-cli.exe', made('laigter-cli.exe'))
put('bin/steamaudio-thirdparty.md', GAME, 'bin', 'steamaudio-thirdparty.md')
put('dlss/nvidia-dlss-sdk-license.txt', GAME, 'dlss', 'nvidia-dlss-sdk-license.txt')
for f in sorted(os.listdir(os.path.join(ROOT, 'freefonts'))): put('freefonts/' + f, ROOT, 'freefonts', f)
# the map maker's presets, licence and text
for f in ('creature', 'item', 'sprite_op', 'texture'): put('laigter/%s.preset' % f, ROOT, 'tools', 'laigter-cli', f + '.preset')
put('laigter/license-gpl3.txt', ROOT, 'tools', 'laigter-cli', 'LICENSE-GPL3.txt')
text('laigter/readme.txt', read(PUB, 'laigter', 'readme.txt').replace('@PROGRAM@', 'uwr-linux' if LINUX else 'uwr.exe').replace('@MAKER@', 'laigter-cli' if LINUX else 'laigter-cli.exe'))
# the settings it starts with and the texts
put('uwr/settings.txt', PUB, 'settings.txt')
put('roms/put-your-roms-here.txt', PUB, 'put-your-roms-here.txt')
put('LICENSE.txt', ROOT, 'LICENSE')
put('esc-menu.md', ROOT, 'docs', 'ESC_MENU.md')
put('THIRD-PARTY-NOTICES.md', PUB, 'THIRD-PARTY-NOTICES-package.md')
put('uwr/licenses/munt-LGPL-2.1.txt', ROOT, 'external', 'mt32emu', 'COPYING.LESSER.txt')
put('uwr/licenses/munt-AUTHORS.txt', ROOT, 'external', 'mt32emu', 'AUTHORS.txt')
put('uwr/licenses/nuked-opl3-LGPL-2.1.txt', ROOT, 'external', 'nuked-opl3', 'LICENSE')
text('keybindings.txt', keylist.text(ROOT))
text('readme.txt', read(PUB, 'readme-%s.txt' % SYSTEM).replace('@PREVIEW@', DATE))
rev = lambda d: subprocess.run(['git', '-C', d, 'log', '-1', '--format=%h'], capture_output=True, text=True).stdout.strip()
text('VERSION.txt', 'uwr, %s (%s)\nBuilt from uwr %s (public repository snapshot %s), underworld-exhumed uw-new %s.\nSource: https://github.com/Balderding/uwr\n'
     % (NAME, SYSTEM.capitalize(), rev(ROOT), PUBLIC, rev(os.path.join(ROOT, 'underworld-exhumed'))))
# others' work, never without its section in the notices
notices = files['THIRD-PARTY-NOTICES.md'].decode('utf-8')
for title in ('## The redrawn item pictures', '## The redrawn doors and wall pictures', '## The recorded footsteps', '## The SADIE II heads'):
    if title not in notices: stop('THIRD-PARTY-NOTICES-package.md has no section "%s"' % title)
pictures = {}   # name in the zip: the approved picture's md5
for name, folder in (('item-pictures.md5', 'uwr/newart/8x/objects/'), ('wall-pictures.md5', 'uwr/newsprites/')):
    pictures.update((folder + f, md5) for md5, f in (l.split() for l in read(PUB, name).splitlines() if l.strip()))
for rel, md5 in pictures.items():
    put(rel, GAME, *rel.split('/'))
    if hashlib.md5(files[rel]).hexdigest() != md5: stop('%s is not the approved picture' % rel)
steps = os.path.join(ROOT, 'sounds', 'steps')
for d, _, fs in os.walk(steps):
    for f in fs:
        if f.lower().endswith(('.wav', '.txt')): put('uwr/steps/' + os.path.relpath(os.path.join(d, f), steps).replace(os.sep, '/'), d, f)
if 'uwr/steps/CREDITS.txt' not in files: stop('the footsteps have no CREDITS.txt')
for f in HEADS + ('README.txt',): put('uwr/hrtf/' + f, GAME, 'uwr', 'hrtf', f)
put('uwr/hrtf/LICENSE-Apache-2.0.txt', PUB, 'apache-2.0.txt')

# the texts with the system's own line ends, however git gave them out here; the presets as the map maker reads them everywhere
for rel in files:
    if rel.endswith(('.txt', '.md', '.preset')):
        b = files[rel].replace(b'\r\n', b'\n')
        files[rel] = b if LINUX or rel.endswith('.preset') else b.replace(b'\n', b'\r\n')

# nothing that is not ours to give
BAD = ('.ark', '.gr', '.tr', '.byt', '.pak', '.voc', '.xmi', '.rom', '.gguf', '.png', '.jpg', '.sav', '.bmp', '.dat', '.sofa') + (('.exe', '.dll') if LINUX else ('.so',))
GAMES = ('uw.exe', 'uwsound.exe', 'uinstall.exe', 'lha.exe', 'install.olb')
may = set(pictures) | {'uwr/hrtf/' + h for h in HEADS}
for rel, b in files.items():
    if (rel.lower().endswith(BAD) and rel not in may) or rel.lower().rsplit('/', 1)[-1] in GAMES: stop('%s must not go in' % rel)
    if b'@PREVIEW@' in b or b'@PROGRAM@' in b: stop('%s has a name not filled in' % rel)
os.makedirs(OUT, exist_ok=True)
with zipfile.ZipFile(ZIP, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for rel in sorted(files):
        i = zipfile.ZipInfo('uwr/' + rel, tuple(int(x) for x in re.findall(r'\d+', DATE)[:3]) + (0, 0, 0))
        i.compress_type = zipfile.ZIP_DEFLATED
        if LINUX: i.create_system, i.external_attr = 3, (0o100755 if rel in RUN else 0o100644) << 16   # (Unix: unzip keeps them)
        z.writestr(i, files[rel])
print('wrote %s: %d files, %d MB' % (ZIP, len(files), os.path.getsize(ZIP) >> 20))

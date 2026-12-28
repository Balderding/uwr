"""publish.py: a preview of uwr, from the source to GitHub (uwr.py release).

    python uwr.py release DATE            makes it and checks it, all on this computer: DATE like 2026-12-24 or 2026-12-24b
    python uwr.py release DATE --online   puts what was made and checked on GitHub, with release/notes-DATE.md as its text

The first needs: everything committed, art as listed. It then builds both games, runs every check, makes the public repository's snapshot
(a commit in UWR_PUBLIC, not pushed), looks for private words (UWR_SCAN) and for anything of the original game (tools/originals.py), packs both zips, says what differs from the last ones, and
starts both from clean folders holding only the original game and the zip. The game runs hidden, on the graphics card.
"""
import glob, hashlib, json, os, re, shutil, subprocess, sys, zipfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uwr_paths import ROOT, TOOLS, setting
import art, gamerun, originals

OUT = os.path.join(ROOT, 'release')
PUBLIC = setting('UWR_PUBLIC', os.path.join(ROOT, 'work', 'uwr'))
SCAN = setting('UWR_SCAN')
REPO = 'Balderding/uwr'
BY = '\n\nCo-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>'


def do(*cmd, **kw):
    r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True, errors='replace', **kw)
    if r.returncode: sys.exit('FAILED: %s\n%s' % (' '.join(str(c) for c in cmd[:6]), (r.stdout + r.stderr)[-3000:]))
    return r.stdout.strip()


def git(d, *a, **kw): return do('git', '-C', d, *a, **kw)
def zips(date): return [os.path.join(OUT, 'uwr-preview-%s-%s.zip' % (date, s)) for s in ('windows', 'linux')]
def sha(p): return hashlib.sha256(open(p, 'rb').read()).hexdigest()


def inside(p):
    with zipfile.ZipFile(p) as z: return {i.filename.split('/', 1)[1]: hashlib.md5(z.read(i).replace(b'\r\n', b'\n')).hexdigest() for i in z.infolist() if not i.is_dir()}


def differs(p, date):
    """what the last zip of that system had and this has not, and the other way"""
    system = p.rsplit('-', 1)[1]
    old = sorted((f for f in glob.glob(os.path.join(setting('UWR_LAST', OUT), 'uwr-preview-*-' + system)) + glob.glob(os.path.join(OUT, 'uwr-preview-*-' + system))
                  if os.path.abspath(f) != os.path.abspath(p)), key=os.path.basename)
    if not old: return
    a, b = inside(old[-1]), inside(p)
    print('%s, beside %s:' % (os.path.basename(p), os.path.basename(old[-1])))
    for what, l in (('gone', set(a) - set(b)), ('new', set(b) - set(a)), ('changed', {f for f in a if f in b and a[f] != b[f]})):
        if l: print('  %-8s%d: %s%s' % (what, len(l), ', '.join(sorted(l)[:8]), ' ...' if len(l) > 8 else ''))


def no_originals(a):
    """nothing of the original game in what goes up: the files of the snapshot and both zips"""
    print(do(sys.executable, os.path.join(ROOT, 'tools', 'originals.py'), '--git', PUBLIC, 'HEAD'))
    print(do(sys.executable, os.path.join(ROOT, 'tools', 'originals.py'), *zips(a.date)))


def clean_folder(p):
    """the original game and the zip, nothing else"""
    d = os.path.join(gamerun.WORK, 'package-' + p.rsplit('-', 1)[1][:-4])
    if os.path.isdir(d): shutil.rmtree(d)
    os.makedirs(d)
    for f in ('CRIT', 'CUTS', 'DATA', 'SOUND'): shutil.copytree(os.path.join(gamerun.INSTALLED, f), os.path.join(d, f))
    shutil.copy2(os.path.join(gamerun.INSTALLED, 'UW.EXE'), d)
    with zipfile.ZipFile(p) as z:
        for i in z.infolist():
            if i.is_dir(): continue
            dst = os.path.join(d, i.filename.split('/', 1)[1])
            os.makedirs(os.path.dirname(dst), exist_ok=True), open(dst, 'wb').write(z.read(i))
    shutil.copytree(os.path.join(gamerun.WORK, 'test', 'uwr', 'home'), os.path.join(d, 'uwr', 'home'), ignore=shutil.ignore_patterns('logs', 'recordings'))
    return d


WALK = ['goto 1 54 59', 'turn 16384', 'pitch -2500']   # (a door and writing on level 1)


def start_windows(d):
    test, gamerun.TEST = gamerun.TEST, d
    try: r = gamerun.run('package-windows', ['%d cheat %s' % (30000 + 300 * i, w) for i, w in enumerate(WALK)], 40000, 40500, base=os.path.join(d, 'uwr', 'settings.txt'))
    finally: gamerun.TEST = test
    return r.code, os.path.join(r.dir, 'shot.png')


def start_linux(d, maps):
    """in WSL (UWR_WSL names it), drawn by the processor; its relief maps are the Windows run's (making them there takes minutes)"""
    distro = setting('UWR_WSL')
    if not distro: return None, None
    shutil.copytree(maps, os.path.join(d, 'uwr', 'laigter'), dirs_exist_ok=True)
    open(os.path.join(d, 'script.txt'), 'w', newline='\n').write(''.join('%d cheat %s\n' % (15000 + 300 * i, w) for i, w in enumerate(WALK)))
    open(os.path.join(d, 'start.sh'), 'w', newline='\n').write('''cd "$(dirname "$0")"; T=$(mktemp -d /dev/shm/uwr.XXXX); trap 'rm -rf "$T"' EXIT
tar -cf - . | tar -C "$T" -xf -; H=$PWD; cd "$T"; sed -i s/fullscreen=1/fullscreen=0/ uwr/home/uw1port.cfg
export EXHUME_TEST_CHEATS=1 UWPORT_LLM=0 SDL_VIDEODRIVER=x11 VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json
timeout 150 xvfb-run -a -s "-screen 0 800x600x24" nice sh uwr.sh --home "$T/uwr/home" --input-script script.txt --exit-after 60000 --no-audio \\
  --no-recording --autoload --screenshot-after 55000 --screenshot "$T/game.png" --window-shot "$T/shot.png" > log.txt 2>&1
code=$?; cp shot.png log.txt "$H"; exit $code
''')
    path = '/mnt/' + d[0].lower() + d[2:].replace('\\', '/')
    r = subprocess.run(['wsl.exe', '-d', distro, '--', 'bash', path + '/start.sh'], capture_output=True, timeout=300)
    return r.returncode, os.path.join(d, 'shot.png')


def make(a, build, test):
    if not re.fullmatch(r'\d{4}-\d\d-\d\d[a-z]?', a.date): sys.exit('a date like 2026-12-24 or 2026-12-24b')
    if git(ROOT, 'status', '--porcelain', '-uno'): sys.exit('something is not committed: git status')
    if not SCAN: sys.exit('no private-word check: set UWR_SCAN in uwr.local')
    for p in zips(a.date):
        if os.path.exists(p): sys.exit(p + ' is there already')
    bad = art.check(gamerun.INSTALLED)
    if bad: sys.exit('\n'.join(bad))
    a.what, a.accept = 'all', False
    build(a)
    if test(a): sys.exit('a check failed: no release')
    git(PUBLIC, 'fetch', 'origin')
    if git(PUBLIC, 'rev-list', 'HEAD..origin/main'): sys.exit('GitHub has commits that %s has not: look at them first' % PUBLIC)
    git(PUBLIC, 'reset', '--soft', 'origin/main')   # (a try before this one, never pushed)
    print(do(sys.executable, os.path.join(ROOT, 'tools', 'uwr_export.py'), PUBLIC))
    git(PUBLIC, 'add', '-A')
    print(do(sys.executable, '-I', SCAN, '--diff', PUBLIC, '--cached', PUBLIC))
    env = dict(os.environ, TZ='UTC')
    if git(PUBLIC, 'status', '--porcelain'):
        git(PUBLIC, 'commit', '-m', 'Snapshot %s (uwr %s)%s' % (a.date, git(ROOT, 'rev-parse', '--short', 'HEAD'), BY), env=env)
    commit = git(PUBLIC, 'rev-parse', 'HEAD')
    for system in ('windows', 'linux'):
        print(do(sys.executable, os.path.join(ROOT, 'tools', 'release.py'), system, a.date, commit[:7], env=dict(os.environ, UWR_AREA=a.area)))
    print(do(sys.executable, '-I', SCAN, *zips(a.date)))
    no_originals(a)
    for p in zips(a.date): differs(p, a.date)
    w, l = (clean_folder(p) for p in zips(a.date))
    got = {'Windows': start_windows(w)}
    got['Linux'] = start_linux(l, os.path.join(w, 'uwr', 'laigter'))
    for name, (code, shot) in got.items():
        if shot is None: print('%s: not started here (UWR_WSL is not set)' % name); continue
        if code or not os.path.isfile(shot) or os.path.getsize(shot) < 50000: sys.exit('%s: the package did not start well (%s): %s' % (name, code, shot))
        print('%s: starts from a clean folder; look at %s' % (name, shot))
    json.dump({'commit': commit, 'zips': {os.path.basename(p): sha(p) for p in zips(a.date)}}, open(os.path.join(OUT, a.date + '.json'), 'w'))
    print('made and checked. Nothing is on GitHub yet: write release/notes-%s.md, then uwr.py release %s --online' % (a.date, a.date))


def online(a):
    made, notes = os.path.join(OUT, a.date + '.json'), os.path.join(OUT, 'notes-%s.md' % a.date)
    for p in (made, notes):
        if not os.path.isfile(p): sys.exit('missing ' + p)
    made = json.load(open(made))
    for p in zips(a.date):
        if sha(p) != made['zips'][os.path.basename(p)]: sys.exit(p + ' is not the one that was checked')
    if git(PUBLIC, 'rev-parse', 'HEAD') != made['commit']: sys.exit('the public snapshot has changed since the check')
    gh, tag, env = setting('UWR_GH', 'gh'), 'preview-' + a.date, dict(os.environ)
    if setting('GH_CONFIG_DIR'): env['GH_CONFIG_DIR'] = setting('GH_CONFIG_DIR')
    no_originals(a)
    print(originals.hook(PUBLIC))      # (and git looks once more, at the push itself)
    git(PUBLIC, 'push', 'origin', 'HEAD:main')
    title = open(notes, encoding='utf-8').readline().lstrip('# ').strip()   # (the notes' first line; the rest is the text)
    text = os.path.join(OUT, 'notes-%s.tmp' % a.date)
    open(text, 'w', encoding='utf-8').write(open(notes, encoding='utf-8').read().split('\n', 1)[1].strip() + '\n')
    print(do(gh, 'release', 'create', tag, *zips(a.date), '-R', REPO, '--prerelease', '--target', made['commit'], '--title', title, '--notes-file', text, env=env))
    os.remove(text)
    up = json.loads(do(gh, 'api', 'repos/%s/releases/tags/%s' % (REPO, tag), env=env))
    up = {f['name']: f['digest'] for f in up['assets']}
    wrong = [n for n, h in made['zips'].items() if up.get(n) != 'sha256:' + h]
    if wrong: sys.exit('NOT as made on GitHub: ' + ', '.join(wrong))
    print('the files on GitHub are the ones that were checked')

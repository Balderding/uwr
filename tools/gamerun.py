"""gamerun.py: the built game run hidden, for tests: no window, no sound, no focus taken, its own copy of the saves and
settings each time. tests/game_checks.py uses it; by hand:

    setup_test('dev'); r = run('name', ['5000 cheat goto 1 32 5'], shot=8000, end=9000, sets={...}, env={...})

A build NAME is played in work/game-NAME and tested in work/test: copies of the installed game (setting UWR_GAME, default
dist/uwr) with that build's uwr.exe and uwview.dll put in; the tests' has no settings of its own (the game reads its folder's
settings first, then a check's over them). Only one hidden game uses the graphics card at a time (slot), and only while 3 GB
of its memory is free, so a game or another program in use is not slowed.
"""
import collections, os, shutil, subprocess, sys, threading, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uwr_paths import ROOT, setting

WORK = os.path.join(ROOT, 'work')
INSTALLED = setting('UWR_GAME', os.path.join(ROOT, 'dist', 'uwr'))
LOCK = setting('UWR_GPU_LOCK', os.path.join(WORK, 'gpuslot.lock'))
PROGRAMS = (('uw1port.exe', 'uwr.exe'), ('uwview.dll', 'uwview.dll'))
OLD_PROGRAMS = ('uwview_vk.dll', 'uw_nvngx.dll', 'uwr-vulkan.exe', os.path.join('dlss', 'nvngx_dlssnr.dll'))
NOWIN, BELOW = 0x08000000, 0x00004000
Result = collections.namedtuple('Result', 'code out dir settings')
_here = threading.Lock()


def built(area):
    """the folder a Windows build of that name is in"""
    return os.path.join(ROOT, 'underworld-exhumed', 'uw1', 'build', 'port-' + area)


def setup(area, G=None):
    """work/game-NAME (or the folder G): the installed game's files, this build's programs"""
    G, B = G or os.path.join(WORK, 'game-' + area), built(area)
    for s, _ in PROGRAMS:
        if not os.path.isfile(os.path.join(B, s)): sys.exit('no build named %s (%s): uwr.py build --area %s' % (area, B, area))
    if not os.path.isfile(os.path.join(G, 'UW.EXE')):
        if not os.path.isfile(os.path.join(INSTALLED, 'UW.EXE')): sys.exit('no game in %s: set UWR_GAME in uwr.local' % INSTALLED)
        big = [os.path.normpath(INSTALLED), os.path.normpath(os.path.join(INSTALLED, 'uwr'))]
        shutil.copytree(INSTALLED, G, dirs_exist_ok=True,
                        ignore=lambda d, n: ('llm', 'videos', 'logs') if os.path.normpath(d) in big else ())
    for f in OLD_PROGRAMS:   # (in our own copy only: files of builds before 2026-12-23)
        if os.path.exists(os.path.join(G, f)): os.remove(os.path.join(G, f))
    for s, d in PROGRAMS: shutil.copy2(os.path.join(B, s), os.path.join(G, d))
    return G


TEST = os.path.join(WORK, 'test')


def setup_test(area):
    setup(area, TEST)
    open(os.path.join(TEST, 'uwr', 'settings.txt'), 'w').close()


def _alive(pid):
    r = subprocess.run(['tasklist', '/fi', 'PID eq %d' % pid, '/nh'], capture_output=True, text=True, creationflags=NOWIN)
    return str(pid) in r.stdout


class slot:
    """the graphics card, one hidden game at a time over every session of this computer (LOCK holds the owner's pid)"""
    def __enter__(self):
        _here.acquire()
        while True:
            try:
                fd = os.open(LOCK, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
                os.write(fd, b'%d %d\n' % (os.getpid(), time.time())), os.close(fd)
                break
            except FileExistsError:
                try:
                    pid = int(open(LOCK).read().split()[0])
                    if not _alive(pid): os.remove(LOCK); continue   # (its owner was stopped)
                except (OSError, ValueError, IndexError): pass
                time.sleep(1)
        while True:
            r = subprocess.run(['nvidia-smi', '--query-gpu=memory.free', '--format=csv,noheader,nounits'],
                               capture_output=True, text=True, creationflags=NOWIN)
            if r.returncode or min(int(x) for x in r.stdout.split()) >= 3072: return
            print('waiting: less than 3 GB of the graphics card is free', flush=True), time.sleep(15)

    def __exit__(self, *a):
        try: os.remove(LOCK)
        except OSError: pass
        _here.release()


def run(name, script, shot, end, sets={}, env={}, base=None):
    """one hidden run of the game in work/test: script (lines 'MS what'), a picture at SHOT ms, over at END ms; base: the settings
    file it starts from (none: every setting at its default), sets: settings changed in it"""
    G, out = TEST, os.path.join(WORK, 'runs', name)
    if os.path.isdir(out): shutil.rmtree(out)   # (the same check's last run)
    os.makedirs(out)
    home, settings = os.path.join(out, 'home'), os.path.join(out, 'settings.txt')
    shutil.copytree(os.path.join(G, 'uwr', 'home'), home, ignore=shutil.ignore_patterns('logs', 'recordings'))
    cfg = os.path.join(home, 'uw1port.cfg')
    t = open(cfg).read().replace('fullscreen=1', 'fullscreen=0')
    open(cfg, 'w').write(t)
    lines = [l for l in (open(base).read().splitlines() if base else []) if l.split(' ')[0] not in sets]
    open(settings, 'w').write('\n'.join(lines + ['%s %s' % kv for kv in sets.items()]) + '\n')
    s = os.path.join(out, 'script.txt')
    open(s, 'w').write('\n'.join(script) + '\n')
    e = dict(os.environ, UWPORT_OFFSCREEN='1', EXHUME_TEST_CHEATS='1', UWPORT_LLM='0', UWVIEW_SETTINGS=settings)
    e.update({k: str(v) for k, v in env.items()})
    cmd = [os.path.join(G, 'uwr.exe'), '--data', G, '--home', home, '--input-script', s, '--exit-after', str(end),
           '--no-audio', '--no-recording', '--autoload', '--screenshot-after', str(shot),
           '--screenshot', os.path.join(out, 'game.png'), '--window-shot', os.path.join(out, 'shot.png')]
    with slot():
        try:
            r = subprocess.run(cmd, env=e, cwd=G, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors='replace',
                               creationflags=NOWIN | BELOW, timeout=end / 1000 + 240)
            code, text = r.returncode, r.stderr + r.stdout
        except subprocess.TimeoutExpired as x:
            code, text = 'too long', x.stderr.decode(errors='replace') if isinstance(x.stderr, bytes) else x.stderr or ''
    open(os.path.join(out, 'log.txt'), 'w', encoding='utf-8').write(text)
    kept = {l.split()[0]: l.split()[1:] for l in open(settings) if l.strip() and l[0] != '#'}
    return Result(code, text, out, kept)

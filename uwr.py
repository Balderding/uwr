"""uwr.py: everything done with uwr's source, in one place. On this Windows computer it makes both the Windows and the Linux game.

    python uwr.py build [windows|linux|all]     the programs (windows when not said)
    python uwr.py try                           a game folder with the last build, to play: work/game-NAME/uwr.exe
    python uwr.py test [quick|levels|menu|all]  the checks (all when not said); the game runs hidden
    python uwr.py install                       the last build and the art into your game folder; what they replace is kept in build/backup
    python uwr.py art [add|approve KIND/NNN]    the pictures we drew: art/codex.md, tools/art.py
    python uwr.py release DATE [--online]       a preview made and checked here; with --online, that one put on GitHub: tools/publish.py

    --area NAME    a build of its own name (dev when not said), so several can stand beside each other
    --to FOLDER    install: another game folder than UWR_GAME
    --accept       test levels: today's pictures are the right ones from now on

This computer's folders (the compilers UWR_TOOLS, the game UWR_GAME) are in uwr.local: tools/uwr_paths.py.
"""
import argparse, os, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
ROOT = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from uwr_paths import TOOLS
import art, gamerun, menuguide, publish

WIN = 'port/win32/'
CLANG = [os.path.join(TOOLS, 'llvm', '23.1.4', 'bin', 'clang.exe'), '--target=x86_64-w64-windows-gnu', '--sysroot=' + TOOLS.replace('\\', '/') + '/gcc/mingw64',
         '-fuse-ld=lld', '-static', '-std=c17', '-O1', '-w', '-Isrc', '-I' + WIN]
LIBS = ['-luser32', '-lgdi32', '-lshell32', '-lole32', '-lwinmm', '-ladvapi32']
# the small tests: tests/NAME_test.c with these sources beside it; DIR: given an empty folder, GAME: the game's, LABELS: a file with
# every row of the Esc menu and its tab
UNITS = {'settings': '', 'menuaz': 'LABELS', 'quicksave': '', 'minimap': '', 'settings_dup': '',
         'uwinput': WIN + 'uwinput.c', 'keycard': WIN + 'uwinput.c',
         'firstrun': 'src/base.c %srlog.c DIR' % WIN, 'models': 'src/models.c src/base.c %srlog.c GAME' % WIN,
         'uwjournal': '{0}uwjstore.c {0}uwjournal.c DIR'.format(WIN), 'uwacmat': '{0}uwacmat.c {0}rlog.c DIR'.format(WIN),
         'uwacoustic': '{0}uwacoustic.c {0}uwacmat.c {0}rlog.c'.format(WIN)}
SCRIPTS = {'the guide has every setting': ['tools/menuguide.py', '--check'], 'the art is as listed': ['tools/art.py']}   # (that the shaders and C agree is checked in every build)


def tool(*args, **env):
    """one of tools' programs, its words in build/log; stops everything when it fails"""
    log = os.path.join(ROOT, 'build', 'log', os.path.splitext(os.path.basename(args[0]))[0] + '.txt')
    os.makedirs(os.path.dirname(log), exist_ok=True)
    t = time.time()
    # (four compilers at a time, not one for every core: the computer stays usable)
    boot = 'import os,runpy,sys; os.cpu_count=lambda:4; sys.argv=sys.argv[1:]; sys.path.insert(0,os.path.dirname(sys.argv[0])); runpy.run_path(sys.argv[0],run_name="__main__")'
    with open(log, 'w') as f:
        r = subprocess.run([sys.executable, '-c', boot] + [os.path.join(ROOT, args[0])] + list(args[1:]), cwd=ROOT, stdout=f, stderr=subprocess.STDOUT,
                           stdin=subprocess.DEVNULL, env=dict(os.environ, **env))
    if r.returncode:
        text = open(log, errors='replace').read().splitlines()
        print('\n'.join([l for l in text if 'error' in l.lower()][:20] or text[-20:]))
        sys.exit('FAILED: %s (all of it: %s)' % (args[0], log))
    print('  %s: done in %d s' % (args[0], time.time() - t), flush=True)


def build(a):
    env = {'UWR_AREA': a.area}
    if a.what in ('windows', 'all'):
        tool('tools/portwin32.py', **env)
        print('Windows: ' + os.path.join(gamerun.built(a.area), 'uw1port.exe'))
    if a.what in ('linux', 'all'):
        if not os.path.isfile(os.path.join(ROOT, 'build', 'areas', a.area, 'gen', 'scene_ps_spv.h')): sys.exit('build windows first: the shaders are made there')
        if not os.path.isfile(os.path.join(ROOT, 'build', 'munt-linux', 'libmt32emu.so.2')): tool('tools/buildmunt_linux.py')
        tool('tools/buildview_linux.py', **env)
        tool('tools/portlinux.py')
        print('Linux: ' + os.path.join(gamerun.built('linux'), 'uw1port'))


def try_it(a):
    print('To play it: ' + os.path.join(gamerun.setup(a.area), 'uwr.exe'))


def unit(name):
    d = os.path.join(ROOT, 'build', 'test', name)
    if os.path.isdir(d): shutil.rmtree(d)
    os.makedirs(d)
    words = UNITS[name].split()
    exe, tmp = d + '.exe', os.path.join(ROOT, 'build', 'tmp')
    os.makedirs(tmp, exist_ok=True)
    env = dict(os.environ, TMP=tmp, TEMP=tmp)
    r = subprocess.run(CLANG + ['-o', exe, 'tests/%s_test.c' % name] + [w for w in words if w.endswith('.c')] + LIBS, cwd=ROOT, env=env, capture_output=True, text=True)
    if r.returncode: return name, False, r.stderr
    labels = os.path.join(d, 'labels.txt')
    if 'LABELS' in words: open(labels, 'w').write(''.join('%s\t%s\n' % (r[-2], t) for t, m, r in menuguide.rows() if m != 'PAGE' and r[-2][:1] != '#'))
    args = [{'DIR': d, 'GAME': gamerun.INSTALLED, 'LABELS': labels}[w] for w in words if not w.endswith('.c')]
    try: r = subprocess.run([exe] + args, cwd=d, env=env, capture_output=True, text=True, errors='replace', timeout=120)
    except subprocess.TimeoutExpired: return name, False, 'took longer than two minutes'
    return name, r.returncode == 0, r.stdout + r.stderr


def script(name):
    r = subprocess.run([sys.executable, '-I'] + [os.path.join(ROOT, SCRIPTS[name][0])] + SCRIPTS[name][1:], cwd=ROOT, capture_output=True, text=True)
    return name, r.returncode == 0, r.stdout + r.stderr


def test(a):
    sys.path.insert(0, os.path.join(ROOT, 'tests'))
    import game_checks
    bad = 0

    def say(name, good, text, t=None):
        print('%s %s%s' % ('ok    ' if good else 'FAILED', name, ' (%d s)' % (time.time() - t) if t else ''), flush=True)
        if not good: print('\n'.join('       ' + l for l in text.strip().splitlines()[-25:]))
        return not good
    if a.what in ('quick', 'all'):
        with ThreadPoolExecutor(4) as e:
            for r in list(e.map(unit, UNITS)) + list(e.map(script, SCRIPTS)): bad += say(*r)
    if a.what in ('levels', 'menu', 'all'):
        gamerun.setup_test(a.area)
        for name in ('levels', 'menu') if a.what == 'all' else (a.what,):
            t = time.time()
            wrong, what = game_checks.levels(a.accept) if name == 'levels' else game_checks.menu()
            bad += say('%s: %s' % (name, what), not wrong, '\n'.join(wrong), t)
    print('%d FAILED' % bad if bad else 'all passed')
    return bad


def install(a):
    G = os.path.abspath(a.to or gamerun.INSTALLED)
    if not os.path.isfile(os.path.join(G, 'UW.EXE')): sys.exit('no game in ' + G)
    new = [(os.path.join(gamerun.built(a.area), s), d) for s, d in gamerun.PROGRAMS]
    for s, _ in new:
        if not os.path.isfile(s): sys.exit('no build named %s: uwr.py build' % a.area)
    try:
        for _, d in new:
            if os.path.exists(os.path.join(G, d)): os.rename(os.path.join(G, d), os.path.join(G, d))   # (refused while it runs)
            if os.path.exists(os.path.join(G, d)): open(os.path.join(G, d), 'r+b').close()
    except OSError: sys.exit('the game in %s is running: close it first; nothing changed' % G)
    keep = os.path.join(ROOT, 'build', 'backup', time.strftime('%Y-%m-%d-%H%M%S'))
    for f in [d for _, d in new] + list(gamerun.OLD_PROGRAMS) + [os.path.join('uwr', 'settings.txt')]:
        if os.path.exists(os.path.join(G, f)):
            os.makedirs(os.path.dirname(os.path.join(keep, f)), exist_ok=True)
            shutil.copy2(os.path.join(G, f), os.path.join(keep, f))
    for s, d in new: shutil.copy2(s, os.path.join(G, d))
    for f in gamerun.OLD_PROGRAMS:   # (programs of the DirectX version and DLSS 5: no longer used; kept in the backup)
        if os.path.exists(os.path.join(G, f)): os.remove(os.path.join(G, f))
    print('%d pictures changed' % art.install(G, keep))
    print('installed in %s\nto go back: copy everything in %s over it' % (G, keep))


def release(a):
    return publish.online(a) if a.online else publish.make(a, build, test)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter, usage='uwr.py COMMAND ...')
    s = p.add_subparsers(dest='command', required=True, metavar='')
    for name, f in (('build', build), ('try', try_it), ('test', test), ('install', install), ('art', lambda a: art.run(a.words, gamerun.INSTALLED)), ('release', release)):
        c = s.add_parser(name)
        c.set_defaults(run=f), c.add_argument('--area', default=os.environ.get('UWR_AREA') or 'dev')
        if name == 'build': c.add_argument('what', nargs='?', default='windows', choices=('windows', 'linux', 'all'))
        if name == 'test': c.add_argument('what', nargs='?', default='all', choices=('quick', 'levels', 'menu', 'all')), c.add_argument('--accept', action='store_true')
        if name == 'install': c.add_argument('--to')
        if name == 'art': c.add_argument('words', nargs='*')
        if name == 'release': c.add_argument('date'), c.add_argument('--online', action='store_true')
    a = p.parse_args()
    return a.run(a)


if __name__ == '__main__': sys.exit(main())

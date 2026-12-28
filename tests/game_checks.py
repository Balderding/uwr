"""game_checks.py: the built game checked from the outside, in hidden runs (tools/gamerun.py): uwr.py test runs it.

levels   every level's pictures (textures, objects, creatures, item textures), as the game sums them while it loads, the
         same as tests/level_sums.txt. When the pictures were meant to change: uwr.py test levels --accept
menu     every setting in the Esc menu stepped up to its end, down to its end and back, from an empty settings file: each
         starts at the default of port/win32/settings_list.h, can be changed, and is kept as it was at the end; and with
         every setting moved off its default, each tab's Default settings puts its rows back
"""
import os, re, sys
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(HERE, 'tools'))
import gamerun, menuguide

SUMS = os.path.join(HERE, 'tests', 'level_sums.txt')
SHIPPED = os.path.join(HERE, 'tools', 'public', 'settings.txt')
LEVELS = (((1, 32, 5), (2, 32, 32), (3, 9, 33)), ((4, 32, 32), (5, 32, 12), (6, 32, 32)), ((7, 32, 32), (8, 37, 20)))   # level, tile
TABS = ('Graphics', 'Raytracing', 'Game,Display,Effects,Controls', 'Sound;', 'Footsteps,Sound tuning')   # (Sound; : the tab Sound alone)
ONE_VALUE = ('Resolution',)   # (a new resolution waits for Apply)


def runs(f, parts):
    """the parts two at a time: one game on the graphics card, the next getting ready"""
    with ThreadPoolExecutor(2) as e: return list(e.map(f, range(len(parts))))


def levels(accept=False):
    def part(i):
        L = LEVELS[i]
        r = gamerun.run('levels-%d' % i, ['%d cheat goto %d %d %d' % (5000 + k * 3000, *l) for k, l in enumerate(L)],
                        5000 + len(L) * 3000, 5500 + len(L) * 3000, env=dict(UWVIEW_BUILD_LOG=2), base=SHIPPED,
                        sets=dict(wall_art=0, door_art=0))   # (the sums are of the original's wall and door pictures, whatever art is in the game folder)
        got, lv = {}, 0
        for l in r.out.splitlines():
            m = re.search(r'building level (\d)', l)
            if m: lv = int(m[1])
            elif 'own sums' in l: got[lv] = re.sub('.*own sums: ', '', l).strip()
        return r.code, got, [l for l in r.out.splitlines() if 'does not fit' in l]
    bad, got = [], {}
    for code, g, lost in runs(part, LEVELS):
        got.update(g)
        if code: bad.append('a run ended with %s' % code)
        bad += lost
    text = ''.join('%d %s\n' % kv for kv in sorted(got.items()))
    if accept and not bad and len(got) == 8: open(SUMS, 'w', newline='\n').write(text)
    want = dict(l.split(' ', 1) for l in open(SUMS).read().splitlines()) if os.path.exists(SUMS) else {}
    for lv in range(1, 9):
        if got.get(lv) != want.get(str(lv)): bad.append('level %d: %s, was %s' % (lv, got.get(lv), want.get(str(lv))))
    return bad, '8 levels'


def other(macro, a):
    """a setting's text in settings.txt, not its default"""
    kept = a[10] if macro == 'VIEW' else ''
    lo, hi, d = (menuguide.num(a[k]) for k in (3, 4, 6))
    if kept:
        held = [float(w) if re.fullmatch(r'-?[\d.]+', w) else k for k, w in enumerate(kept.split('|'))]
        return next(w for w, h in zip(kept.split('|'), held) if h != d)
    return '%g' % (lo if d != lo else hi)


def menu():
    dflt = {}
    for tab, macro, a in menuguide.rows():
        if macro in ('VIEW', 'DIAL') and menuguide.cell(macro, a):
            fmt, times, names, kept = a[7], menuguide.num(a[8]), a[9], a[10] if macro == 'VIEW' else ''
            d = menuguide.num(a[6])
            if kept:
                held = [float(w) if re.fullmatch(r'-?[\d.]+', w) else k for k, w in enumerate(kept.split('|'))]
                dflt[tab, a[-2]] = names.split('|')[held.index(d)]
            else: dflt[tab, a[-2]] = menuguide.shown(fmt, times, names, d)

    off = os.path.join(gamerun.WORK, 'menu-off.txt')
    open(off, 'w').write(''.join('%s %s\n' % (a[1], other(m, a)) for t, m, a in menuguide.rows()
                                 if m in ('VIEW', 'DIAL') and a[1] != 'menu_order'))   # (A-Z has no tabs to choose Default settings in)

    def part(i):
        if i == len(TABS): extra, tabs, base = dict(UWR_MENU_WALK_DEFAULTS=1), '', off
        else: extra, tabs, base = {}, TABS[i], None
        for key in (6500, 14000):   # (the first run of new files loads slowly and misses the key: once more)
            name = 'menu-%d' % i
            walk = os.path.join(gamerun.WORK, name + '.txt')
            if os.path.exists(walk): os.remove(walk)
            end = 60000 if key == 6500 else 120000   # (it closes itself when the walk is done)
            r = gamerun.run(name, ['5000 cheat goto 1 32 5'], end - 1000, end, base=base,
                            env=dict(extra, UWR_MENU_WALK=walk, UWR_MENU_WALK_TABS=tabs, UWPORT_MOUSETEST='%d:kd@1/0,%d:ku@1/0' % (key, key + 80)))
            if os.path.exists(walk): return r, open(walk).read().split('\n')
        return r, []
    bad, n = [], 0
    got = runs(part, TABS + ('the defaults',))
    r, L = got.pop()
    now = {tuple(l.split('\t')[1:3]): l.split('\t')[3] for l in L if l.startswith('row\t')}
    back = 0
    bad += ['Default settings, %s: Preset says %s' % (t, v) for (t, l), v in now.items() if l == 'Preset' and v != 'Default']
    if r.code or not now: bad.append('Default settings: the run ended with %s, %d rows' % (r.code, len(now)))
    for tab, macro, a in menuguide.rows():
        if macro not in ('VIEW', 'DIAL') or (tab, a[-2]) not in dflt or (tab, a[-2]) not in now or a[11 if macro == 'VIEW' else 10] == 'PRESET_NO': continue
        back += 1
        if not now[tab, a[-2]].startswith(dflt[tab, a[-2]]): bad.append('Default settings, %s, %s: %s, not %s' % (tab, a[-2], now[tab, a[-2]], dflt[tab, a[-2]]))
    if back < 85: bad.append('Default settings: only %d rows looked at' % back)
    for i, (r, L) in enumerate(got):
        if r.code: bad.append('%s: the run ended with %s' % (TABS[i], r.code))
        if not L: bad.append('%s: the menu was not walked' % TABS[i])
        for k, l in enumerate(L):
            if not l.startswith('row\t'): continue
            _, tab, label = l.split('\t')[:3]
            up, down = L[k + 1].split('\t')[1:], L[k + 2].split('\t')[1:]
            n += 1
            want = dflt.get((tab, label))
            if want is not None and not up[0].startswith(want): bad.append('%s: starts at %s, its default is %s' % (label, up[0], want))
            if len(set(up + down)) < 2 and label not in ONE_VALUE: bad.append('%s: cannot be changed (%s)' % (label, up[0]))
        for tab, macro, a in menuguide.rows():   # what the walk kept: the defaults again
            if macro in ('VIEW', 'DIAL') and a[1] in r.settings and a[10 if macro == 'VIEW' else 9] is not None:
                got, d = r.settings[a[1]][0] if r.settings[a[1]] else '', menuguide.num(a[6])
                if re.fullmatch(r'-?[\d.]+', got) and not (macro == 'VIEW' and a[10]) and abs(float(got) - d) > 1e-3:
                    bad.append('%s: left at %s, was %g' % (a[-2], got, d))
    if n < 180: bad.append('only %d rows walked' % n)
    return bad, '%d settings, %d put back by Default settings' % (n, back)

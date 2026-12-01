"""run2.py (MEASURE harness 2, 2026-11-30): runs measure2.exe once per scene (a fresh process each), hidden, one at a
time, analyses the stereo WAVs (ITD by GCC-PHAT, ILD, the early part's direction), and writes

  results2-<label>.md    the table (README-measure2.md says what each column means)
  results2-<label>.json  every number, for rules2.py and later comparisons
  results2-<label>.txt   measure2.exe's raw lines
  out2\\<label>\\*.wav    the stereo captures (float, 48 kHz)

  python -I X:/uwr/work/steps/measure/run2.py LABEL [--old OLDLABEL] [--only SCENE,...]
     --old: an old harness's results-<OLDLABEL>.json (measure.c, run.py) to compare the five old scenes with
            (cornon3 as it comes; give "none" to skip)
     --only: scene numbers, "cpu", (step 4) "sweep", (step 4.D(b)) "reach" and (step 5) "glide", comma separated
  The environment passes through (MEASURE_CORNER_OFF=1 etc.); UWPORT_OFFSCREEN=1 is always set.
Plain Python (no numpy here): the FFT is written out below."""
import cmath, json, math, os, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
EXE = os.path.join(HERE, 'measure2.exe')
NOWIN = 0x08000000  # CREATE_NO_WINDOW
RATE = 48000
SIGS = ['b300', 'b2k5', 'b12k', 'burst', 'step']
BAND_OF = {'b300': 0, 'b2k5': 1, 'b12k': 2, 'burst': 3, 'step': 3}   # which band of the E line each signal is read in
WAYS = ['dry', 'echo', 'both']
OLD = ['rock', 'shut', 'open', 'clear', 'corner']
# (scene number, name, sizes): the old five at 3 and 7 tiles apart (as the old harness's --dist 3,7), the new ones
NEW = [(5, 'lcorner', [3, 5]), (6, 'tjunc', [3, 5]), (7, 'plank', [2]), (8, 'winding', [3, 5]), (9, 'offaxis', [3, 5]),
       (10, 'wide', [0.6, 1.5]), (11, 'doorside', [1.5, 2.5]), (12, 'plankside', [1, 2])]
CPU_N = [8, 16]
# (step 4) the sweep: the rat 2 m behind a shut door, 2 m in front of the listener, moved across from 2 squares to one
# side to 2 to the other in quarter squares, for a plank door and an iron one (scene 13); one clear twin (the rat in
# line, no door) is every position's reference, so the positions compare as heard
SWEEP = [i * 0.25 for i in range(-8, 9)]
# (MCP, step 4) MEASURE2_SWEEP_FINE=1: eighth-square steps, to tell a roll-off from a one-step jump
if os.environ.get('MEASURE2_SWEEP_FINE') == '1': SWEEP = [i * 0.125 for i in range(-16, 17)]
SWEEP_DOORS = ['planks', 'iron']
# (the review of step 4) the same sweep with a long way round as well (scene 14: a corridor over the top joins the
# rooms), the plank door: its key in the json 'loopplanks'
SWEEP_SETS = [(13, 'planks', 'planks'), (13, 'iron', 'iron'), (14, 'planks', 'loopplanks')]


def db(x):
    return 10 * math.log10(x) if x > 1e-30 else -300.0


def g(d):
    return '%g' % d


# ---- running measure2.exe ----
def run(args, extra_env, outdir):
    env = dict(os.environ, UWPORT_OFFSCREEN='1', UWPORT_FX_SIMTHREADS='2', MEASURE2_OUT=outdir)
    env.update(extra_env)
    p = subprocess.run([EXE, HERE] + args, cwd=HERE, env=env, capture_output=True, text=True, creationflags=NOWIN, timeout=1800)
    if p.returncode == 3:
        sys.exit('run2.py: measure2.exe refuses: the game\'s sources changed since its build. Run build2.sh.\n' + p.stdout)
    return p.stdout, p.stderr, p.returncode


def parse(text):
    """the G, D and E lines of one scene"""
    case = {'E': {}}
    for line in text.splitlines():
        t = line.split()
        if not t:
            continue
        if t[0] == 'G':
            k = t.index
            case.update(name=t[1], scene=int(t[3]), twin=int(t[5]), d=float(t[7]), rock=int(t[9]),
                        src=[float(x) for x in t[k('src') + 1:k('src') + 4]], lis=[float(x) for x in t[k('lis') + 1:k('lis') + 4]],
                        yaw=float(t[k('yaw') + 1]), edge=[float(x) for x in t[k('edge') + 1:k('edge') + 4]],
                        straight=float(t[k('straight') + 1]), az_src=float(t[k('az_src') + 1]), el_src=float(t[k('el_src') + 1]),
                        az_edge=float(t[k('az_edge') + 1]), el_edge=float(t[k('el_edge') + 1]))
        elif t[0] == 'D':
            k = t.index
            f3 = lambda w: [float(x) for x in t[k(w) + 1:k(w) + 4]]
            case['D'] = dict(blocks=int(t[k('blocks') + 1]), dir=f3('dir'), blend=float(t[k('blend') + 1]), az=float(t[k('az') + 1]),
                             el=float(t[k('el') + 1]), heard=f3('heard'), waypoint=f3('waypoint'), raised=int(t[k('raised') + 1]),
                             ours=f3('ours'), occ=float(t[k('occ') + 1]), trans=f3('trans'), de=f3('de'), paths=int(t[k('paths') + 1]),
                             share=float(t[k('share') + 1]), eq=f3('eq'), eg=f3('eg'))
        elif t[0] == 'Y':   # (step 5) the delay handed for the way the sound takes, and that way's extra metres
            k = t.index
            case['delay'] = dict(ms=float(t[k('delay_ms') + 1]), extra_m=float(t[k('extra_m') + 1]))
        elif t[0] == 'S':   # (step 4) the shut door's slot, from the scene's geometry
            k = t.index
            case['slot'] = dict(at=[float(x) for x in t[k('slot') + 1:k('slot') + 4]], az=float(t[k('az') + 1]), el=float(t[k('el') + 1]))
        elif t[0] == 'PN':   # (step 2) how many paths uwac_paths finds (the P lines follow)
            case.setdefault('paths', [])
        elif t[0] == 'P':   # (step 2) a path uwac_paths finds
            k = t.index
            case.setdefault('paths', []).append(dict(type=int(t[k('type') + 1]), id=t[k('id') + 1], arrive=[float(x) for x in t[k('arrive') + 1:k('arrive') + 4]],
                                                     az=float(t[k('az') + 1]), el=float(t[k('el') + 1]), length=float(t[k('length') + 1]),
                                                     gain=[float(x) for x in t[k('gain') + 1:k('gain') + 4]], edges=int(t[k('edges') + 1])))
        elif t[0] == 'E':
            k = t.index
            e = [float(x) for x in t[k('e') + 1:k('e') + 9]]
            early = [float(x) for x in t[k('early') + 1:k('early') + 9]]
            case['E'].setdefault(t[2], {})[t[3]] = dict(onset=float(t[k('onset') + 1]),
                                                        e=[[e[2 * b], e[2 * b + 1]] for b in range(4)],
                                                        early=[[early[2 * b], early[2 * b + 1]] for b in range(4)])
    return case


# ---- the stereo analysis ----
def wav_read(path):
    f = open(path, 'rb').read()
    n = struct.unpack('<I', f[40:44])[0] // 8
    x = struct.unpack('<%df' % (2 * n), f[44:44 + 8 * n])
    return list(x[0::2]), list(x[1::2])


def fft(a, inverse=False):
    """iterative radix-2 FFT of a list of complex (length a power of two)"""
    n = len(a)
    a = list(a)
    j = 0
    for i in range(1, n):
        bit = n >> 1
        while j & bit:
            j ^= bit
            bit >>= 1
        j |= bit
        if i < j:
            a[i], a[j] = a[j], a[i]
    size = 2
    sign = 1 if inverse else -1
    while size <= n:
        w = cmath.exp(sign * 2j * math.pi / size)
        half = size // 2
        for start in range(0, n, size):
            wk = 1
            for k in range(half):
                u, v = a[start + k], a[start + k + half] * wk
                a[start + k], a[start + k + half] = u + v, u - v
                wk *= w
        size *= 2
    if inverse:
        a = [x / n for x in a]
    return a


def onset(l, r, thr=0.01):
    """the first sample where the 1 ms RMS of left + right reaches -20 dB of its peak (the window's middle); -1 if none"""
    W = RATE // 1000
    env, run_ = [], 0.0
    for i in range(len(l)):
        run_ += l[i] * l[i] + r[i] * r[i]
        if i >= W:
            run_ -= l[i - W] * l[i - W] + r[i - W] * r[i - W]
        env.append(max(run_, 0.0))
    pk = max(env) if env else 0
    if pk <= 0:
        return -1
    for i, v in enumerate(env):
        if v >= pk * thr:
            return max(i - W // 2, 0)
    return -1


def gcc_phat(l, r, lo=200, hi=1500, maxlag=0.0009, n=4096):
    """the interaural time difference (s) by GCC-PHAT in lo..hi Hz; + when the right ear hears it first (source on the
    right). None when the window holds no energy"""
    if sum(x * x for x in l) + sum(x * x for x in r) < 1e-30:
        return None
    L = fft([complex(x) for x in l] + [0j] * (n - len(l)))
    R = fft([complex(x) for x in r] + [0j] * (n - len(r)))
    X = []
    for k in range(n):
        f = (k if k < n // 2 else k - n) * RATE / n
        c = L[k] * R[k].conjugate()
        X.append(c / (abs(c) + 1e-30) if lo <= abs(f) <= hi else 0j)
    cc = [x.real for x in fft(X, inverse=True)]
    m = int(maxlag * RATE)
    best, bk = -1e30, 0
    for lag in range(-m, m + 1):
        v = cc[lag % n]
        if v > best:
            best, bk = v, lag
    a, b, c = cc[(bk - 1) % n], cc[bk % n], cc[(bk + 1) % n]
    den = a - 2 * b + c
    frac = 0.5 * (a - c) / den if abs(den) > 1e-30 else 0.0
    return (bk + frac) / RATE


def ild(l, r):
    el, er = sum(x * x for x in l), sum(x * x for x in r)
    return db(el) - db(er) if el > 1e-30 and er > 1e-30 else None


def lateral(az, el):
    """the lateral angle (deg; + right) of a direction: what ITD and ILD can tell apart (front and back look the same)"""
    s = math.sin(math.radians(az)) * math.cos(math.radians(el))
    return math.degrees(math.asin(max(-1.0, min(1.0, s))))


def woodworth(th):
    return th + math.sin(th)


def lat_from_itd(itd, k):
    """the lateral angle (deg) for an ITD, by the Woodworth sphere with the scale k fitted on this run's dry renders"""
    if itd is None or not k:
        return None
    w = itd / k
    lo, hi = -math.pi / 2, math.pi / 2
    if w <= woodworth(lo):
        return -90.0
    if w >= woodworth(hi):
        return 90.0
    for _ in range(60):
        mid = 0.5 * (lo + hi)
        if woodworth(mid) < w:
            lo = mid
        else:
            hi = mid
    return math.degrees(0.5 * (lo + hi))


def iacc(l, r, rate=None):
    """(step 1 of PLAN-steam-pathing.md) the interaural cross-correlation: the largest normalised correlation of the two
    ears within +-1 ms of lag (1: the same in both ears, a sound in the middle of the head)"""
    rate = rate or RATE
    n = min(len(l), len(r))
    el, er = sum(x * x for x in l[:n]), sum(x * x for x in r[:n])
    if el < 1e-20 or er < 1e-20:
        return None
    m, best = rate // 1000, 0.0
    for d in range(-m, m + 1):
        a0, a1 = max(0, -d), min(n, n - d)
        s = sum(l[k] * r[k + d] for k in range(a0, a1))
        if abs(s) > best: best = abs(s)
    return best / math.sqrt(el * er)


def stereo(case, outdir):
    """ITD / ILD of the dry burst's first 6 ms; of the both-mix's first 50 ms; of the echo's own first strong 6 ms"""
    name, S = case['name'], {}
    w6, w50 = 6 * RATE // 1000, 50 * RATE // 1000
    for way in ('dry', 'both', 'echo'):
        p = os.path.join(outdir, '%s_burst_%s.wav' % (name, way))
        if not os.path.exists(p):
            continue
        l, r = wav_read(p)
        o = onset(l, r)
        if way == 'both':   # the whole early window, from the sound's start
            S['mix50_itd'], S['mix50_ild'] = gcc_phat(l[:w50], r[:w50]), ild(l[:w50], r[:w50])
            S['mix50_iacc'] = iacc(l[:w50], r[:w50])   # (step 1 of PLAN-steam-pathing.md, rule 14)
        if way == 'dry' and o >= 0:
            S['dry50_iacc'] = iacc(l[o:o + w50], r[o:o + w50])
        if o >= 0:
            S[way + '_onset_ms'] = o * 1000.0 / RATE
            S[way + '_itd'], S[way + '_ild6'] = gcc_phat(l[o:o + w6], r[o:o + w6]), ild(l[o:o + w6], r[o:o + w6])
        if way == 'echo' and o >= 0:   # the echo's first strong part: its own onset, against the sound's start
            S['echo_first_ms'] = o * 1000.0 / RATE
    case['stereo'] = S


# ---- the tables ----
def level_db(case, sig, way, early=False):
    E = case['E'].get(sig, {}).get(way)
    if not E:
        return None
    b = BAND_OF[sig]
    v = E['early' if early else 'e'][b]
    return db(v[0] + v[1])


def rel(case, ref, sig, way, ref_way='both', early=False):
    a, b = level_db(case, sig, way, early), level_db(ref, sig, ref_way, early)
    return None if a is None or b is None else (a - b if a > -299 else -300.0)


def f1(x, fmt='%.1f'):
    return '' if x is None else fmt % x


def wrap(a):
    return (a + 180) % 360 - 180


def tables(cases, refs, k_itd):
    L = ['| case | d | band | dry | echo | both | echo-dry | early echo-dry | az handed | az src | az edge | el handed | ITD dry us (lat) | ILD dry dB | mix 0-50 ms lat | echo first lat (ms) | onset ms (vs clear) |',
         '|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|']
    for c in cases:
        ref = refs[c['name']]
        S, D = c.get('stereo', {}), c.get('D', {})
        for i, sig in enumerate(SIGS):
            dry, echo, both = rel(c, ref, sig, 'dry'), rel(c, ref, sig, 'echo'), rel(c, ref, sig, 'both')
            ed = None if dry is None or echo is None or (dry < -299 and echo < -299) else echo - dry
            de, ee = level_db(c, sig, 'dry', True), level_db(c, sig, 'echo', True)
            eed = None if de is None or ee is None or (de < -299 and ee < -299) else ee - de
            row = [c['name'].rsplit('_', 1)[0], g(c['d']), sig, f1(dry), f1(echo), f1(both), f1(ed), f1(eed)]
            if i == 0:
                itd = S.get('dry_itd')
                lat_d = lat_from_itd(itd, k_itd)
                mix = lat_from_itd(S.get('mix50_itd'), k_itd)
                ef = lat_from_itd(S.get('echo_itd'), k_itd)
                on, ron = c['E']['burst']['both']['onset'], ref['E']['burst']['both']['onset']
                row += [f1(D.get('az')) + (' raised' if D.get('raised') else '') + (' +paths' if D.get('paths') else ''),
                        f1(c['az_src']), f1(c['az_edge']), f1(D.get('el')),
                        ('%.0f (%.0f)' % (itd * 1e6, lat_d)) if itd is not None and lat_d is not None else '',
                        f1(S.get('dry_ild6')), f1(mix),
                        ('%.0f (%.1f)' % (ef, S['echo_first_ms'])) if ef is not None and 'echo_first_ms' in S else '',
                        '%.2f (%+.2f)' % (on, on - ron) if on >= 0 and ron >= 0 else f1(on, '%.2f')]
            else:
                row += [''] * 9
            L.append('| ' + ' | '.join(row) + ' |')
    return '\n'.join(L) + '\n'


def old_compare(cases, refs, oldj):
    """the five old scenes against the old harness's json (tones there, noise here: only the step is the same signal)"""
    L = ['| case | d | band (old tone / new noise) | old direct | new dry | diff | old final game3 | new both | diff |', '|---|---|---|---|---|---|---|---|---|']
    OS = ['low', 'mid', 'high', 'step']
    NS = ['b300', 'b2k5', 'b12k', 'step']
    out = []
    for c in cases:
        if c['scene'] > 4:
            continue
        o = oldj.get(g(c['d']), {}).get(OLD[c['scene']])
        oc = oldj.get(g(c['d']), {}).get('clear')
        if not o or not oc:
            continue
        ref = refs[c['name']]
        for s in range(4):
            E, F = o[str(s)]['E'], oc[str(s)]['E']
            od = db((E[0] + E[1]) / F[0]) if E[0] + E[1] > 0 else -300.0   # direct and paths, against the clear direct
            of = db(E[7] / F[7]) if E[7] > 0 else -300.0
            nd = rel(c, ref, NS[s], 'dry', 'dry')
            nb = rel(c, ref, NS[s], 'both', 'both')
            out.append(dict(case=OLD[c['scene']], d=c['d'], band=NS[s], old_direct=od, new_dry=nd, old_final=of, new_both=nb))
            L.append('| %s | %s | %s / %s | %.1f | %.1f | %+.2f | %.1f | %.1f | %+.2f |' % (OLD[c['scene']], g(c['d']), OS[s], NS[s], od, nd, nd - od, of, nb, nb - of))
    return '\n'.join(L) + '\n', out


def main():
    args = sys.argv[1:]
    old, only = 'cornon3', None
    if '--old' in args:
        i = args.index('--old'); old = args[i + 1]; del args[i:i + 2]
    if '--only' in args:
        i = args.index('--only'); only = set(args[i + 1].split(',')); del args[i:i + 2]
    label = args[0] if args else 'base'
    outdir = os.path.join(HERE, 'out2', label)
    os.makedirs(outdir, exist_ok=True)
    jobs = []   # (scene, d, twin)
    for sc in range(5):
        for d in (3, 7):
            jobs.append((sc, d, 0))
    for sc, nm, ds in NEW:
        for d in ds:
            jobs.append((sc, d, 0)), jobs.append((sc, d, 1))
            if sc in (5, 6, 8, 10, 11): jobs.append((sc, d, 2))   # (rule 14's twin at the edge's bearing)
    for d in (3, 7): jobs.append((4, d, 2))
    raw, cases, twins, etwins = '', [], {}, {}
    for sc, d, tw in jobs:
        if only and str(sc) not in only:
            continue
        env = {'MEASURE_DIST': g(d)}
        if tw:
            env['MEASURE2_CLEAR'] = '1'
        if tw == 2:
            env['MEASURE2_EDGE_TWIN'] = '1'
        out, err, rc = run([str(sc)], env, outdir)
        raw += out
        c = parse(out)
        if 'name' not in c or rc:
            print('scene %d d %s: no result (exit %d)\n%s\n%s' % (sc, g(d), rc, out[-2000:], err[-2000:]))
            continue
        stereo(c, outdir)
        print('done', c['name'], flush=True)
        if tw == 2: etwins[c['name'].replace('_edge', '')] = c
        elif tw: twins[c['name'].replace('_clear', '')] = c
        else: cases.append(c)
    # each case's reference: the old clear line at the same distance for the old five; else the scene's clear twin
    clear = {c['d']: c for c in cases if c['scene'] == 3}
    refs = {}
    for c in cases:
        refs[c['name']] = clear.get(c['d']) if c['scene'] <= 4 else twins.get(c['name'])
    cases = [c for c in cases if refs.get(c['name'])]
    # the ITD ruler: the Woodworth sphere's scale fitted on this run's dry renders (the handed direction is exact
    # there, so this is circular for the dry: it is only a ruler for the mix and the echo)
    num = den = 0.0
    for c in cases + list(twins.values()):
        itd, D = c.get('stereo', {}).get('dry_itd'), c.get('D')
        if itd is None or not D or D['blend'] < 0.5:
            continue
        lt = lateral(D['az'], D['el'])
        if abs(lt) > 70:
            continue
        w = woodworth(math.radians(lt))
        num, den = num + itd * w, den + w * w
    k_itd = num / den if den > 0 else None
    for c in cases:   # the lateral angles, for rules2.py
        S = c.get('stereo', {})
        c['lat'] = dict(src=lateral(c['az_src'], c['el_src']), edge=lateral(c['az_edge'], c['el_edge']),
                        handed=lateral(c['D']['az'], c['D']['el']) if c.get('D') else None,
                        dry_itd=lat_from_itd(S.get('dry_itd'), k_itd), mix50=lat_from_itd(S.get('mix50_itd'), k_itd),
                        echo_first=lat_from_itd(S.get('echo_itd'), k_itd))
    # (step 4) the sweep behind a shut door: one process a position and door, and its one clear twin
    sweep, sweep_ref = {}, None
    if not only or 'sweep' in only:
        out, err, rc = run(['13'], {'MEASURE_DIST': '0', 'MEASURE2_CLEAR': '1'}, outdir)
        raw += out
        c = parse(out)
        if 'name' in c and not rc:
            sweep_ref = c
        for sc, door, key in SWEEP_SETS:
            for d in SWEEP:
                out, err, rc = run([str(sc)], {'MEASURE_DIST': g(d), 'MEASURE_DOOR': door}, outdir)
                raw += out
                c = parse(out)
                if 'name' not in c or rc:
                    print('sweep %s %s: no result (exit %d)\n%s\n%s' % (key, g(d), rc, out[-2000:], err[-2000:]))
                    continue
                sweep.setdefault(key, []).append(c)
            print('done sweep', key, flush=True)
    # the CPU scene: the time of each tick (a run alone), and the taut cache's misses (a second run with the log)
    cpu = {}
    if not only or 'cpu' in only:
        for n, by_door in [(n, 0) for n in CPU_N] + [(n, 1) for n in CPU_N]:
            # (the review of step 4) the second pair: the sources walking behind a shut plank door (MEASURE2_CPU_DOOR)
            de = {'MEASURE2_CPU_DOOR': '1'} if by_door else {}
            key = '%d%s' % (n, ' by a door' if by_door else '')
            out, _, _ = run(['cpu', str(n)], de, outdir)
            raw += out
            last = [l for l in out.splitlines() if l.startswith('CPU sources') and 'mean_ms' in l]
            ticks = [float(l.split()[3]) for l in out.splitlines() if l.startswith('T ')]
            _, err, _ = run(['cpu', str(n)], dict(de, UWPORT_TAUT_LOG='1'), outdir)
            miss, cur = {}, None
            for l in err.splitlines():
                if l.startswith('tick '):
                    cur = int(l.split()[1]); miss[cur] = 0
                elif l.startswith('taut:') and cur is not None:
                    miss[cur] += 1
            t = last[0].split() if last else []
            cpu[key] = dict(mean_ms=float(t[4]), worst_ms=float(t[6]), mean_round_ms=float(t[8]), worst_round_ms=float(t[10]),
                               ticks=len(ticks), misses=sum(miss.values()), worst_misses=max(miss.values()) if miss else 0,
                               ticks_with_misses=sum(1 for v in miss.values() if v)) if t else {}
            # (step 2) the paths' ids tick to tick, a third run (its uwac_paths calls are not timed apart)
            out, err, _ = run(['cpu', str(n)], dict(de, MEASURE2_PATHS='1'), outdir)
            pid = [l.split() for l in out.splitlines() if l.startswith('PID ')]
            if pid and cpu[key]:
                t = pid[0]
                cpu[key].update(paths_compared=int(t[4]), topo_changes=int(t[6]), same_topo_paths=int(t[8]), id_changes=int(t[10]),
                                   id_change_lines=[l for l in err.splitlines() if l.startswith('id change')][:20])
            print('done cpu', key, cpu[key], flush=True)
    # (step 5) the delay's glide: a 1 kHz tone, its delay 0 -> 20 ms -> 5 ms (measure2.c glide_test)
    glide = {}
    if not only or 'glide' in only:
        for key, ge in (('dry', {}), ('echo', {'MEASURE2_GLIDE_ECHO': '1', 'UWPORT_ECHO_FEED_RAW': os.path.join(outdir, 'glide-feed.raw')})):   # (2026-12-01: the echo path's feed too)
            out, _, _ = run(['glide'], ge, outdir)
            t = [l.split() for l in out.splitlines() if l.startswith('GLIDE ')]
            if t:
                t = t[0]
                gl = dict(f_dev_pct=float(t[2]), click_ratio=float(t[4]), end_ms=float(t[6]), target_ms=float(t[8]), settle_s=float(t[10]))
                if key == 'dry': glide.update(gl)
                else: glide['echo'] = gl
        print('done glide', glide, flush=True)
    # (step 4.D(b)) the reach's edge: the rat walking out, pacing at it, and back; the row on, and Off
    reach = {}
    if not only or 'reach' in only:
        for key, de in (('on', {}), ('off', {'MEASURE2_REACH_FADE_OFF': '1'})):
            out, _, _ = run(['reach'], de, outdir)
            t = [l.split() for l in out.splitlines() if l.startswith('REACH ')]
            if t:
                t = t[0]
                reach[key] = dict(gone=int(t[4]), back=int(t[6]), gone_pacing=int(t[8]), back_pacing=int(t[10]), worst_step_db=float(t[12]), ticks=int(t[14]))
            print('done reach', key, reach.get(key), flush=True)
    envs = ', '.join('%s=%s' % (k, v) for k, v in sorted(os.environ.items()) if k.startswith('MEASURE'))
    md = '# Harness 2 results: %s\n\nEnvironment: %s\n\n' % (label, envs or 'as it comes (no MEASURE_ switches)')
    md += ('Levels: dB against the reference\'s both-mix (the old clear line at the same distance for the five old scenes, '
           'else the scene\'s clear twin), each band read through its own octave filter. ITD ruler: Woodworth scale '
           'k = %s s (fitted on this run\'s dry renders, so the dry ITD column is circular: a check only).\n\n' % ('%.6f' % k_itd if k_itd else 'none'))
    md += tables(cases, refs, k_itd)
    oldj, cmp = None, []
    if old != 'none' and os.path.exists(os.path.join(HERE, 'results-%s.json' % old)):
        oldj = json.load(open(os.path.join(HERE, 'results-%s.json' % old)))
        t, cmp = old_compare(cases, refs, oldj)
        md += '\n## The five old scenes against the old harness (results-%s.json)\n\n' % old
        md += ('Old: tone bursts at 250 Hz / 2.5 kHz / 14 kHz, direct (+paths) against the clear direct, and the final '
               'mix (game3 timing) against the clear final. New: noise octaves at 300 Hz / 2.5 kHz / 12 kHz, dry against '
               'the clear dry, both against the clear both. Only the step is the same signal in both.\n\n') + t
    if cpu:
        md += '\n## CPU: sources walking a corridor round a corner, the listener walking too (100 ms ticks, 15 s)\n\n'
        md += '| sources | mean tick ms | worst tick ms | mean uwac_path_round ms | worst uwac_path_round ms | taut misses (all) | worst misses in a tick | ticks with a miss |\n|---|---|---|---|---|---|---|---|\n'
        for n, v in cpu.items():
            if v:
                md += '| %s | %.3f | %.3f | %.3f | %.3f | %d | %d | %d of %d |\n' % (n, v['mean_ms'], v['worst_ms'], v['mean_round_ms'], v['worst_round_ms'], v['misses'], v['worst_misses'], v['ticks_with_misses'], v['ticks'])
        if any('paths_compared' in v for v in cpu.values()):
            md += ('\nThe paths\' ids (uwac_paths, step 2), each source tick to tick: a tick whose ways keep their types and bends '
                   '(the same topology) should keep their ids.\n\n| sources | source-ticks compared | topology changed | paths with the same topology | their id changed |\n|---|---|---|---|---|\n')
            for n, v in cpu.items():
                if 'paths_compared' in v:
                    md += '| %s | %d | %d | %d | %d |\n' % (n, v['paths_compared'], v['topo_changes'], v['same_topo_paths'], v['id_changes'])
    if any(c.get('paths') is not None for c in cases):
        md += ('\n## Paths (uwac_paths, step 2: logged only)\n\nType 0 the straight line (clear or through rock), 1 through a shut '
               'leaf, 2 round the edges (heard from the last edge, nudged 0.05 tile into the open), 3 under a door. Azimuth in the '
               'listener\'s frame (0 ahead, + right); length in tiles; gains by band as today\'s sums give them.\n\n'
               '| case | d | way | type | id | arrive az (el) | az src | az edge | length | gain dB (300 / 2.5k / 12k) | bends |\n|---|---|---|---|---|---|---|---|---|---|---|\n')
        gdb = lambda x: '%.1f' % (20 * math.log10(x)) if x > 1e-15 else '-inf'
        for c in cases:
            ps = c.get('paths', [])
            if not ps:
                md += '| %s | %s | (none) | | | | %.1f | %.1f | | | |\n' % (c['name'].rsplit('_', 1)[0], g(c['d']), c['az_src'], c['az_edge'])
            for i, p in enumerate(ps):
                md += '| %s | %s | %d | %d | %s | %.1f (%.1f) | %.1f | %.1f | %.2f | %s | %d |\n' % (
                    c['name'].rsplit('_', 1)[0], g(c['d']), i, p['type'], p['id'], p['az'], p['el'], c['az_src'], c['az_edge'], p['length'],
                    ' / '.join(gdb(x) for x in p['gain']), p['edges'])
    if sweep and sweep_ref:
        md += ('\n## Sweep behind a shut door (step 4)\n\nThe rat 2 m behind the door, the listener 2 m in front, the rat moved across '
               '(squares, + toward +z). dB against the one clear twin (the rat in line, no door), so the positions compare as '
               'heard. "heard": where the game hands the sound (az / el in the listener\'s frame); "slot": the door\'s slot as the '
               'scene\'s geometry gives it; flag: what ac_path passed (0 plain, 1 a way round, 2 or 3 through a door).\n\n'
               '| door | across | dry 300 | dry 2.5k | dry 12k | both 300 | both 2.5k | both 12k | heard az (el) | slot az (el) | src az (el) | flag |\n'
               '|---|---|---|---|---|---|---|---|---|---|---|---|\n')
        for door, cs in sweep.items():
            for c in cs:
                D, S = c.get('D', {}), c.get('slot', {})
                lv = [rel(c, sweep_ref, b, w) for w in ('dry', 'both') for b in ('b300', 'b2k5', 'b12k')]
                md += '| %s | %s | %s | %.1f (%.1f) | %.1f (%.1f) | %.1f (%.1f) | %d |\n' % (
                    door, g(c['d']), ' | '.join(f1(x) for x in lv), D.get('az', 0), D.get('el', 0), S.get('az', 0), S.get('el', 0),
                    c['az_src'], c['el_src'], D.get('raised', 0))
    open(os.path.join(HERE, 'results2-%s.txt' % label), 'w').write(raw)
    json.dump(dict(label=label, env={k: v for k, v in os.environ.items() if k.startswith('MEASURE')}, k_itd=k_itd,
                   cases=cases, refs={k: v['name'] for k, v in refs.items() if v}, twins=twins, etwins=etwins, old=old if oldj else None,
                   old_compare=cmp, cpu=cpu, sweep=sweep, sweep_ref=sweep_ref, reach=reach, glide=glide), open(os.path.join(HERE, 'results2-%s.json' % label), 'w'), indent=1)
    open(os.path.join(HERE, 'results2-%s.md' % label), 'w').write(md)
    print(md)


if __name__ == '__main__':
    main()

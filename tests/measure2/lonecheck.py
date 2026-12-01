"""lonecheck.py (the review of step 4): one row Off against all On, case by case. For each scene and each sweep
position: the largest dry difference (Off less On, dB, any band and signal, both read against their own run's
reference), and whether Off is ever quieter than On by more than 0.2 dB (for a row that must never make the sound
louder, On may only be quieter: then "On louder" must stay empty).

  python -I lonecheck.py OFFLABEL ONLABEL"""
import json, math, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
SIGS = ['b300', 'b2k5', 'b12k', 'burst', 'step']
BAND_OF = {'b300': 0, 'b2k5': 1, 'b12k': 2, 'burst': 3, 'step': 3}


def db(x):
    return 10 * math.log10(x) if x > 1e-30 else -300.0


def level(c, sig, way):
    v = c['E'][sig][way]['e'][BAND_OF[sig]]
    return db(v[0] + v[1])


def rel(c, r, sig):
    a = level(c, sig, 'dry')
    return -300.0 if a < -299 else a - level(r, sig, 'dry')


def pairs(J):
    allc = {c['name']: c for c in J['cases']}
    allc.update({c['name']: c for c in J['twins'].values()})
    out = {c['name']: (c, allc[J['refs'][c['name']]]) for c in J['cases']}
    for key, cs in (J.get('sweep') or {}).items():
        for c in cs:
            out[c['name']] = (c, J['sweep_ref'])
    return out


def main():
    off, on = sys.argv[1], sys.argv[2]
    A = pairs(json.load(open(os.path.join(HERE, 'results2-%s.json' % off))))
    B = pairs(json.load(open(os.path.join(HERE, 'results2-%s.json' % on))))
    same, differ, on_louder = [], [], []
    for name in sorted(A):
        if name not in B:
            continue
        (a, ar), (b, br) = A[name], B[name]
        d = [(rel(a, ar, s) - rel(b, br, s), s) for s in SIGS if max(rel(a, ar, s), rel(b, br, s)) > -60]
        worst = max(d, key=lambda x: abs(x[0])) if d else (0.0, '-')
        (same if abs(worst[0]) <= 0.2 else differ).append((name, worst))
        lo = min(d) if d else (0.0, '-')
        if lo[0] < -0.2:
            on_louder.append((name, lo))
    print('lonecheck: %s (the row Off) against %s (all On)' % (off, on))
    print('%d cases within 0.2 dB; %d differ:' % (len(same), len(differ)))
    for name, (v, s) in differ:
        print('  %-22s Off less On %+.1f dB (%s)' % (name, v, s))
    print('On louder than Off by more than 0.2 dB in %d case(s)%s' % (len(on_louder), ':' if on_louder else ''))
    for name, (v, s) in on_louder:
        print('  %-22s On %+.1f dB over Off (%s)' % (name, -v, s))


if __name__ == '__main__':
    main()

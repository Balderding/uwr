"""band16.py LABEL: rule 16's per-band error split into its two halves for each raised case: the gains we HANDED
(D line "ours", the game's own numbers) against the formula (Maekawa C2 40 on the way's extra + spreading), and the
dry MEASURED (against the clear twin) against what we handed (Steam Audio's direct effect, its band split, the HRTF)."""
import json, math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
J = json.load(open(os.path.join(HERE, 'results2-%s.json' % sys.argv[1])))
allc = {c['name']: c for c in J['cases']}; allc.update({c['name']: c for c in J['twins'].values()})
refs = {k: allc[v] for k, v in J['refs'].items()}
BANDS, BI = ['b300', 'b2k5', 'b12k'], {'b300': 0, 'b2k5': 1, 'b12k': 2}
LAM = {'b300': 343 / 300, 'b2k5': 343 / 2500, 'b12k': 343 / 12000}
def db(x): return 10 * math.log10(x) if x > 1e-30 else -300.0
def lv(c, sig, way):
    E = c['E'].get(sig, {}).get(way)
    if not E: return None
    v = E['e'][BI[sig]]; return db(v[0] + v[1])
print('%-14s %-5s %7s %7s %7s | %7s %7s' % ('case', 'band', 'formula', 'handed', 'meas.', 'h-f', 'm-h'))
for c in J['cases']:
    D = c.get('D') or {}
    if D.get('raised') != 1: continue
    way = next((p['length'] for p in c.get('paths', []) if p['type'] == 2), None)
    if not way or way <= c['straight']: continue
    delta = (way - c['straight']) * 2.4
    for b in BANDS:
        f = -10 * math.log10(3 + 40 * delta / LAM[b]) + 20 * math.log10(c['straight'] / way)
        h = 20 * math.log10(max(D['ours'][BI[b]], 1e-9))
        a, r = lv(c, b, 'dry'), lv(refs[c['name']], b, 'dry')
        m = a - r if a is not None and r is not None else float('nan')
        print('%-14s %-5s %7.1f %7.1f %7.1f | %+7.1f %+7.1f' % (c['name'], b, f, h, m, h - f, m - h))

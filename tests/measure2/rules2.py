"""rules2.py (MEASURE harness 2, 2026-11-30): the pass/fail rules of PLAN-rays-paths.md, fixed before any tuning
(CRITIQUE-rays-dictate.md: thresholds must not be fitted to the design; EVAL-PLAN-rays-paths-2026-11-30-2110.md:
each rule must be able to fail on af2859c). Reads run2.py's results2-<label>.json and prints PASS / FAIL / SKIP per
rule and case. Exit code 1 on any counted FAIL. Rules marked [step N] belong to a later step of the plan: they are
worked out and printed, but not counted until that step.

  python -I rules2.py LABEL [--ref REFLABEL] [--base BASELABEL]
     --base: the af2859c run in noise bands that rule 4 holds the plank door to ("base" as it comes)
     --ref: a harness-2 run of the same code with the new rows Off (or the base it must equal): the Off rule
            (dry within 0.2 dB in every case and band, echoes within 1 dB) is checked against it (and the sweep's
            positions, when both runs have the sweep)
  Rules 10 and 11 (step 4, the sweep behind a shut door and the sound from under it) were written before step 4's
  code and first run on that step's starting point (results2-step4pre)."""
import json, math, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
SIGS = ['b300', 'b2k5', 'b12k', 'burst', 'step']
BANDS = ['b300', 'b2k5', 'b12k']
BAND_OF = {'b300': 0, 'b2k5': 1, 'b12k': 2, 'burst': 3, 'step': 3}
# the shut plank door's direct on af2859c by the OLD harness's tones (250 Hz / 2.5 kHz / 14 kHz; results-cornon3).
# Read with noise octaves the same door is -20.7 / -26.1 / -32.0 (plank_2) and -20.7 / -26.0 / -31.4 (shut_3): the
# 12 kHz octave reaches down to 8.5 kHz, where Steam Audio's direct EQ still passes some of its mid band. So rule 4
# holds each case to af2859c's own noise-band numbers (results2-<base>.json, --base, "base" as it comes) and keeps
# these tone figures only when there is no base run.
AF2859C_PLANK = {'b300': -20.5, 'b2k5': -26.1, 'b12k': -32.2}
results, counted_fail = [], 0


# (2026-12-01, rule 10 by band) the sweep's geometry (measure2.c scene 13, acoustics_tile_m 2.4; uwacoustic.c door_point,
# DOOR_LEFT / DOOR_RIGHT): in plan view, metres, the door's plane x 0, the rat 2 m behind it and the listener 2 m in
# front, the door tile's face on the rat's side half a tile (1.2 m) behind the plane, its corners at z +-1.2 (the
# tiles beside it rock), the slot 0.23 tile (0.552 m) either side of the door's middle; the rat d tiles across.
SWEEP_TM, SWEEP_LAM = 2.4, [343 / 300, 343 / 2500, 343 / 12000]


def knife_db(d):
    """A point source's loss by band at the sweep's position d (tiles), by ITU-R P.526's knife edge, J(v) = 6.9 + 20
    log10(sqrt((v - 0.1)^2 + 1) + v - 0.1), v = +-sqrt(4 delta / lambda) (negative while the rat still sees past the
    jamb's corner): continuous, 6 dB at the shadow line, nothing far in sight. delta: the way round the corner to the
    slot against the straight line to it."""
    sx, sz = -2.0, d * SWEEP_TM
    cz = max(-0.552, min(0.552, sz * 0.5))
    zf = sz + (cz - sz) * 0.4
    ez = 1.2 if sz >= 0 else -1.2
    dl = math.hypot(-1.2 - sx, ez - sz) + math.hypot(1.2, cz - ez) - math.hypot(sx, cz - sz)
    sign = 1 if abs(zf) > 1.2 else -1
    out = []
    for lam in SWEEP_LAM:
        v = sign * math.sqrt(4 * dl / lam)
        out.append(0.0 if v <= -0.78 else 6.9 + 20 * math.log10(math.sqrt((v - 0.1) ** 2 + 1) + v - 0.1))
    return out


def db(x):
    return 10 * math.log10(x) if x > 1e-30 else -300.0


def wrap(a):
    return (a + 180) % 360 - 180


def level(c, sig, way, early=False):
    E = c['E'].get(sig, {}).get(way)
    v = E['early' if early else 'e'][BAND_OF[sig]]
    return db(v[0] + v[1])


def level_db_e(c, sig, way, early):
    """(rules 15) a case's level in dB of sig's own band, the whole or the first 50 ms"""
    E = c['E'].get(sig, {}).get(way)
    if not E:
        return None
    v = E['early' if early else 'e'][BAND_OF[sig]]
    return db(v[0] + v[1])


def rel(c, ref, sig, way, ref_way):
    a = level(c, sig, way)
    return -300.0 if a < -299 else a - level(ref, sig, ref_way)


def say(rule, case, verdict, why, counted=True):
    global counted_fail
    tag = '' if counted else ' (not counted)'
    print('%-4s %-34s %-18s %s%s' % (verdict, rule, case, why, tag))
    results.append(dict(rule=rule, case=case, verdict=verdict, why=why, counted=counted))
    if verdict == 'FAIL' and counted:
        counted_fail += 1


def main():
    args = sys.argv[1:]
    ref_label, base_label = None, 'base'
    if '--base' in args:
        i = args.index('--base'); base_label = args[i + 1]; del args[i:i + 2]
    echo_label = None   # (step 1 of PLAN-steam-pathing.md, rule 15) --echoref LABEL: the same code with Corner echoes alone Off
    if '--echoref' in args:
        i = args.index('--echoref'); echo_label = args[i + 1]; del args[i:i + 2]
    if '--ref' in args:
        i = args.index('--ref'); ref_label = args[i + 1]; del args[i:i + 2]
    label = args[0] if args else 'base'
    J = json.load(open(os.path.join(HERE, 'results2-%s.json' % label)))
    cases = {c['name']: c for c in J['cases']}
    allc = dict(cases)
    allc.update({c['name']: c for c in J['twins'].values()})
    refs = {k: allc[v] for k, v in J['refs'].items()}
    print('rules2.py on results2-%s.json (%s)\n' % (label, ', '.join('%s=%s' % kv for kv in J['env'].items()) or 'no MEASURE_ switches'))

    # 1. Off reproduces: against the old harness (the step: the one signal both harnesses play) and, with --ref, a
    #    harness-2 run (every band)
    for o in J.get('old_compare', []):
        if o['band'] != 'step':
            continue
        d = o['new_dry'] - o['old_direct']
        say('1 old harness, dry within 0.2', '%s_%g' % (o['case'], o['d']), 'PASS' if abs(d) <= 0.2 else 'FAIL',
            'step: old direct %.2f, new dry %.2f (%+.2f dB)' % (o['old_direct'], o['new_dry'], d))
    if not J.get('old_compare'):
        say('1 old harness, dry within 0.2', '-', 'SKIP', 'no old harness json in this run')
    if ref_label:
        R = json.load(open(os.path.join(HERE, 'results2-%s.json' % ref_label)))
        rc = {c['name']: c for c in R['cases']}
        rall = dict(rc); rall.update({c['name']: c for c in R['twins'].values()})
        for name, c in cases.items():
            if name not in rc:
                continue
            r, rr, cr = rc[name], rall[R['refs'][name]], refs[name]
            worst_dry = max([abs(rel(c, cr, s, 'dry', 'dry') - rel(r, rr, s, 'dry', 'dry')) for s in SIGS
                             if rel(r, rr, s, 'dry', 'dry') > -60] or [0])   # (bands under -60 dB: silent both times)
            worst_echo = max([abs(rel(c, cr, s, 'echo', 'echo') - rel(r, rr, s, 'echo', 'echo')) for s in SIGS
                              if rel(r, rr, s, 'echo', 'echo') > -60] or [0])
            say('1b Off = %s (dry 0.2, echo 1)' % ref_label, name, 'PASS' if worst_dry <= 0.2 and worst_echo <= 1.0 else 'FAIL',
                'worst dry diff %.2f dB, worst echo diff %.2f dB' % (worst_dry, worst_echo))
        # (step 4) the sweep's positions too, when both runs have it (each against its own run's clear twin)
        if J.get('sweep') and R.get('sweep') and J.get('sweep_ref') and R.get('sweep_ref'):
            for door, cs in J['sweep'].items():
                rs = {c['d']: c for c in R['sweep'].get(door, [])}
                for c in cs:
                    r = rs.get(c['d'])
                    if not r:
                        continue
                    wd = max([abs(rel(c, J['sweep_ref'], s, 'dry', 'dry') - rel(r, R['sweep_ref'], s, 'dry', 'dry')) for s in SIGS
                              if rel(r, R['sweep_ref'], s, 'dry', 'dry') > -60] or [0])
                    we = max([abs(rel(c, J['sweep_ref'], s, 'echo', 'echo') - rel(r, R['sweep_ref'], s, 'echo', 'echo')) for s in SIGS
                              if rel(r, R['sweep_ref'], s, 'echo', 'echo') > -60] or [0])
                    say('1b Off = %s (dry 0.2, echo 1)' % ref_label, c['name'], 'PASS' if wd <= 0.2 and we <= 1.0 else 'FAIL',
                        'worst dry diff %.2f dB, worst echo diff %.2f dB' % (wd, we))

    # 2. a solid wall: at least 60 dB below clear, every band, the burst and the step (dry and both)
    for name, c in cases.items():
        if c['scene'] != 0:
            continue
        worst = max(max(rel(c, refs[name], s, 'dry', 'both'), rel(c, refs[name], s, 'both', 'both')) for s in SIGS)
        say('2 rock at most -60', name, 'PASS' if worst <= -60 else 'FAIL', 'loudest band %.1f dB' % worst)

    # 3. round a corner: the direction handed within 15 deg of the edge and at least 30 deg from the source
    #    (SKIP when the source and the edge are under 30 deg apart: the geometry cannot tell them apart)
    for name, c in cases.items():
        if c['name'].rsplit('_', 1)[0] not in ('lcorner', 'tjunc', 'corner', 'wide', 'doorside'):
            continue
        h, s, e = c['D']['az'], c['az_src'], c['az_edge']
        to_e, to_s, se = abs(wrap(h - e)), abs(wrap(h - s)), abs(wrap(s - e))
        why = 'handed %.1f, edge %.1f, source %.1f: %.1f from the edge, %.1f from the source' % (h, e, s, to_e, to_s)
        if se < 30:
            say('3 corner heard from the edge', name, 'SKIP', why + ' (source and edge %.1f apart)' % se)
        else:
            say('3 corner heard from the edge', name, 'PASS' if to_e <= 15 and to_s >= 30 else 'FAIL', why)

    # 4. the plank door: no louder than af2859c in any band (+0.5 dB); duller than open by 6 dB (high less low);
    #    [step 4] heard from the door (within 15 deg) and from below (elevation under 0)
    base = None   # af2859c's plank numbers in noise bands, per case (the rat to the side: held to the in-line door's)
    bp = os.path.join(HERE, 'results2-%s.json' % base_label)
    if os.path.exists(bp):
        B = json.load(open(bp))
        bc = {c['name']: c for c in B['cases']}
        ball = dict(bc); ball.update({c['name']: c for c in B['twins'].values()})
        base = {}
        for nm, c in bc.items():
            if c['scene'] in (1, 7):
                base[nm] = {b: rel(c, ball[B['refs'][nm]], b, 'dry', 'dry') for b in BANDS}
        if 'plank_2' in base:
            for nm, c in bc.items():
                if c['scene'] == 12:
                    base[nm] = base['plank_2']
    open_tilt = []
    for name, c in cases.items():
        if c['scene'] == 2:
            open_tilt.append(rel(c, refs[name], 'b12k', 'dry', 'dry') - rel(c, refs[name], 'b300', 'dry', 'dry'))
    ot = sum(open_tilt) / len(open_tilt) if open_tilt else 0.0
    for name, c in cases.items():
        if c['scene'] not in (1, 7, 12):
            continue
        r = refs[name]
        lv = {b: rel(c, r, b, 'dry', 'dry') for b in BANDS}
        ref_v, src = (base[name], 'af2859c noise bands, results2-%s' % base_label) if base and name in base else (AF2859C_PLANK, 'af2859c tones')
        over = [b for b in BANDS if lv[b] > ref_v[b] + 0.5]
        say('4 plank no louder than af2859c', name, 'FAIL' if over else 'PASS',
            'dry %s (%s %s; tones %s)' % (' / '.join('%.1f' % lv[b] for b in BANDS), src, ' / '.join('%.1f' % ref_v[b] for b in BANDS),
                                         ' / '.join('%.1f' % AF2859C_PLANK[b] for b in BANDS)))
        if lv['b300'] > -60:
            tilt = lv['b12k'] - lv['b300']
            say('4 plank duller than open by 6', name, 'PASS' if tilt <= ot - 6 else 'FAIL', 'high less low %.1f dB, open %.1f dB' % (tilt, ot))
        else:
            say('4 plank duller than open by 6', name, 'SKIP', 'silent (%.1f dB): no tilt to read' % lv['b300'])
        h, el = c['D']['az'], c['D']['el']
        to_d = abs(wrap(h - c['az_edge']))
        say('4 [step 4] heard from under the door', name, 'PASS' if to_d <= 15 and el < 0 else 'FAIL',
            'handed %.1f / el %.1f, the door %.1f (%.1f off), the source %.1f%s' % (h, el, c['az_edge'], to_d, c['az_src'],
            '; the elevation is the source\'s own (lifted 0.3 under the ear 0.64), not a slot' if el < 0 and not c['D']['raised'] else ''),
            counted=False)

    # 5. an open doorway straight through: 0 dB within 0.2, every band (dry against the clear dry)
    for name, c in cases.items():
        if c['scene'] != 2:
            continue
        worst = max(abs(rel(c, refs[name], s, 'dry', 'dry')) for s in SIGS)
        say('5 open door 0 dB within 0.2', name, 'PASS' if worst <= 0.2 else 'FAIL', 'worst band %.2f dB' % worst)

    # 6. the longer way (winding, two bends) quieter than the L-corner at the same legs, mid band, both-mix
    for name, c in cases.items():
        if not name.startswith('winding_'):
            continue
        lc = cases.get(name.replace('winding', 'lcorner'))
        if not lc:
            continue
        a, b = rel(c, refs[name], 'b2k5', 'both', 'both'), rel(lc, refs[lc['name']], 'b2k5', 'both', 'both')
        say('6 longer way quieter (mid)', name, 'PASS' if a < b else 'FAIL',
            'winding %.1f dB, L-corner %.1f dB%s' % (a, b, ' (winding past the way finder\'s 10 tiles: no way at all)' if not c['D']['raised'] and a < -60 else ''))

    # 7. Haas: in the first 50 ms the echo at most 10 dB above the dry, each band and the step (SKIP when both are
    #    under -60 dB against the reference: nothing to hear)
    for name, c in cases.items():
        r = refs[name]
        worst, wb = -999.0, ''
        for s in BANDS + ['step']:
            de, ee = level(c, s, 'dry', True), level(c, s, 'echo', True)
            rb = level(r, s, 'both', True)
            if de - rb < -60 and ee - rb < -60:
                continue
            if ee - de > worst:
                worst, wb = ee - de, s
        if wb:
            say('7 early echo at most dry +10', name, 'PASS' if worst <= 10 else 'FAIL', 'worst %s: echo %+.1f dB against the dry (0-50 ms)' % (wb, worst))
        else:
            say('7 early echo at most dry +10', name, 'SKIP', 'silent in every band')

    # 8. through rock, the first 50 ms of the mix (and the echo's own first strong part) never point at the source:
    #    lateral angle (ITD, GCC-PHAT 200-1500 Hz) not within 15 deg of the source's (SKIP when the source and the
    #    edge are within 15 deg laterally: ITD cannot tell them apart; or when the mix is silent)
    for name, c in cases.items():
        if not c.get('rock') or c['scene'] == 0:
            continue
        lt = c['lat']
        if rel(c, refs[name], 'burst', 'both', 'both') < -60:
            say('8 early direction not the source', name, 'SKIP', 'silent (no way round)')
            continue
        if abs(lt['src'] - lt['edge']) < 15:
            say('8 early direction not the source', name, 'SKIP', 'source lateral %.1f, edge %.1f: under 15 apart' % (lt['src'], lt['edge']))
            continue
        for part in ('mix50', 'echo_first'):
            v = lt.get(part)
            if v is None:
                say('8 early direction not the source', name + ' ' + part, 'SKIP', 'no estimate')
                continue
            say('8 early direction not the source', name + ' ' + part, 'FAIL' if abs(v - lt['src']) < 15 else 'PASS',
                'lateral %.1f, source %.1f, edge %.1f%s' % (v, lt['src'], lt['edge'],
                '; note: the source is straight behind (lateral 0), which is also where a diffuse or centred echo reads' if abs(lt['src']) < 5 else ''))

    # 10. (step 4, written before its code) the sweep behind a shut door, for each door: no cliff (two neighbouring
    #     positions, a quarter square apart, never more than 6 dB apart in any band, dry or both), and no position more
    #     than 1 dB louder than the rat in line in any band. Levels against the one clear twin, so they compare as heard
    SW, SR = J.get('sweep') or {}, J.get('sweep_ref')
    for door, cs in SW.items():
        if not SR:
            break
        cs = sorted(cs, key=lambda c: c['d'])
        lv = [{(w, b): rel(c, SR, b, w, 'both') for w in ('dry', 'both') for b in BANDS} for c in cs]
        worst, wat = 0.0, ''
        for i in range(len(cs) - 1):
            for k in lv[i]:
                dd = abs(lv[i + 1][k] - lv[i][k])
                if dd > worst:
                    worst, wat = dd, '%s %s between %g and %g (%.1f, %.1f)' % (k[0], k[1], cs[i]['d'], cs[i + 1]['d'], lv[i][k], lv[i + 1][k])
        # (2026-12-01, MCP's yes, before 4.D(a)'s variant was chosen) by band: 6 dB in every band could not be met by any
        # model, as a point source behind the jamb loses 5.1 / 9.7 / 13.5 dB (300 Hz / 2.5 kHz / 12 kHz) in the
        # quarter square past the shadow line by the knife edge's physics (knife_db; an eighth: 2.7 / 6.8 / 13.5).
        # The limit: the point source's own worst step at the sweep's spacing, + 1 dB, and 6 dB at least. The 6 dB
        # line is still printed, not counted
        say('10 sweep: no cliff (6 dB, until 2026-12-01)', 'sweep_' + door, 'SKIP', 'worst step %.1f dB: %s' % (worst, wat))
        ds = [c['d'] for c in cs]
        ph = [knife_db(d) for d in ds]
        for bi, b in enumerate(BANDS):
            pw = max([abs(ph[i + 1][bi] - ph[i][bi]) for i in range(len(ds) - 1)] or [0])
            lim = max(6.0, pw + 1.0)
            wb, wbat = 0.0, ''
            for i in range(len(cs) - 1):
                for w in ('dry', 'both'):
                    dd = abs(lv[i + 1][(w, b)] - lv[i][(w, b)])
                    if dd > wb:
                        wb, wbat = dd, '%s between %g and %g (%.1f, %.1f)' % (w, ds[i], ds[i + 1], lv[i][(w, b)], lv[i + 1][(w, b)])
            say('10 sweep: no cliff past physics (by band)', 'sweep_' + door + ' ' + b, 'PASS' if wb <= lim else 'FAIL',
                'worst step %.1f dB, limit %.1f (a point source %.1f, + 1, 6 at least): %s' % (wb, lim, pw, wbat))
        mid = [i for i, c in enumerate(cs) if abs(c['d']) < 1e-6]
        if not mid:
            say('10 sweep: none over in line +1', 'sweep_' + door, 'SKIP', 'no in-line position')
            continue
        m = lv[mid[0]]
        over, wo = -999.0, ''
        for i, c in enumerate(cs):
            for k in m:
                if lv[i][k] - m[k] > over:
                    over, wo = lv[i][k] - m[k], '%s %s at %g: %.1f against %.1f in line' % (k[0], k[1], c['d'], lv[i][k], m[k])
        say('10 sweep: none over in line +1', 'sweep_' + door, 'PASS' if over <= 1.0 else 'FAIL', 'loudest over in line %+.1f dB: %s' % (over, wo))

    # 11. (step 4, written before its code) heard from under the door: the direction handed within 15 deg (in 3D) of
    #     the door's slot (the scene's geometry: the slot's point nearest the straight line), its elevation under 0,
    #     and, where the source and the slot are 15 deg apart or more, nearer the slot than the source (not just the
    #     source being lower); its highs at least 6 dB under an open door's (the high band, and high less low); a
    #     plank door no louder than af2859c's (+0.5 dB, as rule 4) in any band. Cases: shut, plank, plankside and the
    #     sweep's positions; SKIP when silent (under -60 dB in every band)
    def unit(az, el):
        a, e = math.radians(az), math.radians(el)
        return (math.cos(e) * math.sin(a), math.sin(e), math.cos(e) * math.cos(a))

    def angle(a, b):
        u, v = unit(*a), unit(*b)
        return math.degrees(math.acos(max(-1.0, min(1.0, sum(x * y for x, y in zip(u, v))))))
    o_hi, o_tilt = [], []
    for name, c in cases.items():
        if c['scene'] == 2:
            o_hi.append(rel(c, refs[name], 'b12k', 'dry', 'dry'))
            o_tilt.append(rel(c, refs[name], 'b12k', 'dry', 'dry') - rel(c, refs[name], 'b300', 'dry', 'dry'))
    ohi = sum(o_hi) / len(o_hi) if o_hi else 0.0     # (no open door in this run: rule 5 holds it at 0 dB)
    otl = sum(o_tilt) / len(o_tilt) if o_tilt else 0.0
    door_cases = [(c, refs[n], 'planks') for n, c in cases.items() if c['scene'] in (1, 7, 12)]
    for door, cs in SW.items():
        door_cases += [(c, SR, door) for c in cs] if SR else []
    for c, r, door in door_cases:
        name = c['name']
        lv = {b: rel(c, r, b, 'dry', 'dry') for b in BANDS}
        if max(lv.values()) < -60:
            say('11 under the door: direction', name, 'SKIP', 'silent (%.1f dB at most)' % max(lv.values()))
            continue
        S, D = c.get('slot'), c['D']
        if not S:
            say('11 under the door: direction', name, 'SKIP', 'no slot line (an older run)')
        elif c['scene'] == 14 and D['raised'] == 1:
            # (the loop, added with the review of step 4: where the open way round is the louder in the middle band
            # the sound is meant to come from it, not the slot; that place is rule 3's kind, not this rule's)
            say('11 under the door: direction', name, 'SKIP', 'heard along the way round (the louder there): handed %.1f / el %.1f' % (D['az'], D['el']))
        else:
            h, s, src = (D['az'], D['el']), (S['az'], S['el']), (c['az_src'], c['el_src'])
            to_slot, to_src, apart = angle(h, s), angle(h, src), angle(src, s)
            ok = to_slot <= 15 and D['el'] < 0 and (apart < 15 or to_slot < to_src)
            say('11 under the door: direction', name, 'PASS' if ok else 'FAIL',
                'handed %.1f / el %.1f: %.1f deg from the slot (%.1f / %.1f), %.1f from the source (%.1f / %.1f)%s' % (
                    h[0], h[1], to_slot, s[0], s[1], to_src, src[0], src[1], '; source and slot %.1f apart' % apart if apart < 15 else ''))
        tilt = lv['b12k'] - lv['b300']
        ok = lv['b12k'] <= ohi - 6 and tilt <= otl - 6
        say('11 under the door: highs 6 under open', name, 'PASS' if ok else 'FAIL',
            'high %.1f (open %.1f), high less low %.1f (open %.1f)' % (lv['b12k'], ohi, tilt, otl))
        if 'planks' in door and c['scene'] in (13, 14):   # (14: the sweep with a long way round, the review of step 4)
            bv = base.get('plank_2') if base else None
            ref_v = bv or AF2859C_PLANK
            over = [b for b in BANDS if lv[b] > ref_v[b] + 0.5]
            say('11 under the door: no louder than af2859c', name, 'FAIL' if over else 'PASS',
                'dry %s (af2859c plank_2 %s)' % (' / '.join('%.1f' % lv[b] for b in BANDS), ' / '.join('%.1f' % ref_v[b] for b in BANDS)))

    # 9. CPU: the worst 100 ms tick of uwaudio.c's way-round work at most 1 ms, taut cache misses included
    for n, v in J.get('cpu', {}).items():
        if v:
            say('9 CPU worst tick at most 1 ms', '%s sources' % n, 'PASS' if v['worst_ms'] <= 1.0 else 'FAIL',
                'worst %.3f ms, mean %.3f ms, %d taut misses (%d in the worst tick)' % (v['worst_ms'], v['mean_ms'], v['misses'], v['worst_misses']))

    # 12. (step 4.D(b), written before its suite run) the reach's edge (measure2.c reach_test): with the row on the rat
    #     walking out past the reach and back is gone once and back once, never while it paces across the edge
    #     (hysteresis: no flicker), and no two 10 ms frames while it is heard more than 2 dB apart (the fade's last cut
    #     from 40 dB under its start apart). The row Off is printed beside it, as before (not counted)
    R = J.get('reach') or {}
    if R.get('on'):
        v = R['on']
        ok = v['gone'] == 1 and v['back'] == 1 and v['gone_pacing'] == 0 and v['back_pacing'] == 0 and v['worst_step_db'] <= 2.0
        say('12 reach edge: no flicker, a fade', 'reach on', 'PASS' if ok else 'FAIL',
            'gone %d, back %d (while pacing %d / %d), worst frame step %.2f dB' % (v['gone'], v['back'], v['gone_pacing'], v['back_pacing'], v['worst_step_db']))
    if R.get('off'):
        v = R['off']
        say('12 reach edge: no flicker, a fade', 'reach off (as before)', 'SKIP',
            'gone %d, back %d (while pacing %d / %d), worst frame step %.2f dB' % (v['gone'], v['back'], v['gone_pacing'], v['back_pacing'], v['worst_step_db']))

    # 13. (step 5, "Sound takes its time", written before its code) a sound along a longer way arrives later by the way's
    #     extra length / 343 m/s, relative to the straight line (one voice: no lag behind the picture otherwise).
    #     (a) handed: in the scenes round upright edges (lcorner, wide: one; doorside: three, since 2026-12-01) the delay
    #         handed is that way's extra by the scene's own geometry (the source to the edge to the listener, unfolded about the upright edge,
    #         against the straight line; tiles of 2.4 m) within 0.5 ms; elsewhere printed (SKIP).
    #     (b) heard: with --ref the run with the row Off, each case whose delay is 1 ms or more has its burst's dry onset
    #         later by the delay handed, within 0.5 ms.
    #     (c) the glide (measure2.c glide_test): a steady 1 kHz tone whose delay jumps 0 -> 20 ms -> 5 ms: its pitch
    #         never off by more than 1.2 % (20 cents), no click (the largest second difference of the samples at most 1.5
    #         times the steady tone's), and the delay reaches its target (within 0.1 ms) in at most 3 s.
    REF = None
    if ref_label:
        R13 = json.load(open(os.path.join(HERE, 'results2-%s.json' % ref_label)))
        REF = {c['name']: c for c in R13['cases']}
    for c in cases.values():
        dl = c.get('delay')
        if not dl:
            continue
        name = c['name']
        # (2026-12-01, MCP's decision (a), written before the rerun) doorside's way bends three times, not once: round
        # the wall's corner on the source's side (16, 15), under the open door's frame at its plane (16.5, 14.75: the
        # frame's opening z 14.25-14.75) and round the corner on the listener's side (17, 15); the single-edge reference
        # (7.63 ms at 1.5) left out the first two. Its reference is now that three-bend way (unfolded about the upright
        # edges as the others); the tolerance stays 0.5 ms
        if c['scene'] in (5, 10, 11) and not c['twin']:
            s, e, l = c['src'], c['edge'], c['lis']
            if c['scene'] == 11:
                pts = [(s[0], s[2]), (16.0, 15.0), (16.5, 14.75), (17.0, 15.0), (l[0], l[2])]
                plan_len = sum(math.hypot(pts[i + 1][0] - pts[i][0], pts[i + 1][1] - pts[i][1]) for i in range(len(pts) - 1))
                way = math.hypot(plan_len, s[1] - l[1])
            else:
                a = math.hypot(s[0] - e[0], s[2] - e[2]); b = math.hypot(e[0] - l[0], e[2] - l[2])
                way = math.hypot(a + b, s[1] - l[1])
            want = (way - c['straight']) * 2.4 / 343.0 * 1000.0
            say('13 delay handed = the way\'s extra / 343', name, 'PASS' if abs(dl['ms'] - want) <= 0.5 else 'FAIL',
                'handed %.2f ms (extra %.2f m), the edge way by the geometry %.2f ms' % (dl['ms'], dl['extra_m'], want))
        elif dl['ms'] > 0:
            say('13 delay handed = the way\'s extra / 343', name, 'SKIP', 'handed %.2f ms (extra %.2f m), no single-edge geometry to hold it to' % (dl['ms'], dl['extra_m']))
        if REF and dl['ms'] >= 1.0:
            rc = REF.get(name)
            try:
                on_ms, off_ms = c['E']['burst']['dry']['onset'], rc['E']['burst']['dry']['onset']
            except (KeyError, TypeError):
                say('13 delay heard in the onset', name, 'SKIP', 'no burst onset in both runs')
                continue
            if on_ms < 0 or off_ms < 0:
                say('13 delay heard in the onset', name, 'SKIP', 'no onset found (silent)')
                continue
            dd = on_ms - off_ms
            say('13 delay heard in the onset', name, 'PASS' if abs(dd - dl['ms']) <= 0.5 else 'FAIL',
                'onset later by %.2f ms, handed %.2f ms' % (dd, dl['ms']))
    # (2026-12-01, MCP) rule 13 (c) for the echo path is read on its FEED (uwsteam.c UWPORT_ECHO_FEED_RAW, the checks
    # only): on the echo OUTPUT the control (the new row Off, a constant feed) read 72 % "pitch error" by zero crossings,
    # and by lock-in phase the output's phase jumps where the moving pitch passes the room's notches (the room's own
    # phase response, which any real room gives a moving pitch); so the output cannot prove the feed. The feed, a clean
    # tone, is read as the dry's is.
    G = J.get('glide') or {}
    if G:
        ok = G['f_dev_pct'] <= 1.2 and G['click_ratio'] <= 1.5 and abs(G['end_ms'] - G['target_ms']) <= 0.1 and G['settle_s'] <= 3.0
        say('13 the delay glides: no pitch jump, no click', 'glide', 'PASS' if ok else 'FAIL',
            'pitch off at most %.2f %%, click ratio %.2f, delay %.2f ms of %.2f, settled in %.2f s' % (G['f_dev_pct'], G['click_ratio'], G['end_ms'], G['target_ms'], G['settle_s']))
        GE = G.get('echo')   # (2026-12-01, Echoes wait for the sound: the echo path, the same rule)
        if GE:
            ok = GE['f_dev_pct'] <= 1.2 and GE['click_ratio'] <= 1.5 and abs(GE['end_ms'] - GE['target_ms']) <= 0.1 and GE['settle_s'] <= 3.0
            say('13 the delay glides: no pitch jump, no click', 'glide echo', 'PASS' if ok else 'FAIL',
                'pitch off at most %.2f %%, click ratio %.2f, delay %.2f ms of %.2f, settled in %.2f s' % (GE['f_dev_pct'], GE['click_ratio'], GE['end_ms'], GE['target_ms'], GE['settle_s']))

    # ---- rules 14-16 (2026-12-01, step 1 of PLAN-steam-pathing.md; numbers from EVAL-PLAN-steam-pathing change 7, written
    #      BEFORE any game code of that plan). The cases: a sound our way round raised (D raised 1), heard (burst both
    #      above -60 dB against the clear twin).
    raised_cases = [(n, c) for n, c in cases.items() if c.get('D', {}).get('raised') == 1 and rel(c, refs[n], 'burst', 'both', 'both') > -60]
    # 14. outside the head, from the corner: the early mix's IACC (first 50 ms, +-1 ms) at most the plain-sight twin's
    #     + 0.05; and its lateral angle (ITD, "mix50") within 20 deg of the corner's edge's (front and back look the same
    #     to it: lateral only). (2026-12-01, MCP, written before the rerun) The twin counted is a clear source on the
    #     EDGE's bearing at the same distance (measure2.c MEASURE2_EDGE_TWIN): a sound round a corner should seem to come
    #     from the edge, and a sound nearer the middle has a higher IACC by its angle alone (the source-angle twin, at
    #     about 45 deg against the edge's 6-13, made the baseline fail partly by angle). The source-angle twin's figure
    #     is printed beside it, not counted.
    ET = J.get('etwins') or {}
    for name, c in raised_cases:
        st, tw = c.get('stereo', {}), refs[name].get('stereo', {})
        a, b = st.get('mix50_iacc'), tw.get('mix50_iacc')
        et = (ET.get(name) or {}).get('stereo', {})
        e = et.get('mix50_iacc')
        if a is None or e is None:
            say('14 outside the head (IACC <= edge twin + 0.05)', name, 'SKIP', 'no IACC (no WAVs of the burst, or no edge twin)')
        else:
            say('14 outside the head (IACC <= edge twin + 0.05)', name, 'PASS' if a <= e + 0.05 else 'FAIL',
                'IACC %.3f, the plain-sight twin on the edge\'s bearing %.3f' % (a, e))
        if a is not None and b is not None:
            say('14 (printed) IACC against the source-angle twin', name, 'SKIP', 'IACC %.3f, the source-angle twin %.3f' % (a, b))
        lt = c.get('lat', {})
        if lt.get('mix50') is None:
            say('14 from the corner (lateral within 20 deg)', name, 'SKIP', 'no lateral estimate')
        else:
            say('14 from the corner (lateral within 20 deg)', name, 'PASS' if abs(lt['mix50'] - lt['edge']) <= 20 else 'FAIL',
                'lateral %.1f, the edge %.1f, the source %.1f' % (lt['mix50'], lt['edge'], lt['src']))
    # 15. no echo boost round a corner: per band the early echo-dry at most the same scene with Corner echoes alone Off
    #     (--echoref) + 1 dB; the early echo-dry at most -6 dB; and the dry starts no later than the echo
    E15 = None
    if echo_label:
        J15 = json.load(open(os.path.join(HERE, 'results2-%s.json' % echo_label)))
        E15 = {c['name']: c for c in J15['cases']}
    for name, c in raised_cases:
        for b in BANDS:
            ed = level_db_e(c, b, 'echo', True), level_db_e(c, b, 'dry', True)
            if None in ed:
                continue
            v = ed[0] - ed[1]
            if E15 and name in E15:
                r15 = level_db_e(E15[name], b, 'echo', True), level_db_e(E15[name], b, 'dry', True)
                if None not in r15:
                    say('15 no corner echo boost (<= Corner echoes Off + 1)', name + ' ' + b, 'PASS' if v <= (r15[0] - r15[1]) + 1.0 else 'FAIL',
                        'early echo-dry %.1f dB, with Corner echoes Off %.1f dB' % (v, r15[0] - r15[1]))
            say('15 early echo-dry at most -6 dB', name + ' ' + b, 'PASS' if v <= -6.0 else 'FAIL', 'early echo-dry %.1f dB' % v)
        st = c.get('stereo', {})
        if st.get('dry_onset_ms') is not None and st.get('echo_onset_ms') is not None:
            say('15 the dry first', name, 'PASS' if st['dry_onset_ms'] <= st['echo_onset_ms'] else 'FAIL',
                'dry starts %.2f ms, echo %.2f ms' % (st['dry_onset_ms'], st['echo_onset_ms']))
    # 16. the level by one named formula: Maekawa 10 log10(3 + 40 delta / lambda) (ISO 9613-2 with C2 = 40; delta the
    #     way's extra metres; the bands' middles), no 5 dB floor, spread over the longer way once (20 log10(straight /
    #     way)): the dry against the clear twin within +-3 dB per band, and never above the clear twin (+0.5).
    #     (a) the absolute level at the ear, counted: the game's distance fall at the straight distance (Real: d^-0.75 from
    #     a tile, uwnear_fall, before its far fade) plus that, at most 1/r physics along the WAY (from a tile) plus the
    #     edge loss, + 1 dB. (b) printed: the original's own level at the straight distance (velocity x (48 - 8 d) / 40,
    #     the Roland's cube). The way: the edge path's length (uwac_paths, P type 2), else the straight + Y's extra.
    LAM = {'b300': 343 / 300, 'b2k5': 343 / 2500, 'b12k': 343 / 12000}
    # (2026-12-01, MCP, written before the rerun) 16 against the clear twin on the EDGE's bearing: against the
    # source-angle twin a fixed tilt (lows -2.6..-3.7, highs +1.6..+4.6 dB) was the HRTF's own direction difference
    # (band16.py: against the edge twin it shrinks to -1.3..+0.5); the source twin's figure printed. 16a's distance fall
    # by the run's curve: MEASURE2_HEAR_CURVE 2 Physics (1/r), else Real (d^-0.75), the harness's model of the game's.
    hc = (J.get('env') or {}).get('MEASURE2_HEAR_CURVE', '1')
    for name, c in raised_cases:
        straight = c['straight']
        way = None
        for p in c.get('paths', []):
            if p['type'] == 2: way = p['length']; break
        if way is None and c.get('delay'):
            way = straight + c['delay']['extra_m'] / 2.4
        if way is None or way <= straight:
            say('16 level by Maekawa (C2 40) +-3 dB', name, 'SKIP', 'no way length')
            continue
        delta = (way - straight) * 2.4
        etw = (J.get('etwins') or {}).get(name)
        for b in BANDS:
            got_src = rel(c, refs[name], b, 'dry', 'dry')
            got = rel(c, etw, b, 'dry', 'dry') if etw else None
            if got is None:
                say('16 level by Maekawa (C2 40) +-3 dB', name + ' ' + b, 'SKIP', 'no edge twin (source twin %s)' % ('%.1f' % got_src if got_src is not None else '-'))
                continue
            loss = 10 * math.log10(3 + 40 * delta / LAM[b])
            want = -loss + 20 * math.log10(straight / way)
            say('16 level by Maekawa (C2 40) +-3 dB', name + ' ' + b, 'PASS' if abs(got - want) <= 3.0 and got <= 0.5 else 'FAIL',
                'dry %.1f dB against the edge twin (the source twin %.1f), the formula %.1f dB (way %.2f, straight %.2f tiles)' % (got, got_src, want, way, straight))
            real = 20 * math.log10(straight ** (-1.0 if hc == '2' else -0.75)) if straight > 1 else 0.0
            phys = -20 * math.log10(way) - loss if way > 1 else -loss
            say('16a at the ear no louder than 1/r along the way + 1', name + ' ' + b, 'PASS' if real + got <= phys + 1.0 else 'FAIL',
                'game %.1f dB re a tile (Real fall %.1f + %.1f), physics %.1f' % (real + got, real, got, phys))
            f = max(0.0, (48 - 8 * straight) / 40) if straight > 1 else 1.0
            orig = 60 * math.log10(f) if f > 1e-6 else -120.0
            say('16b the original at that distance (printed)', name + ' ' + b, 'SKIP', 'original %.1f dB re a tile (no walls), the game %.1f' % (orig, real + got))

    n = {k: sum(1 for r in results if r['verdict'] == k and r['counted']) for k in ('PASS', 'FAIL', 'SKIP')}
    print('\n%d PASS, %d FAIL, %d SKIP (counted); %d not counted (later steps)' % (n['PASS'], n['FAIL'], n['SKIP'], sum(1 for r in results if not r['counted'])))
    json.dump(results, open(os.path.join(HERE, 'rules2-%s.json' % label), 'w'), indent=1)
    sys.exit(1 if counted_fail else 0)


if __name__ == '__main__':
    main()

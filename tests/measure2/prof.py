"""Rule 9's profile: the CPU scene at 16 sources (corner, and by a door) with MEASURE2_PROF=1, hidden; the worst
ticks' split between uwac_round_from and uwac_door_hear. python -I prof.py"""
import os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__))
EXE = os.path.join(HERE, 'measure2.exe')
NOWIN = 0x08000000
for door in (0, 1):
    env = dict(os.environ, UWPORT_OFFSCREEN='1', UWPORT_FX_SIMTHREADS='2', MEASURE2_PROF='1', MEASURE2_OUT=os.path.join(HERE, 'out2', 'prof'))
    if door: env['MEASURE2_CPU_DOOR'] = '1'
    p = subprocess.run([EXE, HERE, 'cpu', '16'], cwd=HERE, env=env, capture_output=True, text=True, creationflags=NOWIN, timeout=600)
    ticks = {}
    for line in p.stdout.splitlines():
        t = line.split()
        if t and t[0] == 'T': ticks[int(t[1])] = [float(t[3]), float(t[5])]
    for line in p.stderr.splitlines():
        t = line.split()
        if t and t[0] == 'PROF' and int(t[1]) in ticks: ticks[int(t[1])] += [float(t[3]), float(t[5]), float(t[7]), float(t[9])]
    rows = sorted(ticks.items(), key=lambda kv: -kv[1][0])
    n = len(rows)
    tot = [sum(v[i] for _, v in rows) / n for i in range(6)] if n else [0] * 6
    print('== %s: %d ticks, mean tick %.3f, round_from %.3f, door_hear %.3f; alone: path (33 rays) %.3f, path_round %.3f ms' % ('by a door' if door else 'corner', n, tot[0], tot[2], tot[3], tot[4], tot[5]))
    for k, v in rows[:6]:
        print('  tick %3d: %.3f ms (round_from %.3f, door_hear %.3f, rest %.3f)' % (k, v[0], v[2], v[3], v[0] - v[2] - v[3]))

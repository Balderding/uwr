r"""make_steps.py: the recorded footsteps (the user, 2026-11-28: "recorded footsteps per floor from free packs, several
takes, no repeat twice, pitch jitter") made from the downloaded packs into sounds\steps\<preset>\NN.wav, mono 16-bit
44.1 kHz, the form the game's Steam Audio voices take (uwaudio.c rec_load).

Each take: decoded by ffmpeg, cut to the step (from 4 ms before it first rises over -40 dB of its peak to where it
falls under -50 dB for good, at most 0.6 s), 3 ms fade in and 20 ms out; a set's takes brought to the same loudness
(the loudest 30 ms) at -9 dBFS. The game then matches that loudness to the original step's (uwaudio.c rec_gain).

Usage: python -I tools/make_steps.py PACKS_DIR   (PACKS_DIR: work\steps\packs, each pack extracted in its x\ folder;
nothing of the packs is run, they are read as sound only). Writes sounds\steps\ (refuses when it exists) and lists
the sources in sounds\steps\SOURCES.txt.
"""
import os, sys, struct, subprocess, array, math
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uwr_paths import setting   # (tools\uwr_paths.py)
FFMPEG = setting('FFMPEG', 'ffmpeg')
RATE = 44100
# preset: (pack folder relative to PACKS_DIR, file names)
SETS = {
    'stone':  ('oga-congusbongus/x/footsteps/boots', [f'{i}.ogg' for i in range(9)]),
    'rock':   ('oga-congusbongus/x/footsteps/gravel', [f'{i}.ogg' for i in range(10)]),
    'marble': ('oga-congusbongus/x/footsteps/tile', [f'{i}.ogg' for i in range(9)]),
    'dirt':   ('oga-congusbongus/x/footsteps/grass', [f'{i}.ogg' for i in range(9)]),
    'water':  ('oga-congusbongus/x/footsteps/water', [f'{i}.ogg' for i in range(5)]),
    'carpet': ('kenney/x/Audio', [f'footstep_carpet_00{i}.ogg' for i in range(5)]),
    'wood':   ('oga-congusbongus/x/footsteps/wood', [f'{i}.ogg' for i in range(9)]),
    'metal':  ('oga-congusbongus/x/footsteps/metal', [f'{i}.ogg' for i in range(8)]),
}

# (2026-11-29) more sets per floor, for the Esc menu's rows by floor (Stone steps, Dirt steps, ...): each in
# sounds\steps\<preset>\<set>\NN.wav beside the first set (the preset folder's own NN.wav). --extra writes the sets
# that are not there yet, and nothing else.
EXTRA = {
    ('stone', 'kenney'):    ('kenney/x/Audio', [f'footstep_concrete_00{i}.ogg' for i in range(5)]),
    ('stone', 'fantozzi'):  ('oga-fantozzis-footsteps-grasssand-stone/x/Fantozzi-footsteps/flac', [f'Fantozzi-Stone{f}{i}.flac' for i in (1, 2, 3) for f in 'LR']),
    ('rock', 'corsica'):    ('oga-42-snow-and-gravel-footsteps/x/Corsica_S-Walking_in_Snow', ['Corsica_S-Walking_on_snow_covered_gravel_%02d.flac' % i for i in range(1, 17)]),
    ('marble', 'fantozzi'): ('oga-fantozzis-footsteps-grasssand-stone/x/Fantozzi-footsteps/flac', [f'Fantozzi-Stone{f}{i}.flac' for i in (1, 2, 3) for f in 'LR']),
    ('dirt', 'kenney'):     ('kenney/x/Audio', [f'footstep_grass_00{i}.ogg' for i in range(5)]),
    ('dirt', 'fantozzi'):   ('oga-fantozzis-footsteps-grasssand-stone/x/Fantozzi-footsteps/flac', [f'Fantozzi-Sand{f}{i}.flac' for i in (1, 2, 3) for f in 'LR']),
    ('carpet', 'kenney-grass'): ('kenney/x/Audio', [f'footstep_grass_00{i}.ogg' for i in range(5)]),   # (the user: straw on a dirt floor sounds like grass)
    ('carpet', 'kenney-snow'): ('kenney/x/Audio', [f'footstep_snow_00{i}.ogg' for i in range(5)]),
}

def decode(path):
    r = subprocess.run([FFMPEG, '-v', 'error', '-nostdin', '-i', path, '-ac', '1', '-ar', str(RATE), '-f', 's16le', '-'],
                       capture_output=True)
    if r.returncode: sys.exit('ffmpeg could not read %s: %s' % (path, r.stderr.decode(errors='replace')))
    a = array.array('h'); a.frombytes(r.stdout)
    return [x / 32768.0 for x in a]

def loud(x, win=int(0.03 * RATE)):
    best, acc = 0.0, 0.0
    sq = [v * v for v in x]
    for i, v in enumerate(sq):
        acc += v
        if i >= win: acc -= sq[i - win]
        best = max(best, acc)
    return math.sqrt(best / win)

def cut(x):
    peak = max(abs(v) for v in x) or 1.0
    on = next(i for i, v in enumerate(x) if abs(v) > peak * 0.01)            # -40 dB
    off = max(i for i, v in enumerate(x) if abs(v) > peak * 0.00316) + 1     # -50 dB
    a = max(0, on - int(0.004 * RATE))
    b = min(len(x), off, a + int(0.6 * RATE))
    y = x[a:b]
    fi, fo = int(0.003 * RATE), min(int(0.02 * RATE), len(y) // 2)
    for i in range(fi): y[i] *= i / fi
    for i in range(fo): y[len(y) - 1 - i] *= i / fo
    return y

def write(path, y):
    d = array.array('h', (max(-32767, min(32767, int(round(v * 32767)))) for v in y)).tobytes()
    with open(path, 'wb') as f:
        f.write(b'RIFF' + struct.pack('<I', 36 + len(d)) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 1, 1, RATE, RATE * 2, 2, 16))
        f.write(b'data' + struct.pack('<I', len(d)) + d)

def main():
    packs = sys.argv[1]
    out = os.path.join(ROOT, 'sounds', 'steps')
    extra = '--extra' in sys.argv
    if os.path.exists(out) and not extra: sys.exit('refused: %s exists' % out)
    lines = []
    todo = ({(p, None): v for p, v in SETS.items()} if not extra else
            {k: v for k, v in EXTRA.items() if not os.path.exists(os.path.join(out, *k))})
    for (preset, setname), (folder, names) in todo.items():
        takes = [cut(decode(os.path.join(packs, folder, n))) for n in names]
        sub = (preset,) + ((setname,) if setname else ())
        os.makedirs(os.path.join(out, *sub))
        for k, (n, y) in enumerate(zip(names, takes), 1):
            g = 10 ** (-9 / 20) / (loud(y) or 1.0)
            pk = max(abs(v) for v in y) * g
            if pk > 0.98: g *= 0.98 / pk
            y = [v * g for v in y]
            write(os.path.join(out, *sub, '%02d.wav' % k), y)
            lines.append('%s\\%02d.wav  %.3f s  from %s/%s' % ('\\'.join(sub), k, len(y) / RATE, folder.replace('/x/', '/'), n))
        print('/'.join(sub), len(takes), 'takes', ', '.join('%.2f' % (len(t) / RATE) for t in takes))
    src = os.path.join(out, 'SOURCES.txt')
    old = open(src, encoding='utf-8').read() if extra and os.path.exists(src) else ''
    open(src, 'w', encoding='utf-8', newline='\r\n').write(old + '\n'.join(lines) + '\n')

if __name__ == '__main__':
    main()

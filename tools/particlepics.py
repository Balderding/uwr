"""particlepics.py: the particles' pictures from Kenney's Particle Pack (CC0) into src/particle_pics.h, built into the program.

    python tools/particlepics.py PACK/PNG

Eight cells of 128 x 128, one byte a pixel: 0-6 smoke, 7 a spark. Each smoke cell is as dense on average as the plain soft dot,
so smoke keeps its thickness whichever is drawn."""
import os, sys
from PIL import Image
N = 128
NAMES = ['smoke_01', 'smoke_02', 'smoke_04', 'smoke_05', 'smoke_06', 'smoke_09', 'smoke_10', 'star_08']
disc = [[max(0.0, 1 - (((x + .5) / N * 2 - 1) ** 2 + ((y + .5) / N * 2 - 1) ** 2)) for x in range(N)] for y in range(N)]
goal = sum(d * d for r in disc for d in r)
W = N * 4
out = bytearray(W * N * 2)
for i, n in enumerate(NAMES):
    im = Image.open(os.path.join(sys.argv[1], n + '.png')).convert('RGBA')
    im = Image.alpha_composite(Image.new('RGBA', im.size, (0, 0, 0, 255)), im).convert('L')
    im = im.crop(im.point(lambda v: 255 if v > 6 else 0).getbbox()).resize((N, N), Image.LANCZOS)
    px = list(im.tobytes())
    v = [px[y * N + x] / 255 * min(1, disc[y][x] * 3) for y in range(N) for x in range(N)]   # (nothing at the round edge)
    k = 1
    if n.startswith('smoke'):
        for _ in range(30): k *= goal / max(1e-6, sum(min(1, a * k) for a in v))
    for y in range(N):
        for x in range(N): out[((i // 4) * N + y) * W + (i % 4) * N + x] = round(255 * min(1, v[y * N + x] * k))
    print(n, 'x%.2f' % k)
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
with open(os.path.join(root, 'src', 'particle_pics.h'), 'w', newline='\n') as f:
    f.write("/* made by tools/particlepics.py from Kenney's Particle Pack (www.kenney.nl, CC0): 4 x 2 pictures of %d x %d, a byte a pixel */\n" % (N, N))
    f.write('#define PARTICLE_PICS_W %d\n#define PARTICLE_PICS_H %d\nstatic const unsigned char PARTICLE_PICS[%d] = {\n' % (W, N * 2, len(out)))
    for i in range(0, len(out), 32): f.write(','.join(str(b) for b in out[i:i + 32]) + ',\n')
    f.write('};\n')
Image.frombytes('L', (W, N * 2), bytes(out)).save(os.path.join(root, 'work', 'newart-sheet', 'particles.png'))

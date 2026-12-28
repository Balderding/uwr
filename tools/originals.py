"""originals.py: finds files and pictures of the original game in what is about to go on GitHub. Nothing is ever changed or removed here.

    python tools/originals.py PATH ...          folders, files and zips (zips inside zips too)
    python tools/originals.py --git REPO REV    every file of one commit
    python tools/originals.py --history REPO       every file there ever was
    python tools/originals.py --push REPO       the pre-push hook: reads git's lines from stdin, looks at every file the push would add
    python tools/originals.py --hook REPO       puts that hook in REPO
    python tools/originals.py --selftest        plants originals in many disguises and sees that each is found

Exit 0: clean; 1: originals found; 2: the check could not be made (no original game to compare with), which stops a push as well.
It compares with the player's own copy of the game (UWR_GAME: CRIT, CUTS, DATA, SOUND, UW.EXE) and what was extracted from it (data/). Found are:
  - a file with an original's name, or the very bytes of an original or of an extracted file;
  - pieces of an original inside another file, also written out as numbers in source code;
  - an original picture, or a part of one, in its own size or enlarged 2 to 8 times, alone or on a sheet;
  - a picture that is an original made larger or smaller smoothly, and a part of an original screen made so;
  - long pieces of the game's own text, several in one file.
Pictures drawn anew after an original pass: they are ours. A picture of the game being played passes too. tools/originals_allow.txt holds files
looked at and found good (md5 and reason).
"""
import hashlib, io, os, re, shutil, subprocess, sys, zipfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uwr_paths import ROOT, setting
import numpy as np
from PIL import Image

GAME = setting('UWR_GAME', os.path.join(ROOT, 'dist', 'uwr'))
DATA = setting('UWR_DATA', os.path.join(ROOT, 'data'))
ALLOW = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'originals_allow.txt')
FOLDERS = ('CRIT', 'CUTS', 'DATA', 'SOUND')
EXTRACTED = ('character', 'conversations', 'levels', 'magic', 'music', 'objects', 'sound', 'sprites', 'strings', 'textures/walls', 'textures/floors', 'ui')
PICTURES = ('sprites', 'textures/walls', 'textures/floors', 'ui')
IMAGE = ('.png', '.jpg', '.jpeg', '.gif', '.bmp', '.tga', '.webp', '.ppm', '.pcx')
CODE = ('.c', '.h', '.cpp', '.hpp', '.inc', '.py', '.txt', '.hlsl', '.hlsli', '.js', '.json')
BLOCK, TILE = 32, 8          # bytes of a file piece; pixels of a picture piece
PIECES, TILES = 3, 3         # so many different ones make a find
PROGRAM = 1000               # in a program: ours is made from the original's rules and shares small tables with it (about 280), a whole file has more
TEXT = 20                    # long pieces of the game's text in one file (our notes quote a few messages: up to 11)
CLOSE = 0.33                 # a whole picture brought back to the original's size and this near to it (0: the same; new drawings: 0.5 and more)
SCREEN = 0.93                # the likeness (-1..1) of a part of a screen
U = np.uint64
Image.MAX_IMAGE_PIXELS = None


def md5(b): return hashlib.md5(b).hexdigest()
def odd(n, seed): return np.random.default_rng(seed).integers(1, 2**63, n, dtype=np.uint64) | U(1)
KB, KX, KY = odd(BLOCK // 8, 1), odd(TILE, 2), odd(TILE, 3)


def words(b):
    """the 8 bytes at every place of b as one number"""
    a = np.frombuffer(b, np.uint8)
    if len(a) < 8: return np.zeros(0, U)
    w = np.zeros(len(a) - 7, U)
    for i in range(8): w |= a[i:len(a) - 7 + i].astype(U) << U(8 * i)
    return w


def pieces(b, step=1, known=False):
    """a number for the BLOCK bytes at every step-th place, dull ones (few different bytes, or a plain run) left out"""
    w = words(b)
    n = len(w) - (BLOCK - 8)
    if n <= 0: return np.zeros(0, U)
    at = np.arange(0, n, step)
    parts = [w[at + 8 * i] for i in range(BLOCK // 8)]
    h = np.zeros(len(at), U)
    for k, p in zip(KB, parts): h = (h ^ (h >> U(29))) * U(0x9E3779B97F4A7C15) + p * k
    if not known: return h      # (what is looked up needs no sieve: the dull ones are not among the originals)
    a = np.frombuffer(b, np.uint8)
    d = np.concatenate(([0], np.cumsum(a[1:] != a[:-1])))
    step1 = np.concatenate(([0, 0], np.cumsum(np.diff(a.astype(np.int16), n=2) != 0)))
    e = a.astype(np.int16); two = np.cumsum(np.concatenate(([0] * 5, (e[4:] - 2 * e[2:-2] + e[:-4]) != 0)))      # (two[k]: up to byte k - 1; counting in twos of bytes gives 0)
    good = (d[at + BLOCK - 1] - d[at] >= BLOCK // 2) & (step1[at + BLOCK - 1] - step1[at + 1] >= BLOCK // 2) & (two[at + BLOCK] - two[at + 4] >= BLOCK // 4)
    if good.any():   # (at least 10 different values: text rulers, small tables and repeating patterns go)
        g = np.nonzero(good)[0]
        for c in range(0, len(g), 200000):
            q = g[c:c + 200000]
            v = np.sort(a[at[q][:, None] + np.arange(BLOCK)], axis=1)
            good[q] = (np.diff(v, axis=1) != 0).sum(1) >= 10
    return h[good]


def tiles(rgba, step=1):
    """a number for the TILE x TILE pixels at every place, those with a clear pixel or fewer than 7 colour changes each way left out"""
    h, w = rgba.shape[:2]
    if h < TILE or w < TILE: return np.zeros(0, U)
    p = rgba[..., 0].astype(U) >> U(2) << U(12) | rgba[..., 1].astype(U) >> U(2) << U(6) | rgba[..., 2].astype(U) >> U(2)
    mix = (p + U(1)) * U(0xBF58476D1CE4E5B9); mix ^= mix >> U(31)
    r = np.zeros((h, w - TILE + 1), U)
    for i in range(TILE): r += mix[:, i:w - TILE + 1 + i] * KX[i]
    r ^= r >> U(30)
    t = np.zeros((h - TILE + 1, w - TILE + 1), U)
    for i in range(TILE): t += r[i:h - TILE + 1 + i] * KY[i]

    def total(m, hh, ww):
        s = np.pad(np.cumsum(np.cumsum(m.astype(np.int32), 0), 1), ((1, 0), (1, 0)))
        return s[hh:, ww:] - s[:-hh, ww:] - s[hh:, :-ww] + s[:-hh, :-ww]
    clear = total(rgba[..., 3] < 128, TILE, TILE)
    across, down = total(p[:, 1:] != p[:, :-1], TILE, TILE - 1), total(p[1:] != p[:-1], TILE - 1, TILE)
    return t[(clear == 0) & (across >= 20) & (down >= 20)]


def flat(im):
    """a picture on grey, 16 x 16, and its shape: to find the few originals worth a closer look"""
    bg = Image.new('RGBA', (16, 16), (128, 128, 128, 255)); bg.alpha_composite(im.resize((16, 16), Image.BOX))
    return np.asarray(bg.convert('RGB'), np.float32), im.width / im.height


def rgba(b):
    im = Image.open(io.BytesIO(b)); im.load()
    return im.convert('RGBA')


def grey(im): return np.asarray(im.convert('RGB').convert('L'), np.float64)


def likeness(big, small):
    """the best normalised likeness of small anywhere in big"""
    h, w = small.shape; H, W = big.shape
    if h > H or w > W: return -1.0
    s = small - small.mean(); n = np.sqrt((s * s).sum())
    if n < 12 * np.sqrt(h * w): return -1.0      # (nearly one shade: like everything)
    f = np.fft.irfft2(np.fft.rfft2(big) * np.conj(np.fft.rfft2(s, big.shape)), big.shape)[:H - h + 1, :W - w + 1]

    def box(m):
        c = np.pad(m.cumsum(0).cumsum(1), ((1, 0), (1, 0)))
        return c[h:, w:] - c[:-h, w:] - c[h:, :-w] + c[:-h, :-w]
    v = box(big * big) - box(big) ** 2 / (h * w)
    return float((f / (n * np.sqrt(np.maximum(v, 1e-3 * h * w)))).max())


class Originals:
    def __init__(self):
        self.names, self.whole, blocks, tl = {}, {}, [], []
        self.near, self.ratio, self.nearname, self.screens, self.text = [], [], [], [], set()
        game = [os.path.join(GAME, 'UW.EXE')]
        for f in FOLDERS: game += [os.path.join(d, n) for d, _, ns in os.walk(os.path.join(GAME, f)) for n in ns]
        game = [p for p in game if os.path.isfile(p)]
        extracted = [os.path.join(d, n) for k in EXTRACTED for d, _, ns in os.walk(os.path.join(DATA, *k.split('/'))) for n in ns]
        if len(game) < 200 or len(extracted) < 3000:
            print('originals.py: no original game to compare with: %d files in %s, %d in %s' % (len(game), GAME, len(extracted), DATA)); sys.exit(2)
        for p in game:
            b, n = open(p, 'rb').read(), os.path.basename(p).lower()
            if len(b) >= 16: self.whole[md5(b)] = os.path.relpath(p, GAME)
            self.names[n] = os.path.relpath(p, GAME)
            blocks.append(pieces(b, BLOCK // 2, True))
        for p in extracted:
            b, n = open(p, 'rb').read(), os.path.relpath(p, DATA).replace(os.sep, '/')
            if len(b) >= 16: self.whole[md5(b)] = self.whole[md5(b.replace(b'\r\n', b'\n'))] = 'data/' + n
            if p.lower().endswith(('.wav', '.voc', '.xmi', '.mid')): blocks.append(pieces(b, BLOCK // 2, True))
            if n.startswith('strings/'):
                for l in b.decode('utf-8', 'replace').splitlines():
                    t = self.plain(re.sub(r'^\d+: ', '', l)) if l[:1] != '#' else ''
                    if len(t) >= 50: self.text.add(t[:50])
            if n.startswith(PICTURES) and p.lower().endswith(IMAGE):
                im = rgba(b); tl.append(tiles(np.asarray(im)))
                f, r = flat(im); self.near.append(f); self.ratio.append(r); self.nearname.append((p, 'data/' + n))
                if im.width >= 300: self.screens.append(('data/' + n, grey(im)))
        self.blocks, self.tiles = self.table(blocks), self.table(tl)
        self.near, self.ratio = np.stack(self.near).reshape(len(self.near), -1), np.array(self.ratio)
        self.allowed = {l.split()[0] for l in open(ALLOW) if l.strip() and l[0] != '#'} if os.path.isfile(ALLOW) else set()

    @staticmethod
    def plain(t): return re.sub(r'[^a-z0-9]+', ' ', t.replace('\\n', ' ').lower()).strip()

    @staticmethod
    def common(h, known):
        known, maybe = known
        h = np.unique(h[maybe[h >> U(40)]])      # (a quick look first: nearly all go here)
        if not len(h): return 0
        at = np.minimum(np.searchsorted(known, h), len(known) - 1)
        return int((known[at] == h).sum())

    @staticmethod
    def table(l):
        known = np.unique(np.concatenate(l)); maybe = np.zeros(1 << 24, bool); maybe[known >> U(40)] = True
        return known, maybe

    def picture(self, b):
        try: im = rgba(b)
        except Exception as e: return 'a picture that cannot be read (%s)' % e
        a = np.asarray(im)
        for s in range(1, 9) if b[:3] != b'\xff\xd8\xff' else ():      # (a JPEG has no pixel left as it was)
            for y in range(s):
                for x in range(s):
                    if self.common(tiles(a[y::s, x::s]), self.tiles) >= TILES: return 'holds an original picture' + (', enlarged %d times' % s if s > 1 else '')
        f, r = flat(im)
        d = np.abs(self.near - f.reshape(-1)).mean(1) + 200 * (np.abs(np.log(self.ratio / r)) > 0.12)
        for i in np.argsort(d)[:8]:
            if d[i] > 40: break
            v = self.closer(im, self.nearname[i][0])
            if v < CLOSE: return 'is %s made larger (difference %.2f)' % (self.nearname[i][1], v)
        if im.width >= 100 and im.height >= 40 and a[..., 3].min() >= 128:
            small = im.convert('RGB'); small.thumbnail((640, 640), Image.BOX)
            for name, big in self.screens:
                def like(w):
                    h = round(small.height * w / small.width)
                    return likeness(big, grey(small.resize((w, h), Image.BOX))) if 24 <= w <= big.shape[1] and 12 <= h <= big.shape[0] else -1.0
                first = sorted(((like(w), w) for w in {round(24 * 1.03 ** k) for k in range(88)}), reverse=True)[:3]
                v = max(like(w) for w in {w + i for l, w in first if l > 0.4 for i in range(-4, 5)} | {first[0][1]})
                if v >= SCREEN: return 'is a part of %s made larger (likeness %.2f)' % (name, v)

    @staticmethod
    def closer(im, p):
        o = np.asarray(rgba(open(p, 'rb').read()), np.float32); h, w = o.shape[:2]
        if im.width < w or im.height < h: return 9.0
        q = np.asarray(im.resize((w, h), Image.BOX), np.float32); there = o[..., 3] >= 128; m = there & (q[..., 3] >= 200)
        if m.sum() < max(24, there.sum() / 2): return 9.0
        x, y = o[m][:, :3], q[m][:, :3]
        return float(np.abs(x - y).mean() / max(np.abs(x - x.mean(0)).mean(), 4))

    def why(self, name, b):
        """why this file may not go up, None when it may"""
        m, base, ext = md5(b), name.replace('\\', '/').rsplit('/', 1)[-1].lower(), os.path.splitext(name)[1].lower()
        if m in self.allowed or not b: return None
        if m in self.whole: return 'is ' + self.whole[m]
        if base in self.names: return 'has the name of ' + self.names[base]
        n = self.common(pieces(b), self.blocks)
        if n >= (PROGRAM if b[:2] == b'MZ' or b[:4] == b'\x7fELF' else PIECES): return 'holds %d pieces of the original files' % n
        if ext in IMAGE or b[:8] == b'\x89PNG\r\n\x1a\n' or b[:3] == b'\xff\xd8\xff' or b[:4] == b'GIF8': return self.picture(b)
        if ext in CODE:
            t = re.sub(rb'/\*.*?\*/|//[^\n]*', b' ', b, flags=re.S)
            for run in re.findall(rb'(?:(?:0[xX][0-9a-fA-F]{1,2}|\d{1,3})[uU]?\s*,\s*){32,}', t):
                v = [int(x, 16 if x[:2].lower() == b'0x' else 10) for x in re.findall(rb'0[xX][0-9a-fA-F]+|\d+', run)]
                n = self.common(pieces(bytes(x & 255 for x in v)), self.blocks)
                if n >= PIECES: return 'holds %d pieces of the original files, written as numbers' % n
        if ext in CODE + ('.md', '.csv', '.tsv', '.html', ''):
            t = self.plain(b.decode('utf-8', 'replace')); n = 0
            at = [0] + [i.end() for i in re.finditer(' ', t)]
            n = len({t[i:i + 50] for i in at} & self.text)
            if n >= TEXT: return 'holds %d long pieces of the game\'s text' % n


def inside(name, b):
    yield name, b
    if b[:4] == b'PK\x03\x04':
        with zipfile.ZipFile(io.BytesIO(b)) as z:
            for i in z.infolist():
                if not i.is_dir(): yield from inside(name + '!' + i.filename, z.read(i))


def git(repo, *a, **kw): return subprocess.run(['git', '-C', repo, *a], capture_output=True, check=True, **kw).stdout


def of_paths(paths):
    for p in paths:
        if os.path.isfile(p): yield from inside(os.path.basename(p), open(p, 'rb').read()); continue
        if not os.path.isdir(p): print('originals.py: no such file: ' + p); sys.exit(2)
        for d, ds, fs in os.walk(p):
            ds[:] = [x for x in ds if x != '.git']
            for f in fs: yield from inside(os.path.relpath(os.path.join(d, f), p).replace(os.sep, '/'), open(os.path.join(d, f), 'rb').read())


def of_objects(repo, listing):
    """listing: lines 'id name'"""
    seen = dict(l.split(' ', 1) for l in listing if ' ' in l)
    out, at = git(repo, 'cat-file', '--batch', input=('\n'.join(seen) + '\n').encode()), 0
    while at < len(out):
        end = out.index(b'\n', at); i, kind, size = out[at:end].decode().split(); size = int(size)
        if kind == 'blob': yield from inside(seen[i], out[end + 1:end + 1 + size])
        at = end + 2 + size


def of_commit(repo, rev):
    return of_objects(repo, ['%s %s' % (l.split('\t')[0].split()[2], l.split('\t')[1]) for l in git(repo, '-c', 'core.quotepath=off', 'ls-tree', '-r', rev).decode().splitlines()])


def of_history(repo):
    yield from of_objects(repo, git(repo, 'rev-list', '--objects', '--all').decode('utf-8', 'replace').splitlines())


def of_push(repo):
    """what git will send: every file in any commit GitHub has not, so a file added and removed again counts too"""
    new = [l.split()[1] for l in sys.stdin.read().splitlines() if l.strip() and set(l.split()[1]) != {'0'}]
    if not new: return
    yield from of_objects(repo, git(repo, 'rev-list', '--objects', *new, '--not', '--remotes=origin').decode('utf-8', 'replace').splitlines())
    for r in new: yield from of_commit(repo, r)      # (and all of the newest state, whatever is up there already)


def look(files, every=False):
    """[(name, why)] of the originals among (name, bytes); every: the same bytes under two names twice"""
    o, bad, seen, n = Originals(), [], {}, 0
    for name, b in files:
        k = (md5(b), name if every else name.rsplit('/', 1)[-1])
        if k in seen: continue
        seen[k] = 1; n += 1
        w = o.why(name, b)
        if w: bad.append((name, w))
    return bad, n


def hook(repo):
    q = lambda p: '"' + p.replace('\\', '/') + '"'
    p = os.path.join(git(repo, 'rev-parse', '--absolute-git-dir', text=True).strip(), 'hooks', 'pre-push')
    own = os.path.join(os.path.dirname(p), 'originals')      # (its own copy: it works whatever branch or folder is there)
    os.makedirs(own, exist_ok=True)
    for f in ('originals.py', 'uwr_paths.py', 'originals_allow.txt'):
        f = os.path.join(os.path.dirname(os.path.abspath(__file__)), f)
        if os.path.isfile(f): shutil.copy2(f, own)
    text = '#!/bin/sh\n# made by tools/originals.py --hook: no file of the original game goes on GitHub\nexport UWR_GAME=%s UWR_DATA=%s\nexec %s %s --push %s\n' % (
        q(os.path.abspath(GAME)), q(os.path.abspath(DATA)), q(sys.executable), q(os.path.join(own, 'originals.py')), q(os.path.abspath(repo)))
    if os.path.isfile(p) and 'originals.py' not in open(p).read(): sys.exit('another pre-push hook is there already: ' + p)
    open(p, 'w', newline='\n').write(text)
    return p


def selftest():
    o, bad = Originals(), []
    read = lambda *p: open(os.path.join(*p), 'rb').read()

    def png(im, kind='PNG', **kw): f = io.BytesIO(); im.save(f, kind, **kw); return f.getvalue()
    def grown(im, s, how): return im.resize((round(im.width * s), round(im.height * s)), how)
    lev, exe = read(GAME, 'DATA', 'LEV.ARK'), read(GAME, 'UW.EXE')
    sprite = rgba(read(DATA, 'sprites', 'objects', '010.png')); wall = rgba(read(DATA, 'textures', 'walls', sorted(os.listdir(os.path.join(DATA, 'textures', 'walls')))[5]))
    screen = os.path.join(DATA, 'ui', 'screens', 'MAIN.png')
    part = rgba(open(screen, 'rb').read()).crop((0, 130, 160, 200))
    sheet = Image.new('RGBA', (700, 500), (40, 40, 40, 255))
    k = Image.new('RGBA', wall.size); k.paste(wall); sheet.paste(grown(k, 3, Image.NEAREST), (101, 53))
    z = io.BytesIO()
    with zipfile.ZipFile(z, 'w', zipfile.ZIP_DEFLATED) as f: f.writestr('a/b.bin', lev)
    text = b''.join(open(os.path.join(DATA, 'strings', f), 'rb').read() for f in sorted(os.listdir(os.path.join(DATA, 'strings')))[:12])
    tests = [('the level file', 'LEV.ARK', lev), ('renamed', 'notes.bin', lev), ('its name only', 'Lev.Ark', b'something else'), ('a part of the program', 'x.bin', b'hello' * 9 + exe[200003:200900]),
             ('in a zip', 'x.zip', z.getvalue()), ('as numbers in code', 'x.h', b'static const unsigned char x[] = {' + b', '.join(b'0x%02x' % c for c in exe[200003:200900]) + b', };'),
             ('an extracted picture', 'x.png', read(DATA, 'sprites', 'objects', '010.png')), ('saved again', 'x.png', png(wall, optimize=True)),
             ('enlarged 4 times', 'x.png', png(grown(wall, 4, Image.NEAREST))), ('enlarged smoothly', 'x.png', png(grown(wall, 5.3, Image.LANCZOS))), ('an item, smoothly', 'x.png', png(grown(sprite, 8, Image.BICUBIC))),
             ('on a sheet', 'x.png', png(sheet)), ('a part of a screen', 'x.jpg', png(grown(part, 5.7, Image.BICUBIC).convert('RGB'), 'JPEG', quality=80)), ('the game\'s text', 'x.md', text)]
    for what, n, b in tests:
        w = next((w for w in (o.why(*f) for f in inside(n, b)) if w), None)
        print('  %-24s %s' % (what, w or 'NOT FOUND')); bad += [what] * (not w)
    mine = [('this program', 'originals.py', read(os.path.abspath(__file__))), ('noise', 'x.bin', np.random.default_rng(5).bytes(300000)),
            ('a new picture', 'x.png', png(Image.fromarray(np.random.default_rng(6).integers(0, 255, (60, 90, 3), dtype=np.uint8)).resize((360, 240), Image.BICUBIC)))]
    listed = [l.split() for l in open(os.path.join(ROOT, 'art', 'list.txt')) if l.startswith('public')] if os.path.isfile(os.path.join(ROOT, 'art', 'list.txt')) else []
    mine += [('our ' + n, n, read(ROOT, 'art', n)) for _, _, n in listed[::12]]
    for what, n, b in mine:
        w = o.why(n, b); print('  %-24s %s' % (what, 'WRONGLY FOUND: ' + w if w else 'passes')); bad += [what] * bool(w)
    return bad


def main():
    a = sys.argv[1:]
    if not a: sys.exit(__doc__)
    if a[0] == '--hook': print('the check runs at every push from now on: ' + hook(a[1])); return 0
    if a[0] == '--selftest':
        bad = selftest(); print('originals.py: %s' % ('FAILED: ' + ', '.join(bad) if bad else 'every disguise found')); return bool(bad)
    bad, n = look(of_push(a[1]) if a[0] == '--push' else of_history(a[1]) if a[0] == '--history' else of_commit(a[1], a[2]) if a[0] == '--git' else of_paths(a))
    for name, w in bad: print('ORIGINAL  %s: %s' % (name, w))
    print('originals.py: %d files looked at, %d of the original game' % (n, len(bad)) + ('. NOTHING WAS PUSHED: take them out of the commits first (your own copies stay)' if bad and a[0] == '--push' else ''))
    return bool(bad)


if __name__ == '__main__':
    try: sys.exit(main())
    except subprocess.CalledProcessError as e: print('originals.py: git failed: %s' % e.stderr.decode('utf-8', 'replace')[-500:]); sys.exit(2)

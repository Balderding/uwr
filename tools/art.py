"""art.py: every picture we drew for the game, in one place: art/KIND/NNN.png, NNN the original picture's number.

    python uwr.py art                       looks everything over: art/new, art against art/list.txt, art against the game folder
    python uwr.py art add KIND/NNN ...      takes pictures out of art/new into the game's set (KIND alone: all of that kind)
    python uwr.py art approve KIND/NNN ...  the user said yes: they may go into the public download too

art/list.txt has a line for each picture: who gets it ("game": the user's own game; "public": the download as well), its md5, its name.
uwr.py install puts every one into the game folder; uwr.py release packs the public ones, and only when they are the very files listed.
For the artist: art/codex.md.
"""
import hashlib, os, shutil, struct, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from uwr_paths import ROOT

ART = os.path.join(ROOT, 'art')
NEW, LIST = os.path.join(ART, 'new'), os.path.join(ART, 'list.txt')
# kind: its folder in the game's uwr/ (None: the game cannot draw them yet), the originals in data/, what it is
KINDS = {
    'items':         ('newart/8x/objects', 'sprites/objects', 'things you can pick up or walk past'),
    'doors':         ('newsprites/doors', 'sprites/doors', 'doors and the portcullis'),
    'switches':      ('newsprites/flat_objects', 'sprites/flat_objects', 'buttons, levers and pull rings'),
    'writings':      ('newsprites/wall_objects', 'sprites/wall_objects', 'dials, writings and gravestones'),
    'armour-female': ('newsprites/doll_female', 'ui/armour_female', 'armour worn by the woman in the inventory'),
    'armour-male':   ('newsprites/doll_male', 'ui/armour_male', 'armour worn by the man in the inventory'),
    'bodies':        ('newsprites/doll_body', 'ui/bodies', 'the bare figure in the inventory'),
    'heads':         ('newsprites/heads', 'ui/heads', 'the faces on the character sheet'),
    'items-first':   ('newsprites/objects', 'sprites/objects', 'the first redrawn items (Sprites tab, one by one); no new ones'),
    'effects':       ('newsprites/animo', 'ui/animo', 'splashes, blood, explosions, spells'),
}


def md5(p): return hashlib.md5(open(p, 'rb').read()).hexdigest()


def size(p):
    """a PNG's width and height, None when it is not one with 8 bits a colour and clear parts"""
    b = open(p, 'rb').read(26)
    return struct.unpack('>II', b[16:24]) if len(b) == 26 and b[:8] == b'\x89PNG\r\n\x1a\n' and b[24] == 8 and b[25] in (3, 4, 6) else None


def listed():
    """name: (who, md5)"""
    if not os.path.isfile(LIST): return {}
    return {n: (who, m) for who, m, n in (l.split() for l in open(LIST) if l.strip() and l[0] != '#')}


def write(L):
    order = list(KINDS)
    with open(LIST, 'w', newline='\n') as f:
        f.write('# who gets it (game: the user\'s own; public: the download too), md5, picture. Written by uwr.py art: tools/art.py\n')
        for n in sorted(L, key=lambda n: (order.index(n.split('/')[0]), n)): f.write('%-6s %s %s\n' % (*L[n], n))


def pictures(top):
    """KIND/NNN.png of every file under art or art/new, and what is there that has no place"""
    good, odd = [], []
    for d, ds, fs in os.walk(top):
        if d == ART: ds[:] = [x for x in ds if x != 'new']; continue
        for f in fs:
            n = os.path.relpath(os.path.join(d, f), top).replace(os.sep, '/')
            k, _, b = n.partition('/')
            (good if k in KINDS and len(b) == 7 and b[:3].isdigit() and b[3:] == '.png' else odd).append(n)
    return sorted(good), sorted(odd)


def wrong(top, n):
    """why a picture cannot be used, None when it can"""
    kind, f = n.split('/')
    s, orig = size(os.path.join(top, n)), os.path.join(ROOT, 'data', *KINDS[kind][1].split('/'), f)
    if not s: return 'not a PNG with 8 bits a colour and a clear background'
    if not os.path.isfile(orig): return 'the game has no picture of that number'
    o = struct.unpack('>II', open(orig, 'rb').read(24)[16:])
    d = s[0] // o[0]
    if s != (o[0] * d, o[1] * d) or not 2 <= d <= 8:
        return 'is %d x %d; the original is %d x %d, so 8 times is %d x %d (any whole 2 to 8 times)' % (*s, *o, o[0] * 8, o[1] * 8)


def places(L=None):
    """(the picture in art, its place in a game folder) of what the game uses"""
    for n in (listed() if L is None else L):
        kind, f = n.split('/')
        if KINDS[kind][0]: yield os.path.join(ART, *n.split('/')), 'uwr/%s/%s' % (KINDS[kind][0], f)


def check(game):
    """everything that is not as it should be; the waiting pictures are only told"""
    L, bad = listed(), []
    have, odd = pictures(ART)
    bad += ['art/%s: has no place (KIND/NNN.png)' % n for n in odd]
    bad += ['art/%s: not in list.txt (put new ones in art/new)' % n for n in have if n not in L]
    for n in L:
        p = os.path.join(ART, *n.split('/'))
        if not os.path.isfile(p): bad.append('art/%s: in list.txt, but the file is gone' % n)
        elif md5(p) != L[n][1]: bad.append('art/%s: is not the file in list.txt (changes go through art/new)' % n)
        elif wrong(ART, n): bad.append('art/%s: %s' % (n, wrong(ART, n)))
    wait, odd = pictures(NEW)
    for n in odd: print('art/new/%s: has no place (KIND/NNN.png)' % n)
    fit = [n for n in wait if not wrong(NEW, n)]
    for n in wait:
        if n not in fit: print('art/new/%s: %s' % (n, wrong(NEW, n)))
    for k in KINDS:
        c = [sum(n.split('/')[0] == k and (w is None or L[n][0] == w) for n in L) for w in (None, 'public')] + [sum(n.split('/')[0] == k for n in fit)]
        if any(c): print('%-14s %3d in the game, %3d of them public, %3d waiting in art/new%s' % (k, *c, '' if KINDS[k][0] else ' (the game cannot draw these yet)'))
    apart = [d for p, d in places(L) if not os.path.isfile(os.path.join(game, d)) or md5(os.path.join(game, d)) != md5(p)] if os.path.isdir(game) else []
    if apart: print('%d pictures in %s are not art\'s yet: uwr.py install (%s%s)' % (len(apart), game, ', '.join(apart[:4]), ' ...' if len(apart) > 4 else ''))
    return bad


def add(names):
    L, all_ = listed(), pictures(NEW)[0]
    names = [m for n in names for m in ([x for x in all_ if x.startswith(n + '/')] if n in KINDS else [n])]
    keep = os.path.join(ROOT, 'build', 'backup', 'art-' + time.strftime('%Y-%m-%d-%H%M%S'))
    for n in names:
        if n not in all_: sys.exit('art/new/%s is not there' % n)
        if wrong(NEW, n): sys.exit('art/new/%s: %s' % (n, wrong(NEW, n)))
        if not KINDS[n.split('/')[0]][0]: sys.exit('art/new/%s: the game cannot draw these yet' % n)
    for n in names:
        src, dst = (os.path.join(t, *n.split('/')) for t in (NEW, ART))
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        if os.path.isfile(dst): os.makedirs(os.path.dirname(os.path.join(keep, n)), exist_ok=True), shutil.copy2(dst, os.path.join(keep, n))
        os.replace(src, dst)
        L[n] = ('game', md5(dst))   # (a changed picture waits for its own yes before it is public)
    write(L)
    print('%d added%s' % (len(names), '; the ones they replace are in ' + keep if os.path.isdir(keep) else ''))


def approve(names):
    L = listed()
    for n in names:
        if n not in L: sys.exit('art/%s is not in list.txt' % n)
    for n in names: L[n] = ('public', L[n][1])
    write(L)
    print('%d may go into the public download' % len(names))


def install(game, keep):
    """art's pictures into a game folder; what they replace into keep. How many changed"""
    n = 0
    for p, d in places():
        dst = os.path.join(game, d)
        if os.path.isfile(dst):
            if md5(dst) == md5(p): continue
            os.makedirs(os.path.dirname(os.path.join(keep, d)), exist_ok=True), shutil.copy2(dst, os.path.join(keep, d))
        os.makedirs(os.path.dirname(dst), exist_ok=True), shutil.copy2(p, dst)
        n += 1
    return n


def run(words, game):
    names = [n if n.endswith('.png') or n in KINDS else n + '.png' for n in words[1:]]
    if words and words[0] == 'add' and names: add(names)
    elif words and words[0] == 'approve' and names: approve(names)
    elif words: sys.exit(__doc__)
    bad = check(game)
    print('\n'.join(bad) if bad else 'all as listed')
    return bool(bad)


if __name__ == '__main__': sys.exit(run([], ''))

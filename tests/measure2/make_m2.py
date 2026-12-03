"""make_m2.py (MEASURE harness 2, 2026-11-30): the game's port/win32/uwsteam.c copied to uwsteam_m2.c here with the
measurement hooks. The same hooks as make_m.py (they only read numbers, or mute the direct or the paths part of the
dry mix when the harness asks), plus one more: the direction the game hands to Steam Audio's binaural effect for the
sound itself (be.direction and be.spatialBlend, the listener's own frame: x right, y up, -z ahead).

build2.sh runs this before every build, so the harness always measures the game's uwsteam.c as it is now (not a
stale copy). It fails loudly when a hook's anchor is gone (then adjust the anchor here, never the game's source).

  python -I make_m2.py [source uwsteam.c] [output .c]"""
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', '..', '..', 'port', 'win32', 'uwsteam.c')   # (from work/steps/measure)
OUT = sys.argv[2] if len(sys.argv) > 2 else os.path.join(HERE, 'uwsteam_m2.c')
s = open(SRC, encoding='utf-8', newline='').read()
NL = '\r\n' if '\r\n' in s else '\n'
s = s.replace('\r\n', '\n')   # (the anchors are written with plain newlines; the file is CRLF)
if 'static void muffle(' not in s:
    sys.exit('make_m2.py: this uwsteam.c has no muffle(): make_m2.py follows the fixed block() only (see make_m.py)')


def rep(a, b):
    global s
    if s.count(a) != 1:
        sys.exit('make_m2.py: anchor not found once: %r' % a[:80])
    s = s.replace(a, b)


# the hooks' variables
rep('static int block(int hrtf)\n{', '''/* MEASURE hooks (work\\steps\\measure only; never in the game) */
int M_ir_null, M_mute_direct, M_mute_paths, M_by_ear_blocks, M_own_blocks, M_paths_used;
float M_de[3], M_eq[3], M_share, M_occ, M_trans[3], M_gain[3], M_echo[3] = {1, 1, 1}; int M_floor;
float M_dir[3], M_blend, M_heard[3]; int M_dir_n;   /* (harness 2) the binaural direction handed to Steam Audio */
static int block(int hrtf)
{''')
# the straight line's numbers; the direct part muted on the harness's word
rep('''            for (int c = 0; c < S.och; c++)
                for (int k = 0; k < UWST_FRAME; k++) S.dry[c][k] += S.bin.data[c][k] * lvl;''',
    '''            if (!mi.rel) { for (int k = 0; k < 3; k++) M_de[k] = de.transmission[k], M_gain[k] = mi.gain[k], M_trans[k] = mi.trans[k]; M_occ = mi.occ, M_floor = mi.floor; }
            if (!M_mute_direct)
            for (int c = 0; c < S.och; c++)
                for (int k = 0; k < UWST_FRAME; k++) S.dry[c][k] += S.bin.data[c][k] * lvl;''')
# the paths' numbers; the paths muted on the harness's word
rep('''                    for (int c = 0; c < S.och; c++)
                        for (int k = 0; k < UWST_FRAME; k++) S.dry[c][k] += S.pbin.data[c][k] * (g0 + dg * (float)k);''',
    '''                    M_paths_used = 1, M_share = share; for (int k = 0; k < 3; k++) M_eq[k] = pp.eqCoeffs[k];
                    if (!M_mute_paths)
                    for (int c = 0; c < S.och; c++)
                        for (int k = 0; k < UWST_FRAME; k++) S.dry[c][k] += S.pbin.data[c][k] * (g0 + dg * (float)k);''')
if 'S.earfx' in s:   # (2026-12-01, the by_ear sharing bug's fix: the by_ear slots summed into the listener's own effect)
    rep('''                ear_n++;                         /* (its own effect untouched until its own response: e->applied 0) */''',
        '''                ear_n++, M_by_ear_blocks++;      /* (its own effect untouched until its own response: e->applied 0) */''')
    rep('''            p_iplSourceGetOutputs(e->src, IPL_SIMULATIONFLAGS_REFLECTIONS, &out);''',
        '''            M_own_blocks++;
            p_iplSourceGetOutputs(e->src, IPL_SIMULATIONFLAGS_REFLECTIONS, &out);''')
else:
    rep('''            p_iplSourceGetOutputs(by_ear ? S.ear : e->src, IPL_SIMULATIONFLAGS_REFLECTIONS, &out);''',
        '''            if (by_ear) M_by_ear_blocks++; else M_own_blocks++;
            p_iplSourceGetOutputs(by_ear ? S.ear : e->src, IPL_SIMULATIONFLAGS_REFLECTIONS, &out);''')
rep('            if (!out.reflections.ir) continue;', '            if (!out.reflections.ir) { M_ir_null++; continue; }')
# the echo's feed gains
rep('''                p_iplDirectEffectApply(e->dfx, &de, &S.ein, &S.in);''', '''                p_iplDirectEffectApply(e->dfx, &de, &S.ein, &S.in);
                for (int k = 0; k < 3; k++) M_echo[k] = mo.echo[k];''')
# (harness 2) the direction handed to the binaural effect, exactly as the game passes it
rep('''                    be.direction = dir, be.spatialBlend = blend;   /* (at the listener, blend 0: in the head) */''',
    '''                    be.direction = dir, be.spatialBlend = blend;   /* (at the listener, blend 0: in the head) */
                    if (!mi.rel) M_dir[0] = dir.x, M_dir[1] = dir.y, M_dir[2] = dir.z, M_blend = blend, memcpy(M_heard, mo.heard, sizeof M_heard), M_dir_n++;''')
# (harness 2) the hashes of the game's sources this build is made from: measure2.exe refuses to run when any differs
# (FNV-1a 64 over the file's bytes; measure2.c sources_current() does the same sum)
PORT = os.path.dirname(os.path.abspath(SRC)).replace('\\', '/')
FILES = [SRC.replace('\\', '/')] + ['%s/%s' % (PORT, f) for f in (
    'uwsteam.h', 'uwacoustic.c', 'uwacoustic.h', 'uwacmat.c', 'uwacmat.h', 'uwnear.c', 'uwnear.h', 'rlog.c', 'rlog.h')]


def fnv(path):
    h = 14695981039346656037
    for b in open(path, 'rb').read():
        h = ((h ^ b) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return h


s += '\n/* MEASURE (harness 2): the game\'s sources this copy and build were made from, and their hashes (make_m2.py) */\n'
s += 'const int M_SRC_N = %d;\n' % len(FILES)
s += 'const char *const M_SRC_FILE[] = {%s};\n' % ', '.join('"%s"' % f for f in FILES)
s += 'const unsigned long long M_SRC_HASH[] = {%s};\n' % ', '.join('%dull' % fnv(f) for f in FILES)
open(OUT, 'w', encoding='utf-8', newline='').write(s.replace('\n', NL))
print(os.path.basename(OUT), 'made from', SRC)

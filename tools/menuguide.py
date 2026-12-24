"""menuguide.py: docs/ESC_MENU.md kept true to port/win32/settings_list.h, the one list of the Esc menu's rows.

For every row of the menu the guide has a table line, "| **Name** | Values | What it does | ...". The Values cell of a
setting whose range, words and default are in the list is written from it; the longer explanations are the guide's own.
A row the guide has not is added after the row before it, with the menu's help text; a line for a row the menu no
longer has is an error.

    python -I tools/menuguide.py           writes the guide
    python -I tools/menuguide.py --check   changes nothing; exit code 1 when the guide is not as the list says
"""
import os, re, sys
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LIST, GUIDE = os.path.join(HERE, 'port', 'win32', 'settings_list.h'), os.path.join(HERE, 'docs', 'ESC_MENU.md')


def rows():
    """[(tab, macro, [arguments])] in the menu's order"""
    text = open(LIST, encoding='utf-8').read()
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    out, tab = [], ''
    for m in re.finditer(r'^SL_(\w+)\(', text, re.M):
        i, depth, quote, arg, args = m.end(), 1, False, '', []
        while depth:
            c = text[i]
            if quote:
                arg += c
                if c == '\\': i += 1; arg += text[i]
                elif c == '"': quote = False
            elif c == '"': quote = True; arg += c
            elif c in '()' :
                depth += 1 if c == '(' else -1
                if depth: arg += c
            elif c == ',' and depth == 1: args.append(arg.strip()); arg = ''
            else: arg += c
            i += 1
        args.append(arg.strip())
        args = [a[1:-1].replace('\\"', '"').replace('\\\\', '\\') if a[:1] == '"' else a for a in args]
        if m[1] == 'TAB': tab = args[0]
        else: out.append((tab, m[1], args))
    return out


def num(x): return float(x.rstrip('f'))


def shown(fmt, times, names, v):
    """a number as the menu shows it (settings_kinds.h set_text)"""
    x = v * times
    for w in names.split('|'):
        if '=' in w and abs(float(w.split('=')[0]) - x) < 1e-4: return w.split('=', 1)[1]
    return fmt % (int(x + 0.5) if '%d' in fmt else x)


def values(kind, a):
    """the Values cell: a = lo, hi, step, default, format, times, names, kept"""
    lo, hi, st, d, fmt, times, names, kept = a
    k = kind.split('|')[0].strip()
    if kept:
        words = names.split('|')
        held = [float(w) if re.fullmatch(r'-?[\d.]+', w) else i for i, w in enumerate(kept.split('|'))]
        at = held.index(d)
    elif k in ('SK_SWITCH', 'SK_CHOICE') or (hi - lo) / st < len(names.split('|')):
        words = [w.split('=', 1)[1] for w in names.split('|')]
        at = int(d - lo)
    else:
        unit = re.sub(r'^.*?%(?:d|\.\df)(?:%%)?', '', fmt)          # " ms", " of a candle": said once, at the end
        bare = lambda v: shown(fmt[:len(fmt) - len(unit)] if unit else fmt, times, names, v)
        word = re.search(r'(^|\|)%g=' % (lo * times), names)
        n = st * times
        return '%s to %s, steps of %s. Default %s' % (bare(lo) + ', or ' + bare(lo + st) if word else bare(lo), shown(fmt, times, names, hi),
                                                      '%d' % (n + 0.5) if '%d' in fmt else ('%.2f' % n).rstrip('0').rstrip('.'), shown(fmt, times, names, d))
    if k == 'SK_SWITCH' and words == ['Off', 'On']: words, at = ['On', 'Off'], 1 - at
    words[at] += ' (default)'
    return ' / '.join(words)


def cell(macro, a):
    """a row's Values cell, None when only the row's own code knows them"""
    if macro == 'VIEW': return values(a[2], [num(x) for x in a[3:7]] + [a[7], num(a[8]), a[9], a[10]])
    if macro == 'DIAL' and a[0] != 'D_ACOUSTICS_HEAD' and not a[0].startswith('D_FX_STEPS_'):   # (files and sets found)
        return values(a[2], [num(x) for x in a[3:7]] + [a[7], num(a[8]), a[9], ''])


OTHER = {('Game', 'Slot I** to **Slot IV'), ('Game', 'Back'), ('Sprites', "(the item's name)")}   # lines for rows of pages, not the list's
def main():
    check, bad, wrote = '--check' in sys.argv, [], 0
    text = open(GUIDE, encoding='utf-8', newline='').read()
    nl = '\r\n' if '\r\n' in text else '\n'
    lines = text.replace('\r\n', '\n').split('\n')
    names, sec = {}, ''
    for i, l in enumerate(lines):
        if l.startswith('## '): sec = l[3:].strip()
        m = re.match(r'\| \*\*(.+?)\*\* \|', l)
        if m: names.setdefault((sec, m[1]), []).append(i)
    new, before = [], None
    for tab, macro, a in rows():
        if macro == 'PAGE': continue
        label, hint = a[-2:]
        key, last = (tab, label), before
        before = names.get(key, [before])[0]
        if key not in names and not check and last is not None:   # after the row before it, with the menu's own help
            cells = ['| **%s**' % label, ' %s ' % (cell(macro, a) or ''), ' %s ' % hint] + [' '] * (lines[last].count(' | ') - 2)
            new.append((last, '|'.join(cells).replace('**|', '** |') + '|')); continue
        if key not in names: bad.append('no line for the row %s (%s): %s' % (label, tab, hint)); continue
        v = cell(macro, a)
        if not v: continue
        for i in names[key]:
            c = lines[i].split(' | ')
            if len(c) < 3: continue   # (a table of two columns: its text has the values)
            if c[1] != v:
                wrote += 1
                if check: bad.append('%s: the guide says "%s", the menu "%s"' % (label, c[1], v))
                c[1] = v; lines[i] = ' | '.join(c)
    for at, l in sorted(reversed(new), key=lambda x: -x[0]): lines.insert(at + 1, l)
    have = {(t, a[-2]) for t, m, a in rows() if m != 'PAGE'}
    bad += ['the menu has no row %s (%s)' % (n, t) for t, n in names if t in {x for x, _ in have} and (t, n) not in have and (t, n) not in OTHER]
    for b in bad: print(b)
    if not check: open(GUIDE, 'w', encoding='utf-8', newline='').write(nl.join(lines))
    print('ESC_MENU.md: %d rows checked, %d Values cells %s' % (len(rows()), wrote, 'differ' if check else 'written'))
    return 1 if bad else 0


if __name__ == '__main__': sys.exit(main())

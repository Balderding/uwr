"""menuaz_tabs_check.py (2026-12-04, the Esc menu's A-Z order: work\\PLAN-menuaz.md mark (a)).

CPU only: reads port\\win32\\uwfront.c as it is and as it was at a base commit (default fcb2e4e, before the A-Z
list) and checks that
  - MENU_ROWS, the rows in Tabs order (id, label, option, hint, and the tab each is under), is today's list with one
    row added: MO_DIAL + 94 "Menu order" on the Display tab;
  - SOUND_DIALS 0..93 are unchanged (no dial moved: their settings are kept by index, EVAL-PLAN-steam-pathing Q5)
    and 94 is menu_order.
With --labels FILE it also writes every row's label and tab (one "label<TAB>tab" a line, the pages and headings
left out) for tests\\menuaz_test.c. Exit code 0 when every check holds.

    python -I tests\\menuaz_tabs_check.py [--base REV] [--labels FILE]
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CSTR = r'"((?:[^"\\]|\\.)*)"'
ROW = re.compile(r'^\s*\{(MO_[A-Z0-9_]+(?: \+ [A-Z0-9_]+)?), ' + CSTR + r', (-?\d+), ' + CSTR + r'\},', re.M)
DIAL = re.compile(r'^\s*(?:/\*\s*(\d+)\s*\*/|\[(\d+)\] =)\s*(\{.*\}),', re.M)
PAGES = ('MO_VOLPAGE', 'MO_KEYPAGE', 'MO_SPRPAGE')


def unc(s):
    return re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t'}.get(m.group(1), m.group(1)), s)


def block(src, start):
    i = src.index(start)
    return src[i:src.index('\n};', i)]


def rows(src):
    out, tab = [], ''
    for m in ROW.finditer(block(src, 'MENU_ROWS[] = {')):
        rid, lab, opt, hint = m.group(1), unc(m.group(2)), int(m.group(3)), unc(m.group(4))
        if rid == 'MO_HEAD':
            tab = lab[1:]
        out.append((rid, lab, opt, hint, tab))
    return out


def dials(src):
    return {int(m.group(1) or m.group(2)): m.group(3) for m in DIAL.finditer(block(src, 'SOUND_DIALS[] = {'))}


def main():
    base, labels_out = 'fcb2e4e', None
    args = sys.argv[1:]
    while args:
        a = args.pop(0)
        if a == '--base':
            base = args.pop(0)
        elif a == '--labels':
            labels_out = args.pop(0)
        else:
            sys.exit('menuaz_tabs_check.py: unknown argument %s' % a)
    new = open(os.path.join(HERE, 'port', 'win32', 'uwfront.c'), encoding='utf-8', newline='').read().replace('\r\n', '\n')
    old = subprocess.run(['git', '-C', HERE, 'show', base + ':port/win32/uwfront.c'], capture_output=True, check=True,
                         text=True, encoding='utf-8').stdout.replace('\r\n', '\n')
    fails = 0

    def check(ok, what):
        nonlocal fails
        print('%s  %s' % ('PASS' if ok else 'FAIL', what))
        fails += not ok

    ro, rn = rows(old), rows(new)
    check(len(ro) > 200, 'the old MENU_ROWS parsed: %d rows' % len(ro))
    added = [r for r in rn if r[0] == 'MO_DIAL + 94']
    check(len(added) == 1 and added[0][1] == 'Menu order' and added[0][4] == 'Display', 'one row "Menu order" (MO_DIAL + 94) on the Display tab')
    check(len(added) == 1 and added[0][3].endswith('Default Tabs.'), 'its help ends "Default Tabs."')
    rest = [r for r in rn if r[0] != 'MO_DIAL + 94']
    check(rest == ro, 'every other row the same, in the same order, under the same tab (%d rows)' % len(rest))
    do, dn = dials(old), dials(new)
    check(sorted(do) == list(range(94)), 'the old SOUND_DIALS parsed: 0..93')
    check(all(dn.get(i) == do[i] for i in range(94)), 'SOUND_DIALS 0..93 unchanged (no index moved)')
    check(dn.get(94, '').startswith('{"menu_order", 0,'), 'SOUND_DIALS[94] is menu_order, default 0 (Tabs)')
    if labels_out:
        with open(labels_out, 'w', encoding='utf-8', newline='\n') as f:
            for rid, lab, opt, hint, tab in rn:
                if rid != 'MO_HEAD' and rid not in PAGES:
                    f.write('%s\t%s\n' % (lab, tab))
        print('wrote %s' % labels_out)
    print('menuaz_tabs_check: %d failed' % fails)
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())

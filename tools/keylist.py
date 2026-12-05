"""keylist.py (2026-12-04): the packages' keybindings.txt, made from the source at packaging time so it cannot go
stale: the commands and their shipped keys from port/win32/uwinput.c's CMD table (the Esc menu's Keys tab shows the
same rows), the key names from port/win32/uwfront.c's key_name table. Only the mouse lines below are written by hand
(the mouse is not in the key table).
    sys.path.insert(0, <tools>); import keylist; text = keylist.text(ROOT)
    python -I tools/keylist.py [OUT]     writes OUT (or prints) with the repository this file is in
"""
import os, re, sys

SHIFT = {'SH_ANY': '', '0': '', 'SH_SHIFT': 'Shift+', 'SH_CTRL': 'Ctrl+', 'SH_CTRLALT': 'Ctrl+Alt+'}

HEAD = '''uwr: THE KEYS
=============

These are the keys uwr comes with, in our display. Every command below is a row of the Esc menu's Keys tab, where
it can be given another key: Enter on a row, then press the new key (with Shift or Ctrl if you want them held).
Esc gives up, Delete leaves the command with no key, the Left arrow (or a right click) puts back the key it came
with. Esc, Tab, F1, F11 and ` belong to the menu, the panel and the settings screen and are never given to another
command. A command with "no key" has none as it comes; give it one there if you want it.

A key that is not listed here goes to the game as the 1992 game had it (O, N, U, the digits ...). The Esc menu's
Display row switches to the 1992 screen as it was, with the 1992 game's own keys.
This list is made from the program's own key table (port/win32/uwinput.c).


THE MOUSE
---------
  Mouse ................ look around
  Left click ........... look at what is under the crosshair; in fight mode attack (hold it to wind up, let
                         go to strike)
  Left click and hold .. pick a thing up; let go to throw it (a quick tap puts it in your pack)
  Right click .......... use: talk, open / close a door, pull a lever, take
  On the map ........... the quill: click to write a note
  In a conversation .... click an answer
'''


def _block(path, start):
    s = open(path, encoding='utf-8').read()
    a = s.index(start)
    return s[a:s.index('};', a)]


def key_names(root):
    """uwfront.c's key_name table: {set-1 code: name}"""
    b = _block(os.path.join(root, 'port', 'win32', 'uwfront.c'), 'static const char *key_name(int c)')
    names = {int(c, 16): n.replace('\\\\', '\\') for c, n in re.findall(r'\{0x([0-9A-Fa-f]+),\s*"((?:[^"\\]|\\.)*)"\}', b)}
    assert len(names) > 60, 'uwfront.c key_name: the table was not found'
    for c, n in ((0x01, 'Esc'), (0x0F, 'Tab'), (0x29, '`')):   # (the fixed keys: the Keys tab never names them)
        names.setdefault(c, n)
    return names


def commands(root):
    """uwinput.c's CMD table: [(label, action, key, shift)], headings as (label, None, 0, '')"""
    b = _block(os.path.join(root, 'port', 'win32', 'uwinput.c'), 'CMD[] = {')
    rows = re.findall(r'\{\s*"((?:[^"\\]|\\.)*)",\s*"[^"]*",\s*(\w+),\s*\w+,\s*(0x[0-9A-Fa-f]+|\d+),\s*(SH_\w+|0)', b)
    assert len(rows) > 50, 'uwinput.c CMD: the table was not found'
    out = []
    for label, action, key, shift in rows:
        if label.startswith('#'): out.append((label.lstrip('#+'), None, 0, ''))
        else: out.append((label, action, int(key, 0), SHIFT[shift]))
    return out


def text(root):
    names = key_names(root)
    t = [HEAD]
    for label, action, key, shift in commands(root):
        if action is None:
            t.append('\n\n%s\n%s\n' % (label.upper(), '-' * len(label)))
            continue
        k = shift + names.get(key, 'Key %X' % key) if key else 'no key'
        t.append('  %s %s %s%s\n' % (k, '.' * max(2, 20 - len(k)), label,
                                     ' (always)' if action == 'UWI_FIXED' else ''))
    return ''.join(t)


if __name__ == '__main__':
    s = text(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    if len(sys.argv) > 1: open(sys.argv[1], 'w', encoding='utf-8', newline='\r\n').write(s)
    else: sys.stdout.write(s)

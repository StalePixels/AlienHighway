#!/usr/bin/env python3
"""Decodes every item of map.json to build/map/, and lists what is in no item.

It stops at an item outside the file, a pointer to something that is not an
item, and packed data that does not end where the next item starts. Needs
Pillow, and the original in original/.
"""
import json
import os
import sys

from PIL import Image

from orig import DATA, MEM, OUT, ROOT
from plain import complex_, panel
from road import cells, bitmap

ITEMS = json.load(open(os.path.join(ROOT, 'tools', 'map', 'map.json')))
BY = {i['id']: i for i in ITEMS}


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def data(i):
    return b''.join(DATA[p['offset']:p['offset'] + p['length']] for p in i['pieces'])


def save(name, w, rows):
    """rows: bytes, 8 pixels each."""
    path = os.path.join(OUT, 'items', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    Image.frombytes('1', (w * 8, len(rows) // w), bytes(rows)).save(path)


def screen(b):
    return b''.join(b[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2:][:32] for y in range(192))


def text(b):
    out = ''
    for c in b:
        n = c & 63
        out += '\n' if c >= 0xFE else chr(48 + n) if n < 10 else chr(48 + n) if 17 <= n <= 42 else ' ' if n == 13 else '#' if n == 10 else '.'
    return out


def main():
    used = bytearray(len(DATA))
    for i in ITEMS:
        for p in i['pieces']:
            end = p['offset'] + p['length']
            if p['offset'] < 0 or end > len(DATA):
                sys.exit(i['id'] + ' is outside the file')
            if any(used[p['offset']:end]):
                sys.exit(i['id'] + ' is over another item')
            used[p['offset']:end] = b'\1' * p['length']
        b = data(i)
        if i['kind'] == 'screen':
            save(i['id'], 32, screen(b))
        elif i['kind'] in ('bitmap', 'font'):
            w = i['width_bytes']
            rows = [b[n:n + w] for n in range(0, len(b), w)]
            save(i['id'], w, b''.join(rows[::-1] if i.get('rows') else rows))
        elif i['kind'] == 'texts':
            with open(os.path.join(OUT, 'items', i['id'].replace('/', '_') + '.txt'), 'w') as f:
                f.write(text(b))
    # The pointers of the tables.
    pictures = {int(i['address'], 16) for i in ITEMS if i['id'].startswith('thing/')}
    for a in range(0x8500, 0x8600, 2):
        if word(a) not in pictures:
            sys.exit('0x%04X points at 0x%04X, no picture' % (a, word(a)))
    code = [(int(i['address'], 16), sum(p['length'] for p in i['pieces'])) for i in ITEMS if i['kind'] == 'code']
    for a in range(0x8600, 0x86F2, 2):
        if not any(s <= word(a) < s + n for s, n in code):
            sys.exit('0x%04X points at 0x%04X, no code' % (a, word(a)))
    ends = [n for n in range(240) if MEM[0x710F + 16 * n] & 0x80]
    if len(ends) != 32 or ends[-1] != 239:
        sys.exit('the things are not in 32 zones')
    # The packed panel ends where the first picture of a thing starts.
    a = 0xB42E
    for _ in range(35):
        x = 0
        while x < 32:
            n = MEM[a]
            a += 1 + (n if n < 0x40 else 0)
            x += n & 0x3F
        if x != 32:
            sys.exit('a row of the panel is too long')
    if not 0 <= 0xB6B0 - a < 16:
        sys.exit('the panel ends at 0x%04X' % a)
    save('scene/panel', 32, panel())
    save('scene/complex', 32, complex_(True))
    save('scene/ruin', 32, complex_(False))
    for z in range(33):
        cells(z)
        save('zone/%02d' % z, 32, b''.join(bitmap(z)))
    print(len(ITEMS), 'items are right. In no item:')
    at = 0
    while at < len(DATA):
        if used[at]:
            at += 1
            continue
        end = at
        while end < len(DATA) and not used[end]:
            end += 1
        print('  %d:%d  0x%04X' % (at, end - at, at - 8905 + 0x5B00))
        at = end


if __name__ == '__main__':
    os.makedirs(os.path.join(OUT, 'items'), exist_ok=True)
    main()

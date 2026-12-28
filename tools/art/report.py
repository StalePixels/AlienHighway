#!/usr/bin/env python3
"""Paints the report that shows before the menu. Its things have the colours of
sprites.py."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [HERE, os.path.join(ROOT, 'tools', 'map')]
import sprites  # noqa: E402
from palette import CLEAR, RAMPS, rgb  # noqa: E402
from orig import MEM  # noqa: E402
from PIL import Image  # noqa: E402

AT = 0xD905
W, H = 256, 192


def bit(x, y):
    return MEM[AT + ((y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2) + (x >> 3)] >> (7 - (x & 7)) & 1


def find():
    """The things on the screen: the picture and its place."""
    ink = [sum(bit(x, y) << (255 - x) for x in range(W)) for y in range(H)]
    out = []
    for a in sprites.SHEET:
        rows = [sum((v == 1) << (23 - x) for x, v in enumerate(row)) for row in sprites.pixels(a)]
        if sum(bin(r).count('1') for r in rows) < 60:
            continue
        for y in range(H - 23):
            for x in range(W - 23):
                if all(ink[y + r] >> (232 - x) & 0xFFFFFF == rows[r] for r in range(24)):
                    out.append((a, x, y))
    return out


def main():
    out = {}
    for y in range(H):
        for x in range(W):
            a, v = MEM[AT + 6144 + (y >> 3) * 32 + (x >> 3)], bit(x, y)
            k, row = a & 7, y & 7
            if not any(bit((x & ~7) + 1, (y & ~7) + n) for n in range(8)):
                k = k if k != 7 else 0      # nothing in this cell
            ground = RAMPS['blue'][0 if (y % 4) else 1] if (x + y) % 2 or y % 4 else 0o001
            if k == 7:                      # a block with a letter cut out of it
                c = RAMPS['steel'][(5, 7, 7, 6, 6, 5, 5, 4)[row]] if v else RAMPS['blue'][1]
                if not v and row == 0:
                    c = ground
            elif k == 3:
                c = RAMPS['pink'][(4, 6, 5, 5, 4, 4, 3, 3)[row]] if v else ground
            elif k == 6:
                c = RAMPS['gold'][(7, 7, 6, 6, 5, 5, 4, 4)[row]] if v else ground
            elif k == 5:
                c = RAMPS['cyan'][6 if row < 4 else 5] if v else ground
            else:
                c = RAMPS['grey'][6] if v else ground
            out[x, y] = c
    places = find()
    for a, x0, y0 in places:
        group, p = sprites.paint(a)
        line, one, two, first, second = sprites.GROUPS[group]
        table = {0: line, 1: one, 2: 0o000}
        table.update({4 + n: c for n, c in enumerate(first)})
        table.update({10 + n: c for n, c in enumerate(second)})
        for y in range(24):
            for x in range(24):
                if p[y][x] is not None:
                    out[x0 + x, y0 + y] = table[p[y][x]]
    print(len(places), 'things')
    names = sorted(set(out.values()))
    index = dict(zip(names, (n for n in range(256) if n != CLEAR)))
    pal = [(0, 0, 0)] * 256
    for c, n in index.items():
        pal[n] = rgb(c)
    pal[CLEAR] = (255, 0, 255)
    im = Image.new('P', (W, H))
    im.putpalette([v for c in pal for v in c])
    im.putdata([index[out[x, y]] for y in range(H) for x in range(W)])
    os.makedirs(os.path.join(ROOT, 'art', 'report'), exist_ok=True)
    im.save(os.path.join(ROOT, 'art', 'report', 'screen.png'))


if __name__ == '__main__':
    main()

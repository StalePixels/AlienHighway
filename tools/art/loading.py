#!/usr/bin/env python3
"""Paints the loading screen in 256 colours of its own."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [HERE, os.path.join(ROOT, 'tools', 'map')]
from palette import CLEAR, rgb  # noqa: E402
from orig import DATA  # noqa: E402
from PIL import Image  # noqa: E402

SCREEN = DATA[1989:1989 + 6912]
W, H = 256, 192
HORIZON = 80


def bit(x, y):
    if not (0 <= x < W and 0 <= y < H):
        return 0
    at = (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2
    return SCREEN[at + (x >> 3)] >> (7 - (x & 7)) & 1


def attr(x, y):
    return SCREEN[6144 + (y >> 3) * 32 + (x >> 3)]


def ramp(stops, t):
    """A colour between stops, in the 512 colours of the Next."""
    t = max(0.0, min(0.9999, t)) * (len(stops) - 1)
    a, b, f = stops[int(t)], stops[int(t) + 1], t - int(t)
    return tuple(int(p + (q - p) * f + 0.5) for p, q in zip(a, b))


SKY = [(0, 0, 1), (0, 0, 2), (1, 0, 3), (2, 0, 3), (3, 1, 3), (5, 1, 3)]
LAND = [(2, 0, 2), (1, 0, 2), (0, 1, 2), (0, 1, 1), (0, 0, 1)]
GRID = [(2, 2, 3), (1, 4, 3), (1, 6, 2), (3, 7, 2)]
MOON = [(7, 7, 6), (7, 6, 5), (6, 5, 4), (5, 4, 4), (3, 3, 4)]
CITY = [(5, 1, 6), (3, 0, 5), (2, 0, 4), (1, 0, 3)]
METAL = [(3, 3, 4), (5, 5, 6), (7, 7, 7), (6, 6, 7), (4, 4, 5), (3, 3, 4), (2, 2, 3), (1, 1, 2)]
BURST = [(7, 7, 6), (7, 7, 2), (7, 5, 0), (7, 3, 0), (5, 1, 0)]


def moon(x, y):
    return (x - 173) ** 2 + (y - 82) ** 2 < 47 ** 2


def main():
    ink = [[bit(x, y) for x in range(W)] for y in range(H)]
    # The robot: from its first white or black cell under the horizon, by rows.
    left, right = [None] * H, [None] * H
    for y in range(100, H):
        # Its cells have white ink on black, those of the grid have green.
        xs = [x for x in range(60, 200) if attr(x, y) & 7 in (7, 2) and (ink[y][x] or attr(x, y) & 7 == 2) and abs(x - 128) < 8 + (y - 98) * 3]
        if xs:
            left[y], right[y] = min(xs), max(xs)
    out = []
    for y in range(H):
        row = []
        for x in range(W):
            a, v = attr(x, y), ink[y][x]
            k, bright = a & 7, a & 64
            near = sum(bit(x + i, y + j) for i in (-1, 0, 1) for j in (-1, 0, 1)) / 9
            robot = left[y] is not None and left[y] <= x <= right[y]
            if robot:
                t = (x - left[y]) / max(1, right[y] - left[y])
                c = ramp(METAL, t)
                if k == 2:
                    c = (7, 1, 0) if v else (2, 0, 0)
                    if v and near > 0.9:
                        c = (7, 4, 2)
                elif not v:
                    checked = bit(x - 1, y) + bit(x + 1, y) + bit(x, y - 1) + bit(x, y + 1) >= 3
                    c = tuple(max(0, q - (1 if checked else 4)) for q in c)
            elif k == 6 and v:
                d = ((x - 105) ** 2 + (y - 86) ** 2) ** 0.5
                c = ramp(BURST, d / 24)
            elif k == 2 and v:
                c = (7, 7, 7) if near > 0.9 else (7, 2, 0)
            elif k == 3 and v:
                c = ramp(CITY, (y - 46) / 36)
                if not bit(x - 1, y):
                    c = (7, 3, 7)
                elif (x * 7 + y * 5) % 23 == 0 and y > 62:
                    c = (7, 6, 2)                       # a window
            elif k == 4 and v:
                c = ramp(GRID, (y - HORIZON) / 80)
            elif v and y < HORIZON:
                c = ramp(MOON, ((x - 140) + (y - 44)) / 100) if moon(x, y) else (7, 7, 7) if near > 0.4 else (5, 6, 7)
            elif v:
                c = (6, 6, 7)
            elif y < HORIZON:
                c = ramp(SKY, y / HORIZON)
                if a >> 3 & 7 == 3 or (moon(x, y) and k == 7):
                    c = ramp(CITY, (y - 46) / 36)
                    if bit(x - 1, y):
                        c = (7, 3, 7)
                    elif (x * 7 + y * 5) % 23 == 0 and y > 62:
                        c = (7, 6, 2)
            else:
                c = ramp(LAND, (y - HORIZON) / 70)
            row.append(c)
        out.append(row)
    names = sorted({c for row in out for c in row})
    free = [n for n in range(256) if n != CLEAR]
    if len(names) > len(free):
        sys.exit('too many colours')
    index = dict(zip(names, free))
    pal = [(0, 0, 0)] * 256
    for c, n in index.items():
        pal[n] = rgb(c[0] << 6 | c[1] << 3 | c[2])
    pal[CLEAR] = (255, 0, 255)
    im = Image.new('P', (W, H))
    im.putpalette([v for c in pal for v in c])
    im.putdata([index[c] for row in out for c in row])
    os.makedirs(os.path.join(ROOT, 'art', 'loading'), exist_ok=True)
    im.save(os.path.join(ROOT, 'art', 'loading', 'screen.png'))
    print(len(names), 'colours')


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""Draws what is under the characters: the plates of the road, and open ground.

It is wholly our own picture. It repeats after a zone, 352 in X - 2Y, so that
the zones join. Writes build/scene/ground.bin: 144 rows of 256 indexes.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
from palette import colours, ix  # noqa: E402
from PIL import Image  # noqa: E402

W, H = 256, 144


def dice(a, b):
    return ((a * 7349 + b * 9151 + (a * b) * 131) >> 3) % 97


def road(u, v):
    pu, pv = (u - 188) // 41, (v % 352) // 44
    a, b = (u - 188) % 41, v % 44
    d = dice(pu, pv)
    level = 2 + (d % 3 == 0)
    if a < 2 or b < 2:                      # the joint
        return ix('road', 0)
    if a < 4 or b >= 42:                    # the edge in the light
        return ix('road', level + 1)
    if a >= 39:
        return ix('road', level - 1)
    if d % 9 == 4 and 14 <= a < 28 and 12 <= b < 32:    # a grille
        return ix('road', 0 if b % 5 < 3 else level + 1)
    if d % 13 == 2 and 16 <= a < 24 and 8 <= b < 36:    # a marker
        return ix('amber', 2 if (a + b) % 12 < 6 else 1)
    return ix('road', level)


def ground(u, v):
    pu, pv = u // 32, (v % 352) // 32
    a, b = u % 32, v % 32
    d = dice(pu + 11, pv + 5)
    level = 1 + (d % 3 == 0) + (d % 7 == 0)
    if a < 2:
        return ix('earth', level + 1)
    if b < 2:
        return ix('earth', level - 1)
    if d % 5 == 0:                          # a hole with a lit edge
        r = (a - 16) ** 2 + (b - 16) ** 2
        if r < 40:
            return ix('earth', 0)
        if r < 80:
            return ix('earth', level + 2 if a > 16 else level)
    if d % 11 == 0 and a in (12, 13, 14, 15) and b in (20, 21, 22, 23):
        return ix('earth', 6)               # a stone
    return ix('earth', level)


def main():
    out = bytearray()
    for y in range(H):
        for x in range(W):
            u, v = x + 2 * y, x - 2 * y
            out.append(road(u, v) if 186 <= u < 356 else ground(u, v))
    os.makedirs(os.path.join(ROOT, 'build', 'scene'), exist_ok=True)
    with open(os.path.join(ROOT, 'build', 'scene', 'ground.bin'), 'wb') as f:
        f.write(out)


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""Paints the things. Each kind has 16 colours of the sprite palette, a group:
0 the outline, 1 and 2 two colours of its own, 3 transparent, 4 to 9 and 10 to
15 two ramps from dark to light.

A picture in the original has a mask of 24 pixels to the left of its 24 pixels,
so a finished picture is 48 wide, and its left half stays transparent.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [HERE, os.path.join(ROOT, 'tools', 'map')]
from palette import CLEAR, rgb  # noqa: E402
from orig import MEM  # noqa: E402
from PIL import Image  # noqa: E402

SILVER = (0o112, 0o223, 0o334, 0o445, 0o666, 0o777)
STEEL = (0o012, 0o123, 0o234, 0o345, 0o456, 0o677)
AMBER = (0o210, 0o410, 0o520, 0o630, 0o741, 0o775)
GOLD = (0o210, 0o320, 0o430, 0o540, 0o650, 0o774)
LIME = (0o020, 0o030, 0o141, 0o251, 0o461, 0o675)
GREEN = (0o010, 0o120, 0o131, 0o241, 0o352, 0o573)
RED = (0o200, 0o300, 0o400, 0o510, 0o621, 0o754)
PINK = (0o202, 0o303, 0o404, 0o515, 0o626, 0o757)
CYAN = (0o012, 0o023, 0o034, 0o145, 0o266, 0o577)
VIOLET = (0o102, 0o203, 0o214, 0o325, 0o436, 0o657)
BONE = (0o211, 0o322, 0o433, 0o544, 0o655, 0o776)
FIRE = (0o300, 0o500, 0o610, 0o730, 0o751, 0o775)
SMOKE = (0o100, 0o200, 0o211, 0o311, 0o420, 0o530)

# group: outline, its own two colours, first ramp, second ramp
GROUPS = {
    0: (0o001, 0o700, 0o112, SILVER, AMBER),        # the player
    1: (0o010, 0o777, 0o112, LIME, STEEL),          # the Terratron
    2: (0o100, 0o777, 0o211, FIRE, SMOKE),          # shots and fire
    3: (0o101, 0o770, 0o101, PINK, STEEL),          # hopper
    4: (0o001, 0o777, 0o000, CYAN, VIOLET),         # spinner
    5: (0o010, 0o700, 0o011, GREEN, LIME),          # blob
    6: (0o100, 0o777, 0o000, AMBER, RED),           # disc
    7: (0o100, 0o777, 0o112, RED, SILVER),          # arrow
    8: (0o001, 0o777, 0o012, VIOLET, CYAN),         # hourglass
    9: (0o011, 0o777, 0o112, STEEL, CYAN),          # riser
    10: (0o100, 0o777, 0o000, RED, BONE),           # floater and hunter
    11: (0o001, 0o777, 0o112, GOLD, SILVER),        # part of the Terratron
    12: (0o001, 0o700, 0o112, SILVER, CYAN),        # spring
    13: (0o010, 0o770, 0o110, GREEN, GOLD),         # canister
    14: (0o100, 0o777, 0o000, AMBER, STEEL),        # barrel
}

# For each picture: its group, how it is lit, and from which row on it has the
# second ramp. Chequered rows from `shadow` on are a shadow on the ground.
#   round   by where a pixel is between the left and the right of its row
#   flat    by how light the original is there
#   fire    hot in the middle
#   cell    a ball between bars
SHEET = {}


def kind(group, how, second, addresses, shadow=99, swap=False):
    for a in addresses:
        SHEET[a] = (group, how, second, shadow, swap)


kind(0, 'round', 10, range(0xD480, 0xD900, 0x90), swap=True)
kind(0, 'round', 9, (0xC040,), swap=True)
kind(1, 'round', 12, (0xC1F0,))
kind(1, 'round', 16, range(0xD240, 0xD480, 0x90))
kind(2, 'flat', 99, (0xD000, 0xD120, 0xD1B0))
kind(2, 'fire', 99, range(0xBCE0, 0xC040, 0x90))
kind(3, 'round', 15, range(0xC700, 0xC940, 0x90))
kind(4, 'flat', 99, range(0xC940, 0xCB80, 0x90), shadow=12)
kind(5, 'round', 99, range(0xCB80, 0xCDC0, 0x90))
kind(6, 'round', 99, range(0xCDC0, 0xD000, 0x90), shadow=12)
kind(7, 'flat', 15, range(0xC280, 0xC4C0, 0x90))
kind(8, 'round', 12, (0xD090,))
kind(9, 'flat', 99, (0xBBC0,) + tuple(range(0xC4C0, 0xC700, 0x90)))
kind(10, 'round', 10, (0xBAA0, 0xBB30), shadow=12)
kind(11, 'cell', 99, (0xB6B0, 0xB740, 0xB7D0, 0xB860))
kind(12, 'round', 17, (0xC0D0,))
kind(13, 'round', 99, (0xBC50, 0xBA10, 0xB980))
kind(14, 'round', 7, (0xC160,), swap=True)


def pixels(a):
    """24 rows from the top: None where the ground shows, 1 white, 0 black."""
    out = []
    for r in range(23, -1, -1):
        m = int.from_bytes(MEM[a + 6 * r:a + 6 * r + 3], 'big')
        v = int.from_bytes(MEM[a + 6 * r + 3:a + 6 * r + 6], 'big')
        out.append([1 if v >> (23 - x) & 1 else None if m >> (23 - x) & 1 else 0 for x in range(24)])
    return out


PROFILE = (3, 4, 5, 5, 4, 4, 3, 3, 2, 2, 1, 1)


def paint(a):
    group, how, second, shadow, swap = SHEET[a]
    p = pixels(a)

    def at(x, y):
        return p[y][x] if 0 <= x < 24 and 0 <= y < 24 else None

    out = [[None] * 24 for _ in range(24)]
    for y in range(24):
        there = [x for x in range(24) if p[y][x] is not None]
        white = [x for x in there if p[y][x]]
        dark = y >= shadow and all(at(x + 1, y) != 1 for x in white)
        for x in there:
            v = p[y][x]
            four = [at(x + 1, y), at(x - 1, y), at(x, y + 1), at(x, y - 1)]
            near = [at(x + i, y + j) for i in (-1, 0, 1) for j in (-1, 0, 1)]
            inside = [q for q in near if q is not None]
            mean = sum(inside) / len(inside)
            edge = v == 0 and None in four
            if dark:
                out[y][x] = 2 if v else None
                continue
            if edge:
                out[y][x] = 0
                continue
            checked = four.count(1 - v) >= 3
            ramp = 10 if second != 99 and (y >= second) != swap else 4
            if how == 'round':
                level = PROFILE[(x - there[0]) * 12 // max(1, there[-1] - there[0] + 1)]
                if checked:
                    level -= 1
                elif not v:
                    level = max(0, level - 3)
            elif how == 'fire':
                level = 5 - (abs(x - 12) + abs(y - 14)) // 4 + (mean > 0.7)
                if not v:
                    level -= 2
                if level < 1:
                    ramp, level = 10, max(0, level + 3)
            elif how == 'cell':
                ball = (x - 11.5) ** 2 + (y - 12) ** 2 < 26 and v
                ramp = 4 if ball else 10
                level = 5 - (x - 7) // 2 if ball else 4 if v else 1
            else:
                level = round(mean * 5) if checked or v == 0 else 5 if mean > 0.85 else 4
                if v == 0 and not checked:
                    level = min(level, 1)
            out[y][x] = ramp + max(0, min(5, level))
    if a == 0xC0D0:                         # the tip of the spring
        for y in range(5):
            for x in range(24):
                if p[y][x] == 1:
                    out[y][x] = 1
    return group, out


def colours():
    out = [(0, 0, 0)] * 256
    for g, (line, one, two, first, second) in GROUPS.items():
        for n, c in ((0, line), (1, one), (2, two)):
            out[g * 16 + n] = rgb(c)
        for n in range(6):
            out[g * 16 + 4 + n] = rgb(first[n])
            out[g * 16 + 10 + n] = rgb(second[n])
    out[CLEAR] = (255, 0, 255)
    return out


def main():
    pal = colours()
    folder = os.path.join(ROOT, 'art', 'thing')
    os.makedirs(folder, exist_ok=True)
    for a in sorted(SHEET):
        group, out = paint(a)
        im = Image.new('P', (48, 24), CLEAR)
        im.putpalette([v for c in pal for v in c])
        for y in range(24):
            for x in range(24):
                if out[y][x] is not None:
                    im.putpixel((24 + x, y), group * 16 + out[y][x])
        im.save(os.path.join(folder, 'x%04x.png' % a))


if __name__ == '__main__':
    main()

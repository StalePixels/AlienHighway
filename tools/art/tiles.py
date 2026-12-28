#!/usr/bin/env python3
"""Paints the characters that the sides of the road are made of.

Every zone is coloured as a whole first: what is inside a shape, which side of
it is in the light, what is the open ground. Then each character takes, for each
pixel, the colour that it has most often. Open ground and the surface of the
road stay transparent: ground.py paints them.
"""
import collections
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [HERE, os.path.join(ROOT, 'tools', 'map')]
from palette import CLEAR, colours, ix  # noqa: E402
from orig import MEM  # noqa: E402
from road import CHARS, COLOURS, bitmap, cells  # noqa: E402
from PIL import Image  # noqa: E402

RAMP = {1: 'blue', 2: 'red', 3: 'pink', 4: 'green', 5: 'cyan', 6: 'gold', 7: 'steel'}
W, H = 256, 144
TOP, LOW = 187, 352             # the edges of the road: X + 2Y


def parts(inside, near):
    """The connected parts of a set of pixels."""
    left, out = set(inside), []
    while left:
        todo = [left.pop()]
        part = []
        while todo:
            x, y = todo.pop()
            part.append((x, y))
            for dx, dy in near:
                q = (x + dx, y + dy)
                if q in left:
                    left.remove(q)
                    todo.append(q)
        out.append(part)
    return out


FOUR = ((1, 0), (-1, 0), (0, 1), (0, -1))
EIGHT = FOUR + ((1, 1), (1, -1), (-1, 1), (-1, -1))


def wall(x, y, ink):
    """Is this pixel in the upright stripes?"""
    return any((x + i, y) in ink and (x + i, y - 2) in ink for i in (-1, 0, 1))


def paint(zone):
    b, c = bitmap(zone), cells(zone)
    ink = {(x, y) for y in range(H) for x in range(W) if b[y][x >> 3] >> (7 - (x & 7)) & 1}
    attr = lambda x, y: 7 if c[y >> 3][x >> 3] is None else MEM[COLOURS + c[y >> 3][x >> 3]]
    out = {}
    road = {(x, y) for y in range(H) for x in range(W) if TOP < x + 2 * y < LOW}
    light = 22 <= zone <= 28
    for p in road:
        out[p] = ix('road', 5) if p in ink else CLEAR
    side = {(x, y) for y in range(H) for x in range(W)} - road
    full = {}
    for x, y in side:
        full[x, y] = sum((x + i, y + j) in ink for i in (-1, 0, 1) for j in (-1, 0, 1))
    for x, y in side:
        u = x + 2 * y
        if 182 <= u <= TOP and (x, y) in ink or LOW <= u < 356:
            out[x, y] = ix('steel', 7 if (x, y) in ink else 3)      # the edges
            continue
        if 356 <= u < 372 and wall(x, y, ink):
            out[x, y] = ix('steel', 4 if (x, y) in ink else 1)      # the wall under the road
            continue
        a = attr(x, y)
        name = RAMP.get(a & 7, 'steel')
        paper = a >> 3 & 7
        if (x, y) in ink:
            solid = full[x, y] >= 7
            if light and name == 'steel':
                out[x, y] = ix('ice', 6 if solid else 5)
            elif solid:
                out[x, y] = ix(name, 5 if (x + 2 * y) % 16 < 8 else 4)
            else:
                out[x, y] = ix(name, 6)
        elif paper:
            out[x, y] = ix(RAMP[paper], 3)
    # A shape stands on the edge of the road, with a gap that is not part of it.
    gap = {(x, y) for x, y in side if (x, y) not in out and 178 <= x + 2 * y <= TOP}
    dark = {p for p in side if p not in out} - gap
    shapes = {}
    for part in parts({p for p in side if p in ink}, EIGHT):
        m = sum(x for x, _ in part) / len(part)
        for p in part:
            shapes[p] = m
    for part in parts(dark, FOUR):
        edge = any(x in (0, W - 1) or y in (0, H - 1) for x, y in part)
        if len(part) > (120 if edge else 420):
            for x, y in part:
                out[x, y] = CLEAR
            continue
        around = collections.Counter()
        for x, y in part:
            for dx, dy in FOUR:
                q = (x + dx, y + dy)
                if q in ink and q in side:
                    around[RAMP.get(attr(*q) & 7, 'steel')] += 1
        name = around.most_common(1)[0][0] if around else 'steel'
        if light:
            level = 1 if len(part) > 12 else 3
            name = 'ice'
        elif len(part) < 10:
            level = 2
        else:
            # The half to the left of a shape's middle is in the light.
            mx = sum(x for x, _ in part) / len(part)
            wide = collections.Counter(q for x, y in part for q in ((x + 1, y),) if q in ink)
            up = collections.Counter(x for x, _ in wide)
            level = 3 if up and up.most_common(1)[0][1] > 5 and mx < up.most_common(1)[0][0] else 1
        for p in part:
            out[p] = ix(name, level)
    for p in gap:
        out[p] = CLEAR
    return out


def main():
    votes = collections.defaultdict(collections.Counter)
    whole = {}
    for zone in range(33):
        if zone == 0:
            continue
        out, c = paint(zone), cells(zone)
        whole[zone] = out
        for r, row in enumerate(c):
            for k, n in enumerate(row):
                if n is not None:
                    for i in range(64):
                        votes[n, i][out[8 * k + i % 8, 8 * r + i // 8]] += 1
    tiles = {}
    unsure = 0
    for (n, i), v in votes.items():
        tiles[n, i] = v.most_common(1)[0][0]
        unsure += len(v) > 1
    print(len(tiles) // 64, 'characters,', unsure, 'pixels with more than one colour')
    # The plain road: its two characters are lines on the surface.
    for n in (0, 1, 2):
        for i in range(64):
            bit = MEM[CHARS + 8 * n + i // 8] >> (7 - i % 8) & 1
            tiles[n, i] = ix('road', 5) if bit else CLEAR
    pal = [v for c in colours() for v in c]
    for name, first, count in (('low', 0, 128), ('high', 128, 86)):
        im = Image.new('P', (8, 8 * count), CLEAR)
        im.putpalette(pal)
        im.putdata([tiles.get((first + y // 8, (y & 7) * 8 + x), CLEAR) for y in range(8 * count) for x in range(8)])
        folder = os.path.join(ROOT, 'art', 'tiles')
        os.makedirs(folder, exist_ok=True)
        im.save(os.path.join(folder, name + '.png'))


if __name__ == '__main__':
    main()

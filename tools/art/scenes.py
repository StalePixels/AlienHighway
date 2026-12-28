#!/usr/bin/env python3
"""Paints the panel, and the industrial complex before and after the end.

The original packs these pictures or draws them with commands. The program does
the same steps on the Next, and then puts these masks over the result: each byte
is the index of our picture XOR 0xFF where the original's pixel is set. Writes
build/scene/panel.msk, build/scene/complex.msk and build/scene/ruin.msk, and art/scene/*.png to look
at.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path[:0] = [HERE, os.path.join(ROOT, 'tools', 'map')]
from palette import colours, ix  # noqa: E402
from plain import complex_, panel  # noqa: E402
from ground import ground, road  # noqa: E402
from tiles import FOUR, parts  # noqa: E402
from PIL import Image  # noqa: E402


def bits(b):
    return {(i % 32 * 8 + k, i // 32) for i, v in enumerate(b) for k in range(8) if v >> (7 - k) & 1}


def panel_paint(ink):
    boxes = ((6, 7, 50, 42), (54, 7, 186, 26), (54, 28, 186, 42), (190, 7, 250, 42))
    out = {}
    for y in range(48):
        for x in range(256):
            box = next((b for b in boxes if b[0] <= x <= b[2] and b[1] <= y <= b[3]), None)
            v = (x, y) in ink
            if not box:
                level = 2 if y > 2 else (6, 4, 3)[y]
                near = any(b[0] - 2 <= x <= b[2] + 2 and b[1] - 2 <= y <= b[3] + 2 for b in boxes)
                if near:
                    level = 1
                elif x % 128 in (2, 3, 124, 125) and y in (4, 5, 44, 45):
                    level = 5 if y in (4, 44) else 0
                out[x, y] = ix('steel', level)
                continue
            frame = x in (box[0], box[2]) or y in (box[1], box[3])
            if frame:
                out[x, y] = ix('steel', 6 if x == box[0] or y == box[1] else 4)
            elif not v:
                out[x, y] = ix('road', 0) if (y & 1) else ix('grey', 0)
            elif box == boxes[0] and 17 <= y and x < 26:
                # the little robot: an amber dome over silver
                out[x, y] = ix('amber', 5 if x < 16 else 4) if y < 25 else ix('steel', 7 if x < 16 else 5)
            elif box == boxes[2] and (72 <= x < 120 or 136 <= x < 184):
                out[x, y] = ix('gold', 5)
            else:
                out[x, y] = ix('ice', 7 - (y % 2) - (box != boxes[1]))
    return out


APEXES = ((48, -16), (128, 24), (208, 64), (208, -16), (128, -56))


def complex_paint(ink, ruin, towers):
    out = {}
    pits = set()
    for part in parts({(x, y) for y in range(144) for x in range(256)} - ruin, FOUR):
        if len(part) < 2600 and not any(x < 88 and y > 88 + x / 2 for x, y in part[:40]) and len(part) > 100:
            pits |= set(part)
    for y in range(144):
        for x in range(256):
            v = (x, y) in ink
            mean = sum((x + i, y + j) in ink for i in (-1, 0, 1) for j in (-1, 0, 1)) / 9
            deck = y > 90 + x / 2 and x < 88
            if deck:
                c = ix('road', 5) if v else road(188 + (x + 2 * y) % 164, (x - 2 * y) % 352)
                if x >= 74 and y > 134 - (x - 74) / 2 and v:
                    c = ix('steel', 4)
                out[x, y] = c
                continue
            same = v == ((x, y) in ruin)
            c = None
            if towers:
                for ax, ay in APEXES:
                    dx, dy = x - ax, y - ay
                    if 0 <= dy < 42 and abs(dx) * 1.12 <= dy + 1 and dy < 43 - abs(dx) / 2:
                        c = ix('red', (6 if v else 3) if dx < 0 else 2 if not v else 6)
                        break
                    if 36 <= dy < 51 and abs(dx) < 14 and (v or mean > 0.4):
                        c = ix('gold', 7 - (dx + 14) // 5 if v else 2)
                        break
            if c is None:
                if towers and not same or (towers and tower(x, y)):
                    c = ix('steel', round(mean * 5) + 1 if v else max(0, round(mean * 4) - 0))
                    if mean == 0:
                        c = ix('steel', 1)
                elif v:
                    c = ix('steel', 6) if mean < 0.5 and (x, y) not in pits else ix('amber', 4 if mean > 0.9 else 3)
                elif (x, y) in pits:
                    c = ix('amber', 1 if (x + 2 * y) % 8 < 4 else 0)
                elif mean > 0.2:
                    c = ix('amber', 1)
                else:
                    c = ground(x + 2 * y, x - 2 * y)
            out[x, y] = c
    return out


def tower(x, y):
    """Is this pixel inside the outline of a tower?"""
    for ax, ay in APEXES:
        dx, dy = abs(x - ax), y - ay
        if 52 - (47 - dx) / 2 + 4 <= dy <= 78 + 0 - dx / 2 and dx < 47:
            return True
        if dx < 23 and 70 <= dy <= 116 - dx / 2:
            return True
    return False


def write(name, h, out, ink):
    data = bytes(out[x, y] ^ (0xFF if (x, y) in ink else 0) for y in range(h) for x in range(256))
    with open(os.path.join(ROOT, 'build', 'scene', name + '.msk'), 'wb') as f:
        f.write(data)
    im = Image.new('P', (256, h))
    im.putpalette([v for c in colours() for v in c])
    im.putdata([out[x, y] for y in range(h) for x in range(256)])
    os.makedirs(os.path.join(ROOT, 'art', 'scene'), exist_ok=True)
    im.save(os.path.join(ROOT, 'art', 'scene', name + '.png'))


def main():
    os.makedirs(os.path.join(ROOT, 'build', 'scene'), exist_ok=True)
    ink = bits(panel())
    write('panel', 48, panel_paint(ink), ink)
    ruin, whole = bits(complex_(False)), bits(complex_(True))
    write('complex', 144, complex_paint(whole, ruin, True), whole)
    write('ruin', 144, complex_paint(ruin, ruin, False), ruin)


if __name__ == '__main__':
    main()

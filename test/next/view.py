#!/usr/bin/env python3
"""Compares what the Next shows with what should be there, pixel by pixel.

usage: view.py [-r] [ZONE ...]     zones on the road, 9, 23 and 31 with none

For some moments in each zone it takes the state of the rules, sprite memory
and Layer 2. Layer 2 must have the ground, the characters, the pits and the
flat risers that belong there. Each thing that shows must have its picture of
art/ in sprite memory, at a place between its last two. Needs HIGHWAY_HARNESS.
"""
import concurrent.futures
import os
import sys

from PIL import Image

from play import BUILD, ROOT, WORK, full, place, run

sys.path[:0] = [os.path.join(ROOT, 'tools', 'map'), os.path.join(ROOT, 'tools', 'art')]
from orig import MEM  # noqa: E402
from road import cells  # noqa: E402
import ground  # noqa: E402

ZONES = [int(a) for a in sys.argv[1:] if a != '-r'] or [9, 23, 31]
CLEAR = 227
TIMES = '23.9 24.7 25.5 26.3'


def art(name):
    return list(Image.open(os.path.join(ROOT, 'art', name + '.png')).getdata())


TILES = art('tiles/low') + art('tiles/high')
ground.main()
with open(os.path.join(ROOT, 'build', 'scene', 'ground.bin'), 'rb') as f:
    GROUND = f.read()
at = {}
for line in open(os.path.join(BUILD, 'tmp', 'AlienHighway.map')):
    p = line.split()
    if len(p) > 3 and p[0].startswith('_') and p[2].startswith('$'):
        at[p[0][1:]] = int(p[2][1:], 16)


def main_memory(d, name, n):
    """Bytes of a variable at 0x8000 to 0xBFFF: pages 4 and 5."""
    a = at[name] - 0x8000 + 4 * 8192
    return d[a:a + n]


def road(zone):
    out = bytearray(GROUND)
    c = cells(zone)

    def put(x, y, n, first=0, rows=8):
        for i in range(8 * rows):
            v = TILES[n * 64 + first * 8 + i]
            if v != CLEAR:
                out[(y + i // 8) * 256 + x + i % 8] = v
    for r in range(18):
        for k in range(32):
            put(k * 8, r * 8, (1 if k % 2 == 0 else 0) if c[r][k] is None else c[r][k])
    for x, y in ((176, 8), (0, 96)):
        for n in range(10):
            if c[(y + 4 * n) // 8][x // 8 + n] is None:
                put(x + 8 * n, y + 4 * n, 2, 4 * (n & 1), 4)
    return out


def check(z, d):
    g = main_memory(d, 'g', 580)
    zone, zone_y, draw_y = g[522], *(int.from_bytes(main_memory(d, n, 2), 'little') for n in ('zone_y', 'draw_y'))
    if zone != z:
        return 'the player is in zone %d' % zone
    want, free = road(zone), set()
    boxes = []
    for a in range(0, 490, 10):
        x, y, frame, kind, anim = g[a], g[a + 1] | g[a + 2] << 8, g[a + 3], g[a + 4], g[a + 7]
        if x == 255:
            break
        if x == 254 or not 0 <= y - draw_y < 256:
            continue
        left, low = y - zone_y - x + 72, 134 - (x + y - zone_y) // 2
        if kind in (0x16, 8):
            # Its colours are those of road.c: only its place is checked.
            for r in range(24):
                for k in range(24):
                    free.add(((low - 23 + r) * 256 + left + k) if 0 <= left + k < 256 else -1)
        if kind in (0x16, 0x19) or (kind == 8 and not g[500 + anim]):
            continue
        p = MEM[0x8500 + frame + g[500 + anim]] | MEM[0x8501 + frame + g[500 + anim]] << 8
        boxes.append((p, left, low, kind))
    screens = [d[b * 16384:b * 16384 + 144 * 256] for b in (9, 41)]
    wrong = min(sum(1 for i in range(36864) if s[i] != want[i] and i not in free) for s in screens)
    if wrong:
        return '%d pixels of Layer 2 are wrong' % wrong
    patterns, attributes = d[96 * 8192:96 * 8192 + 16384], d[96 * 8192 + 16384:]
    size = len(attributes) // 128
    shown = {}
    for n in range(128):
        s = attributes[n * size:n * size + size]
        if s[3] & 0x80:
            shown[n] = (s[0] | (s[2] & 1) << 8, s[1], s[2] & 0xF0, (s[3] & 63) * 256 + (128 if s[4] & 0x40 else 0))
    picture = {}
    # The lowest number is on top.
    for n in sorted(shown, reverse=True):
        x, y, colour, a = shown[n]
        for i in range(256):
            v = patterns[a + i // 2] >> (4 if i % 2 == 0 else 0) & 15
            if v != 3:
                picture[x - 32 + i % 16, y - 32 + i // 16] = colour | v
    missing = []
    for p, left, low, kind in boxes:
        pixels = art('thing/x%04x' % p)
        solid = [(k, r, pixels[r * 48 + 24 + k]) for r in range(24) for k in range(24) if pixels[r * 48 + 24 + k] != CLEAR]
        # Another thing can cover it, so only what is away from the others counts.
        others = [(l, w) for q, l, w, _ in boxes if (q, l, w) != (p, left, low)]
        solid = [(k, r, v) for k, r, v in solid
                 if not any(l - 9 <= left + k < l + 33 and w - 30 <= low - 23 + r <= w + 7 for l, w in others)]
        if len(solid) < 30:
            continue
        best = 0
        for dx in range(-9, 10):
            for dy in range(-6, 7):
                inside = [(left + dx + k, low + dy - 23 + r, v) for k, r, v in solid]
                inside = [q for q in inside if 0 <= q[0] < 256 and 0 <= q[1] < 144]
                if not inside:
                    best = 1
                    break
                best = max(best, sum(picture.get((x, y)) == v for x, y, v in inside) / len(inside))
        if best < 0.95:
            missing.append('%04x type %02x' % (p, kind))
    return 'not there: ' + ', '.join(missing) if missing else ''


def zone(z):
    name = 'view%d' % z
    for t in TIMES.split():
        f = os.path.join(WORK, '%s.txt.%s' % (name, t))
        if os.path.exists(f):
            os.remove(f)
    ok, text = run(name, {name: ([(17, '{ENTER}'), (19, '5')], 29, [], place(22, 176 * z + 20) + full(22, 29), TIMES)})
    bad = []
    for t in TIMES.split():
        path = os.path.join(WORK, '%s.txt.%s' % (name, t))
        if not os.path.exists(path):
            return False, '%s: no memory at %s. %s' % (name, t, text)
        with open(path, 'rb') as f:
            r = check(z, f.read())
        if r:
            bad.append('%s s: %s' % (t, r))
    return not bad, 'zone %d: %s' % (z, '; '.join(bad) or 'all is there')


with concurrent.futures.ThreadPoolExecutor(3) as pool:
    results = list(pool.map(zone, ZONES))
for ok, text in results:
    print('ok    ' if ok else 'FAIL  ', text)
sys.exit(not all(ok for ok, _ in results))

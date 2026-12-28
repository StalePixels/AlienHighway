"""The picture of the road in a zone, from the original's tables.

cells(zone) gives 18 rows of 32 cells: the number of a character of the set at
0x6800, or None where the plain road shows. The plain road repeats two
characters, 1 and 0, and has two lines of characters 2 to 9 across it.
"""
from orig import MEM

CHARS, COLOURS, STRIPS, ZONES = 0x6800, 0x7000, 0x5C00, 0x61D0


def cells(zone):
    out = [[None] * 32 for _ in range(18)]
    at = ZONES + 48 * zone
    for col in range(24):
        strip = STRIPS + 12 * MEM[at + col]
        count = 12 - col // 2
        for n in range(count):
            out[n][col] = MEM[strip + 12 - count + n]
    for n in range(24):
        strip = STRIPS + 12 * MEM[at + 24 + n]
        top = 17 - n // 2
        for k in range(n // 2 + 1):
            out[top + k][8 + n] = MEM[strip + k]
    return out


def plain():
    """The plain road as 144 rows of 32 bytes."""
    b = [bytearray(32) for _ in range(144)]
    for y in range(144):
        for x in range(32):
            b[y][x] = MEM[CHARS + (0 if x & 1 else 8) + (y & 7)]
    for start in (0xDA1B - 0xD905, 0xE505 - 0xD905):
        at = start
        for n in range(5):
            for half in range(2):
                for k in range(4):
                    b[at // 32][at % 32] = MEM[0x6810 + 4 * half + k]
                    at += 32
                at += 1
    return b


def bitmap(zone):
    b = plain()
    for r, row in enumerate(cells(zone)):
        for c, n in enumerate(row):
            if n is not None:
                for k in range(8):
                    b[8 * r + k][c] = MEM[CHARS + 8 * n + k]
    return b

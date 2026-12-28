"""Pictures that the original packs or draws with commands, as plain bits.

panel()          the panel under the road, 48 rows of 32 bytes from row 144
complex(towers)  the industrial complex at the end, 144 rows. With no towers it
                 is what is left after the flash
"""
from orig import MEM

W = 32


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def panel():
    b = bytearray(48 * W)
    a = 0xB42E
    for y in range(151, 186):
        x = 0
        while x < 32:
            n = MEM[a]
            a += 1
            if n < 0x40:
                b[(y - 144) * W + x:(y - 144) * W + x + n] = MEM[a:a + n]
                a += n
            else:
                n, v = n & 0x3F, 0 if n < 0x80 else 0xFF
                b[(y - 144) * W + x:(y - 144) * W + x + n] = bytes([v]) * n
            x += n
    return b


def complex_(towers=True):
    b = bytearray(0x10000)              # parts go over the edges
    base = 0

    def char(at, n, a=None):
        a = 0x6800 + 8 * n if a is None else a
        for k in range(8):
            b[at + k * W] = MEM[a + k]

    def column(at, a):
        for k in range(20):
            b[at + k * W] = MEM[a + k]

    def edge(at, a):
        for k in range(4):
            b[at + k * W] = b[at + k * W] & MEM[a + 2 * k] | MEM[a + 2 * k + 1]
        for k in range(4, 20):
            b[at + k * W] = 0

    def run(item, one, up, down, turn, put):
        first, last, at = MEM[item], MEM[item + 1], word(item + 2) - base
        if last == 0xFF:
            return
        n = first
        while n < 14:
            left = n < 7
            put(at, up if left else down)
            at += -127 if left == one else 129
            n += 1
            if n == last:
                return
            if n == 7:
                at += turn

    a = 0xAC0D
    while MEM[a + 1] != 0xFE:
        run(a, True, 0xAC6F, 0xAC83, 128, column)
        run(a + 4, False, 0xAC67, 0xAC5F, -128, edge)
        a += 8

    def two(at, right, left):
        for k in range(8):
            b[at + k * W], b[at + k * W + 1] = MEM[left + k], MEM[right + k]

    at, count = 0xE505 - base, 1
    for _ in range(6):
        for n in range(count):
            two(at + 2 * n, 0x6800, 0x6808)
        at += 256
        count = min(5, count + 1)
    if towers:
        for a, wide in ((0xA301, 6), (0xA31B, 3)):
            while MEM[a]:
                to, of = word(a + 1) - base, word(a + 3)
                for k in range(MEM[a] * 8):
                    b[to + k * W:to + k * W + wide] = MEM[of:of + wide]
                    of += wide
                a += 5
    for at, n in ((0xE90E, 0), (0xE90F, 15), (0xEA0D, 15), (0xEA0E, 12), (0xEA0F, 93)):
        char(at - base, n)
    at = 0xE405 - base
    for n in range(5):
        two(at + 0x102 * n, 0xA34E, 0xA356)
    char(at, 0, 0xA35E)
    return b[0xD905:0xD905 + 144 * W]

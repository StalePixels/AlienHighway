"""The original's memory as the game starts, with the file offset of every byte.

MEM is the 64K, SRC has the offset in the file for each address, or -1. The
tape has the game in two blocks, one after the other in memory: 0x5B00 to
0xF357 and 0xF358 to 0xF407. The game starts at 0x87AB. Nothing is packed or
scrambled in the file.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
FILE = os.path.join(ROOT, 'original', 'Alien Highway.tap')

with open(FILE, 'rb') as f:
    DATA = f.read()
MEM = bytearray(65536)
SRC = [-1] * 65536
for start, size, offset in ((0x5B00, 39000, 8905), (0xF358, 176, 47909)):
    MEM[start:start + size] = DATA[offset:offset + size]
    SRC[start:start + size] = range(offset, offset + size)
os.makedirs(OUT, exist_ok=True)

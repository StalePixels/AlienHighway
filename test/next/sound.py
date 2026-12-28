#!/usr/bin/env python3
"""Compares the levels that the Next sends to the DAC with the speaker of the
original: the tone at the start of a game, and a shot. Their length and the
number of times that they rise must be the same.

usage: sound.py [-r]        needs HIGHWAY_HARNESS and a C compiler
"""
import os
import subprocess
import sys

from play import ROOT, WORK, run

os.makedirs(WORK, exist_ok=True)
host = os.path.join(WORK, 'speaker')
subprocess.run(['cc', '-O2', '-w', '-o', host, os.path.join(ROOT, 'test', 'rules', 'speaker.c')], check=True)


def rises(levels):
    high, n = False, 0
    for v in levels:
        if not high and v > 135:
            high, n = True, n + 1
        elif high and v < 105:
            high = False
    return n


out = os.path.join(WORK, 'sound.txt')
if os.path.exists(out):
    os.remove(out)
ok, text = run('sound', {'sound': ([(17, '{ENTER}'), (19, '5'), (23, '{SPACE}')], 26, [], [])}, {'HIGHWAY_SOUND': '1'})
if not os.path.exists(out):
    sys.exit('FAIL   no sound. ' + text)
got = [(float(t), int(v)) for t, v in (line.split() for line in open(out))]
bad = False
for name, first in (('start', 18.9), ('shot', 22.9)):
    want = [int(v) for v in subprocess.run([host, os.path.join(ROOT, 'original', 'Alien Highway.tap'), name], stdout=subprocess.PIPE, text=True).stdout.split()]
    here, last = [], None
    for t, v in got:
        if t < first or (last and t - last > 0.1):
            if here:
                break
            continue
        here.append(v)
        last = t
        if len(here) == len(want) + 40:
            break
    # The silence at the end of a sound is not in the original's list.
    while here and here[-1] < 70:
        here.pop()
    # That list ends at 4096 lines.
    long_ = len(want) == 4096
    same = abs(rises(here[:len(want)]) - rises(want)) <= max(1, rises(want) // 50) and (long_ or abs(len(here) - len(want)) <= max(3, len(want) // 40))
    bad |= not same
    print('%s %s: %d lines and %d rises, the original %d and %d' % ('ok    ' if same else 'FAIL  ', name, len(here), rises(here[:len(want)]), len(want), rises(want)))
sys.exit(bad)

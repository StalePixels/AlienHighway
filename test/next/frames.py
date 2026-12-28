#!/usr/bin/env python3
"""Counts the video frames in which the Next shows no new picture.

usage: frames.py [-r] [-60] [ZONE ...]     zones on the road, 23, 27 and 31 with none

The player stands in each zone for eight seconds while all its aliens live.
Needs HIGHWAY_HARNESS.
"""
import concurrent.futures
import os
import sys

from play import WORK, full, place, run

ZONES = [int(a) for a in sys.argv[1:] if a not in ('-r', '-60')] or [23, 27, 31]


def zone(z):
    name = 'frames%d' % z
    out = os.path.join(WORK, name + '.txt')
    if os.path.exists(out):
        os.remove(out)
    env = {'HIGHWAY_FRAMES': '23 31'}
    if '-60' in sys.argv:
        env['HIGHWAY_60'] = '1'
    ok, text = run(name, {name: ([(17, '{ENTER}'), (19, '5')], 32, [], place(22, 176 * z + 20) + full(22, 32))}, env)
    if not os.path.exists(out):
        return False, name + ': ' + text
    with open(out) as f:
        frames, pictures, longest, most = [int(x) for x in f.read().split()]
    return frames > 300 and pictures >= 0.98 * frames, 'zone %d: %d frames, %d pictures, at most %d frames for one, at most %d sprites' % (z, frames, pictures, longest, most)


with concurrent.futures.ThreadPoolExecutor(3) as pool:
    results = list(pool.map(zone, ZONES))
for ok, text in results:
    print('ok    ' if ok else 'FAIL  ', text)
sys.exit(not all(ok for ok, _ in results))

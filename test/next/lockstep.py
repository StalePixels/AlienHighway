#!/usr/bin/env python3
"""Plays games on the Next with keys of its own, and compares the state at each
pass with that of the same rules on this computer.

usage: lockstep.py [-r] [SEED ...]     needs HIGHWAY_HARNESS and a C compiler
"""
import concurrent.futures
import os
import random
import subprocess
import sys

from play import ROOT, WORK, run

SECONDS = 60
seeds = [int(a) for a in sys.argv[1:] if a != '-r'] or [1, 2]
os.makedirs(WORK, exist_ok=True)
host = os.path.join(WORK, 'replay')
subprocess.run(['cc', '-O2', '-DHOST', '-I' + os.path.join(ROOT, 'src'), '-o', host, os.path.join(ROOT, 'test', 'rules', 'replay.c'),
                os.path.join(ROOT, 'src', 'state.c')] + [os.path.join(ROOT, 'src', 'rules', n + '.c') for n in ('state', 'move', 'game', 'take')], check=True)


def game(seed):
    name = 'lockstep%d' % seed
    dice = random.Random(seed)
    keys = bytearray()
    while len(keys) < 3000:
        k = dice.choice([0, 2, 2, 2, 4, 8, 16]) | dice.choice([0, 0, 1])
        keys += bytes([k]) * dice.randint(2, 12)
    path = os.path.join(WORK, name + '.keys')
    with open(path, 'wb') as f:
        f.write(keys)
    out = os.path.join(WORK, name + '.txt')
    for f in (out, out + '.start'):
        if os.path.exists(f):
            os.remove(f)
    ok, text = run(name, {name: ([(17, '{ENTER}'), (19, '5')], SECONDS, [], [])}, {'HIGHWAY_KEYS': path, 'HIGHWAY_SEED': str(seed * 4567)})
    if not os.path.exists(out + '.start'):
        return False, name + ': no game started. ' + text
    with open(out) as f:
        got = f.read().splitlines()
    tape = os.path.join(ROOT, 'original', 'Alien Highway.tap')
    want = subprocess.run([host, tape, out + '.start', path], stdout=subprocess.PIPE, text=True).stdout.splitlines()
    for n, (a, b) in enumerate(zip(got, want)):
        if a != b:
            return False, '%s: different at pass %d\n  Next %s\n  here %s' % (name, n, a, b)
    # After the end of a game the Next goes on with the menu.
    n = min(len(got), len(want))
    return n > 100, '%s: %d passes are the same' % (name, n)


with concurrent.futures.ThreadPoolExecutor(3) as pool:
    results = list(pool.map(game, seeds))
for ok, text in results:
    print('ok    ' if ok else 'FAIL  ', text)
sys.exit(not all(ok for ok, _ in results))

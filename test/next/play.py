#!/usr/bin/env python3
"""Plays a scene on the Next and makes a sheet of its pictures, to look at.

usage: play.py [-r] [NAME ...]    -r the release build. All scenes with no name

The sheets are build/test/NAME.png. HIGHWAY_HARNESS is the folder of
pinesy-harness, which starts NextZXOS from a copy of an SD card image.
In download the original is not on the card, so that one needs a network, and a
computer that runs the Next at its real speed.
"""
import concurrent.futures
import os
import subprocess
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
WORK = os.path.join(ROOT, 'build', 'test')
HARNESS = os.environ.get('HIGHWAY_HARNESS') or sys.exit('HIGHWAY_HARNESS is not set: the folder of pinesy-harness')
BUILD = os.path.join(ROOT, 'build', 'release' if '-r' in sys.argv else 'debug')

def place(t, y, energy=21):
    """Pokes that put the player and the Terratron at a place of the road."""
    return ['%s g %d %d' % (t, k, v) for k, v in ((1, y & 255), (2, y >> 8), (11, y + 12 & 255), (12, y + 12 >> 8), (0, 36), (10, 36), (557, energy))]


def full(first, last):
    """Pokes that keep the energy up."""
    return ['%s g 557 21' % (first + n / 2) for n in range(2 * (last - first))]


ZONES = [4, 7, 9, 13, 15, 19, 21, 23, 25, 28, 29]

# Keys (time, key), seconds, times of the pictures, pokes: "TIME VARIABLE OFFSET VALUE"
# With dumps, a fifth part has times to save memory at.
SCENES = {
    'dump': ([(17, '{ENTER}'), (19, '5')], 24, [], [], '17.5 23'),
    'download': ([], 30, [10, 11, 12, 13, 14, 15, 17, 19, 21, 23, 26, 29], []),
    'loading': ([(17.5, '{ENTER}')], 20, [10.6, 11.5, 13, 15, 16, 17, 17.7, 18, 18.3, 18.7, 19.2, 19.8], []),
    'fight': ([(17, '{ENTER}'), (19, '5')] + [(22.5 + n / 4, '{SPACE}') for n in range(48)], 36,
              [n * 3 + 23 + k for n in range(4) for k in (0.9, 1.3, 1.7, 2.1, 2.6)],
              sum((place(22.9 + 3 * n, 176 * z + 24) for n, z in enumerate((8, 14, 23, 27))), []) + full(22, 36)),
    'zones': ([(17, '{ENTER}'), (19, '5')], 45, [22.3] + [24.2 + 2 * n for n in range(len(ZONES))],
              sum((place(23 + 2 * n, 176 * z + 40) for n, z in enumerate(ZONES)), []) + full(22, 45)),
    'end': ([(17, '{ENTER}'), (19, '5')], 64, [24, 27, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 45, 47, 50, 53, 56, 59, 63],
            ['22 g 558 7'] + place(22, 0x1500) + full(22, 40)),
    'start': ([(17, '{ENTER}'), (19, '5')], 28, [15, 16.8, 17.4, 17.8, 18.3, 18.8, 19.6, 20.2, 20.8, 22, 24, 27], []),
}


def run(name, scenes=SCENES, env=None, shots=True):
    keys, seconds, times, pokes, *dumps = scenes[name]
    os.makedirs(WORK, exist_ok=True)
    scn = os.path.join(WORK, name + '.scn')
    lines = ['put %s/AlienHighway.nex /game/game.nex' % BUILD]
    if name != 'download':
        # The harness takes no spaces in a name, so BASIC gives the file its own.
        tape = os.path.join(WORK, 'original.tap')
        with open(os.path.join(ROOT, 'original', 'Alien Highway.tap'), 'rb') as f, open(tape + name, 'wb') as g:
            g.write(f.read())
        lines += ['put %s /game/original.tap' % (tape + name), 'no-network']
    lines.append('autostart .cd "/game"')
    if name != 'download':
        lines.append('autostart MOVE "original.tap" TO "Alien Highway.tap"')
    lines += ['autostart .nexload game.nex', 'keytiming 0.1 0.1 0.1']
    lines += ['key %s %s' % k for k in keys] + ['seconds %s' % seconds, 'timeout 1500']
    if times:
        lines.append('snap ' + ' '.join(map(str, times)))
    with open(scn, 'w') as f:
        f.write('\n'.join(lines) + '\n')
    env = dict(os.environ, HIGHWAY_MAP=os.path.join(BUILD, 'tmp', 'AlienHighway.map'), HIGHWAY_POKES=';'.join(pokes),
               PINESY_HARNESS_PROBE=os.path.join(HERE, 'probe.lua'), HIGHWAY_OUT=os.path.join(WORK, name + '.txt'), HIGHWAY_DUMPS=''.join(dumps), **(env or {}))
    r = subprocess.run([os.path.join(HARNESS, 'run.py'), scn], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    folder = [x.split()[-1] for x in r.stdout.splitlines() if x.startswith('run dir')]
    if not folder:
        return False, name + ': ' + r.stdout[-600:]
    with open(os.path.join(WORK, name + '.log'), 'w') as f:
        f.write(r.stdout)
    if times and os.listdir(os.path.join(folder[0], 'snap')):
        snaps = os.path.join(folder[0], 'snap')
        files = sorted(x for x in os.listdir(snaps) if x.endswith('.png'))
        sheet = Image.new('RGB', (3 * 516, (len(files) + 2) // 3 * 388))
        for n, f in enumerate(files):
            im = Image.open(os.path.join(snaps, f)).convert('RGB').crop((96, 48, 608, 240))
            sheet.paste(im.resize((512, 384), Image.NEAREST), (n % 3 * 516, n // 3 * 388))
        sheet.save(os.path.join(WORK, name + '.png'))
    return r.returncode == 0, '%s: %s' % (name, folder[0])


if __name__ == '__main__':
    names = [a for a in sys.argv[1:] if a != '-r'] or list(SCENES)
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for ok, text in pool.map(run, names):
            print('ok    ' if ok else 'FAIL  ', text)

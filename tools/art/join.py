#!/usr/bin/env python3
"""Joins the packed 8K pages of build/scene/ to two files: data/base.bin has the
ground and the panel, data/late.bin the complex and the ruin. Each starts
with the place of every page, 2 bytes, from the start of the file."""
import glob
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
for name, parts in (('base', (('ground.bin', 5), ('panel.msk', 2))), ('late', (('complex.msk', 5), ('ruin.msk', 5)))):
    count = sum(n for _, n in parts)
    places, body = [], b''
    for part, n in parts:
        pages = sorted(glob.glob(os.path.join(ROOT, 'build', 'pack', part + '.*.zx7')))
        assert len(pages) == n
        for page in pages:
            places.append(2 * count + len(body))
            with open(page, 'rb') as f:
                body += f.read()
    folder = os.path.join(ROOT, 'data')
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, name + '.bin'), 'wb') as f:
        f.write(b''.join(p.to_bytes(2, 'little') for p in places) + body)
    print(name, 2 * count + len(body), 'bytes')

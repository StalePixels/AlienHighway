#!/bin/sh
# Paints every picture again, then makes the palettes, the masks and data/.
# Needs Python with Pillow, Docker, and the original in original/.
set -e
cd "$(dirname "$0")/../.."
for n in tiles sprites loading report scenes ground; do python3 -B "tools/art/$n.py" & done
wait
tools/masks.py palette things art/thing/xd480.png
tools/masks.py palette road art/tiles/low.png
tools/masks.py palette report art/report/screen.png
tools/masks.py palette loading art/loading/screen.png
tools/masks.py make
tools/masks.py check
# 8K pages, each packed by itself.
rm -rf build/pack
mkdir -p build/pack
for n in ground.bin panel.msk complex.msk ruin.msk; do split -b 8192 "build/scene/$n" "build/pack/$n."; done
docker run --rm -v "$PWD:/w" -w /w z88dk/z88dk:latest sh -c 'for f in build/pack/*; do z88dk-zx7 -f $f $f.zx7 >/dev/null & done; wait'
python3 -B tools/art/join.py

#!/bin/sh
# Compares src/rules with the original's code, at each pass of many games.
#   run.sh [PASSES]     needs a C compiler, and the original in original/
cd "$(dirname "$0")/../.."
mkdir -p build/test
cc -O2 -Wall -Wno-deprecated-declarations -Wno-unused-function -DHOST -Isrc -o build/test/compare \
    test/rules/compare.c src/state.c src/rules/state.c src/rules/move.c src/rules/game.c src/rules/take.c || exit 1
for mode in 0 1 2 3; do
    for seed in 1 2 3 4 5 6 7 8; do
        ./build/test/compare "original/Alien Highway.tap" $seed "${1:-3000}" $mode > build/test/rules-$mode-$seed.txt &
    done
    wait
done
bad=0
for f in build/test/rules-?-?.txt; do
    tail -n 1 "$f" | cut -d ';' -f 1
    grep -q DIFFERENT "$f" && bad=1
done
exit $bad

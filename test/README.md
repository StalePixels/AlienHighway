# Tests

`HIGHWAY_HARNESS` is the folder of pinesy-harness, which starts NextZXOS from a copy of an SD card image in MAME. The original must be in `original/`. Python needs Pillow. Build first: `-r` tests the release build, and without it the tests take the debug build.

| Test | Needs | What it does |
|---|---|---|
| `test/rules/run.sh` | a C compiler | plays games with the original's code, in a small Spectrum, and with `src/rules/`, and compares the state at each pass. In mode 0 the keys are random, in 1 the player also jumps along the road, in 2 the game goes to its end and starts again, in 3 the player meets one thing after another |
| `test/next/lockstep.py` | HARNESS, a C compiler | the same rules on the Next and on this computer |
| `test/next/view.py` | HARNESS | sprite memory and Layer 2 with the pictures of `art/`, pixel by pixel |
| `test/next/frames.py` | HARNESS | counts the video frames with no new picture, in the busiest scene |
| `test/next/sound.py` | HARNESS, a C compiler | the levels of two sounds with the times of the original's speaker |
| `test/next/play.py` | HARNESS | makes a sheet of pictures of each scene, to look at |

`tools/masks.py png` makes `art/` again from the masks and the original.

After a change to the rules run `run.sh` and `lockstep.py`, after one to the drawing `view.py` and `frames.py`, and after one to the sound `sound.py`.

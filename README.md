# Alien Highway

The second Highway Encounter, from Vortex Software in 1986, for the ZX Spectrum Next. It is the same game, with the same zones, rules, speed and controls. The pictures have 256 colours, everything that moves is a hardware sprite, and it moves in each video frame.

Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

You need the original game as `Alien Highway.tap`. The program reads its zones, texts and pictures from that file, and has none of them itself. You must own the original or be allowed to use it.

<img src="docs/screenshots/complex.png" width="256" height="192" alt="The Terratron fires at the towers of the industrial complex"> <img src="docs/screenshots/shots.png" width="256" height="192" alt="The Vorton pushes the Terratron, and an alien burns"> <img src="docs/screenshots/risers.png" width="256" height="192" alt="Boxes that rise and fall, between discs, arrows and springs">

## Get the game

The game is on SPUN, the Next's package manager: [Alien Highway Enhancer](https://spun.nextbestnetwork.com/catalogue/c3zeok). On a Next with SPUN:

```
.spun get c3zeok
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/c3zeok/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/alien_highway](https://www.stalepixels.com/dev/spooge/alien_highway/).

## Play

Put `AlienHighway.nex` in a folder on the SD card and start it from the NextZXOS Browser. If `Alien Highway.tap` is not in the same folder, the program downloads it once, over WiFi.

You are the last Vorton. Push the Terratron along the road, through 30 zones, to the industrial complex. On the way it needs parts from seven regeneration stations: push it into each one. You have 20 minutes or so. Each part gives energy too.

Press ENTER at the report. In the menu, 1 to 4 choose the controls and 5 starts.

| | Faster | Slower | Left | Right | Fire |
|---|---|---|---|---|---|
| 1 Keyboard | Q | A | K | L | the lowest row |
| 2 Interface 2 | 9 or 4 | 8 or 3 | 6 or 1 | 7 or 2 | 0 or 5 |
| 3 Kempston | up | down | left | right | fire |
| 4 Protek or AGF | 7 | 6 | 5 | 8 | 0 |

The Vorton goes on by itself, so stop before a wall. The edge of the road costs energy. P stops the game until you press ENTER. G and U together end it.

## Build

You need Docker, git, make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/AlienHighway.nex
make release    build/release/AlienHighway.nex
```

The build does not need the original. The tools for the pictures and the tests do: put `Alien Highway.tap` in `original/`.

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): where everything is in the original, and its rules.
- [gfx/README.md](gfx/README.md): the pictures and their masks.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).

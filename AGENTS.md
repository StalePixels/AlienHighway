# AlienHighway

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/AlienHighway.nex`. `make release` builds `build/release/AlienHighway.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

Read `docs/map.md` first: it has the rules of the original, and the names in the code are those of the map.

| Path | What it is |
|---|---|
| `src/main.c` | the menu, the time, and what the rules ask for |
| `src/sys.c` | main memory: the interrupt, the sound, the keys, the bytes of the original |
| `src/state.c` | the state of the rules, in main memory |
| `src/rules/` | the rules, bank `rules` (16). `move.c` has the meetings, `game.c` the passes, `state.c` the zones, `take.c` the original's tables |
| `src/view/` | bank `view` (17): `road.c` a zone, `things.c` the sprites, `panel.c` the panel and the complex, `scenes.c` the report, the menu and the end, `screen.c` Layer 2 and letters |
| `src/game.h` | the pages above 23, and the calls between the parts |
| `data/` | our own pictures, packed: the ground, and the masks of the panel and the complex. Banks `base` (22) and `late` (23) |
| `tools/map/` | the map: `items.py` writes `map.json` and `gfx/pictures.json`, `check.py` decodes them, `road.py` and `plain.py` draw what the original makes from tables, `dis.py` lists its code to `build/map/` |
| `tools/art/` | the programs that paint. `all.sh` runs them all |

### The rules

`src/rules/` is portable C. It changes the state and never draws. When a pass is over it calls `show_pass`, and `show_event` for the rest. `test/rules/` compares it with the original's code at every pass, so keep the order of all work, and each call of `rnd`.

### Time

`g.ticks` is how long the original takes for a pass, in 256 T-states. `show_pass` in `main.c` moves the things from their last places to the new ones in that time, with a new picture in each video frame.

### The picture

- Layer 2 is 256 x 192, in two screens. A zone is drawn on the hidden one, then shown: the ground, the characters of the zone over it, then pits and flat risers. The panel is on both: `view_panel` draws what changed on the one that shows, and `view_panel_hidden` does the other a frame later.
- A character's index 227 lets the ground show. `tools/art/tiles.py` decides that for each pixel.
- Things are 24 x 24, four patterns of 4 bits. Pattern memory is a cache of 32 pictures. The interrupt sends the attributes, so nothing may upload a pattern while `sprites_ready` is set.
- The original has a thing's mask to the left of its pixels, so `thing/` pictures are 48 wide and the left half of each PNG stays transparent.
- The panel and the complex are packed or drawn by commands in the original. The program makes their bits, unpacks our picture, and XORs the two.
- A Layer 2 screen has six pages. Pages 28 and 29 must keep the places of the files while anything reads the card. All of that is in `view_start`.

### The sound

The original switches its speaker with counted loops. `src/sys.c` adds up the same times to a level for each video line, in a ring. The interrupt writes a frame of levels into the copper's list, and the copper writes one to the DAC at each line.

### Memory windows

MMU2 and MMU3 are windows for Layer 2, pictures and the original's bytes. A function maps the window that it uses and does not put it back. The interrupt uses neither. `pic_get` writes to main memory only, so its record is `pic_now`.

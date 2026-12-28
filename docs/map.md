# Map of the original

`Alien Highway.tap`, a 48K game. `tools/map/map.json` lists every item with its place in the file and its address. `tools/map/items.py` writes it, and `gfx/pictures.json`. Numbers with 0x are addresses of the running game.

## The tape

| Block | Where it loads | What it is |
|---|---|---|
| 1, 2 | | a BASIC program that starts the loader |
| 3, 4 | 0xF966 | the loader |
| 5 | 0x9000 | 18 bytes that the loader reads and nothing uses |
| 6 | 0x4000 | the loading screen, plain |
| 7 | 0x5B00 | the game, 39000 bytes |
| 8 | 0xF358 | the last 176 bytes of the game |

The game starts at 0x87AB. Nothing is packed or scrambled in the file but the panel. The loader leaves bit 7 of the R register set, and the game waits for ever without it.

## The road

The road has 32 zones, each 176 long. A place has `x` across the road, 0 to 0x48, and `y` along it. The zone is `y / 176`, so the first is 1. The screen shows one zone, and it changes when the player goes over its end.

On the screen, with `dy` as `y` less the start of the zone, the left edge of a picture is at `dy - x + 72`, and its lowest row is `134 - (x + dy) / 2`.

The picture of zone n is 48 bytes at 0x61D0 + 48n. Each byte is a strip of characters at 0x5C00, 12 bytes for each strip. The first 24 strips hang from the top of the screen, at columns 0 to 23. They have 12, 12, 11, 11 and so on characters, and the shorter ones show the end of their strip. The other 24 stand on row 17, at columns 8 to 31, and have 1, 1, 2, 2 and so on characters from the start of their strip. Between the two is plain road: characters 1 and 0 in turn. Two lines go across it, from pixel 176, 8 and from pixel 0, 96. Each has ten steps of 8 columns and 4 rows, and the steps show the upper and the lower half of character 2 in turn.

Characters are 8 bytes at 0x6800, and their colours are at 0x7000. The picture does not change with the things on the road, because zones 3 to 11 and 17 to 26 change places and the pictures do not.

Zones 32 to 34 are the end. 32 has the picture of index 32. 33 is the same with the corner of the road at the upper right. 34 is the industrial complex, which commands draw: see `tools/map/plain.py`.

## Things

0x7100 has 240 records of 16 bytes. Bit 7 of byte 15 ends a zone. Bytes that matter on the tape:

| Byte | What |
|---|---|
| 6 | type. Bit 4 makes it another kind |
| 8 | speed, 0 to 4 |
| 10 | the counter that moves its picture |
| 12 | direction, 0 to 7 |
| 13, 14 | `x`, and `y` from the start of the zone |

Direction 0 is along the road to the far end. Each next one turns 45 degrees to the right on the road, and 2 is to a smaller `x`. A step is 2 for each unit of speed, in `x`, in `y`, or half of that in both. The table is at 0x8400: 8 bytes for each of 8 directions at each of 4 speeds, and the first three are the step in `x` and in `y`.

| Type | Name here | What it does |
|---|---|---|
| 0 | player | |
| 1 | shot | |
| 2 | hopper | takes a random direction every 11th pass, and when it meets something |
| 3 | spinner | goes to the player in one pass of five. In the others it turns by one step at times |
| 4 | blob | takes a random direction at each pass, out of a few that change every 15 passes |
| 5 | disc | goes to and fro |
| 6 | arrow | stands still, and costs energy |
| 7 | hourglass | stands still, a wall |
| 8 | riser | a box that goes up and down. The player can stand where it is while it is flat |
| 9 | Terratron | the player pushes it |
| 0x12 | floater | as a hopper, and does not turn by itself |
| 0x13 | hunter | goes to the player |
| 0x15 | part of the Terratron | a regeneration station. There are seven |
| 0x16 | pit | flat, a wall for all but shots |
| 0x17 | spring | a wall |
| 0x18 | canister | a wall. The third shot destroys it |
| 0x19 | gate | cannot be seen. The Terratron removes it, in zone 31 |
| 0x1A | barrel | rolls when the player or a shot pushes it, and gets slower |

A picture is 24 x 24, 144 bytes, from the lowest row. A row has 3 bytes of mask, 1 where the ground shows, and then 3 bytes of pixels. The table at 0x8500 has their addresses. The index in bytes is the thing's first picture, from the pairs at 0x877F, plus its counter. The pairs have the first picture and the row of the table of meetings. For a type with bit 4 they are 22 bytes later.

The counters: one follows the direction of the player, two go 0, 2, 4, 6, 4, 2 and two go 0, 2, 4, 6, 0. One of each pair changes every 4 passes and the other every 3. One goes 0, 2 at each pass.

## A new game

The seed of the random numbers comes from the R register. Then the zones change places 9 to 16 times. Each time, first the nine zones from place 3, and then the ten from place 17: the first stays, and each next one goes to the front or to the end by a random number. The places from the last game stay as they are before that.

Every riser gets a random counter. The player starts at `x` 0x24, `y` 0xE8, with the Terratron in front at 0xF0. A game has 21 units of energy, 14 half bars of time of 1500 passes each, and no parts.

An alien that was in the middle of its explosion when a game ends has no speed in the next one. This fault stays.

## A pass

1. G and U together end the game. P stops it until ENTER.
2. The controls. The speed is 0, 1 or 2. After a change to 1 the next change waits 8 passes. The player turns at most at every second pass. Speed 2 is not possible close behind the Terratron. There are three shots, each lives 15 passes, and there are two passes from one to the next.
3. The counters of the pictures.
4. Every thing moves, in the order of the list: the player, the Terratron, the shots, then the things in reach. Those are the first 44 with a `y` from 176 before the start of the zone to 336 after it.
5. The picture, and the sound.
6. Time.

A thing moves when nothing is closer than 8 to its new place in `x` and in `y`, or when what it meets lets it. `x` past 0x48 is the edge of the road. It costs the player 1 unit of energy in each pass, and it is a wall for others.

`src/rules/move.c` has the table of meetings, a row for each type that moves and a column for each that it meets. The original's is at 0x8600.

- Energy that a type costs is at 0x9A34, from type 2 on: arrows cost 2, for example. The alien is gone after that. A disc turns back, and an arrow stays.
- Tens of points for a shot are at 0x9A39, from type 2 on. A hunter has the fourth.
- When the player goes into the Terratron, it gets speed 1 and the direction of the player. It stops when the player is not within 12 of it. When it meets a wall and the player's direction is a diagonal, it slides along: the table at 0x884A has two directions for each of the player's.
- A part gives 4 units of energy and 1000 points, and a scene of 15 pictures.
- With seven parts, the arrow in the way of the gate in zone 31 is gone.

When the Terratron is at `y` 0x15B8 in zone 31 or later, the computer drives: see `station` in `src/rules/game.c`. After the end each unit of energy, and 50 more, gives 100 points. The game then starts again, and aliens of types 2 to 4, 0x12 and 0x13 are faster by 1, until the next menu.

## Random numbers

`rnd` in `src/rules/state.c`. The menu adds 1 to the seed at each pass. The noise of a sound takes some too: 9 for the player's damage, 8 for a hit, 12 for a canister.

## Time

Nothing but the work itself paces the original. A pass takes about 172000 T-states with up to eight things in view, because it waits when there are fewer. Each thing more takes about 14500, and a sound about 40000 to 90000. `pass_time` in `src/rules/game.c` is a fit to the times of the original's code, with an error of about 5%.

## Controls

| Menu | Faster | Slower | Left | Right | Fire |
|---|---|---|---|---|---|
| 1 | Q | A | K | L | the lowest row |
| 2 | 9 or 4 | 8 or 3 | 6 or 1 | 7 or 2 | 0 or 5 |
| 3, port 0x1F | up | down | left | right | fire |
| 4 | 7 | 6 | 5 | 8 | 0 |

## Sound

All of it is the speaker. One change of it is a loop of 24 T-states, `n` times.

| When | What |
|---|---|
| a shot | 8 times 4 changes, with `n` from 70 up by 6 |
| the player meets a wall | 6 times 5 changes, with `n` from 30 down by 50 |
| damage, and the player's end | 9 bursts of noise, up to 6 changes, `n` from 8 to 256 |
| an alien is hit | 8 bursts, up to 11 changes, `n` to 64 |
| a canister is hit | 12 bursts, up to 3 changes |
| the computer takes over | 40 times 4 changes, with `n` from 30 down by 2 |
| the start and the end of a game, a part | two tones together |

In a pass only the first of these that applies sounds: shot, player, damage, alien, canister, wall. Damage goes on for 3 passes.

## Texts

The font at 0x5B00 has 5 bytes for each letter: 0 to 9 are digits and 17 to 42 are A to Z. A letter is cut out of a block, with a whole row over it and under it. Large letters have each row twice. A line of a text has the address of its first cell, high byte first. A small text then has the high byte of the address of its colours. 0xFF ends a line and 0xFE the text. Messages are 17 bytes each at 0xAD87.

The panel at 0xB42E is 35 rows from row 151: a byte below 0x40 is a number of bytes as they are, 0x40 to 0x7F a number of zeros, and from 0x80 on a number of 0xFF.

The name in the menu is 8 rows of 32 bits at 0xA6CA, with a pad for each bit.

## Not used

- the picture at 0xB8F0
- the text at 0xAA49
- 26 bytes at 0xAFE6, and 2 at 0xAC5D and 0xB3F0

# Tests

They read the original in `original/`.

## test/rules: the rules beside the original

`compare.c` runs the original's own code on a Z80 in C, beside our rules. Both get the same keys and the same random numbers, and after each pass their states must be the same.

- `rules.py [LEVEL ...]`: levels 0 to 20, or all. `PASSES` and `SEEDS` make it longer. Every third run takes the player to other places of the map. The levels with a boss have runs that beat it.
- With `TIMES=1`, `build/test/rules/compare` prints how long the original's passes take, in frames.

## test/sound: the sound beside the original

`sounds.py` plays every tune and effect with both players and compares what the chip gets in each tick.

## test/next: the program on the Next

It starts from NextZXOS in Pinesy, with no sound card. A plan is a Lua file that presses keys and reads variables by their names in the link map.

| Variable | What |
|---|---|
| `PINESY_HARNESS` | the folder of pinesy-harness |
| `PINESY_HARNESS_IMAGES` | a folder for the copies of the SD card |
| `NZS_BUILD` | `release`, or `debug` |

`next.py PLAN ...` runs plans:

- `first`: the start, the title and the first level
- `flow`: the music, new keys, the end of the time, the last life
- `end`: the last boss, the last picture and the title again
- `sound`: what the sound chips get
- `time`: passes and late frames in the level `NZS_LEVEL`. `NZS_60=1` sets 60 Hz
- `look`: a place of a level: `looks.py LEVEL,X,Y,STICK,WAIT ...`. The stick is 16 fire, 8 up, 4 down, 2 right, 1 left
- `shots`: the same for screenshots: `shots.py LEVEL,X,Y,STICK ...`
- `bare`: a card with no original. `run` in `next.py` takes `NZS_BARE` for that, and `NZS_REAL` for the speed of the machine, which the download needs

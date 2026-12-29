# The map of the original

The original is a disk game for the Spectrum 128K, with two sides. This page has its data and its rules. `tools/map/map.json` has the place of every item, and `tools/map/check.py` decodes them all to `build/map/items/`. Addresses are those of the running game.

## The disks

Side A has 9 sectors of 512 bytes on track 0, with the start and the loader. Tracks 1 to 9 have one sector of 6144 bytes each. Their bytes, one track after the other:

| Bytes | Go to |
|---|---|
| 6912 | the loading screen |
| 4096 | bank 1 at 0xC000: the sound, and the disk code |
| 22528 | 0x6000 to 0xB7FF |
| 15872 | 0xC000 to 0xFDFF in bank 0 |
| 2048 | 0xB800 to 0xBFFF, over the loader |
| 3840 | not used |

Nothing is packed or changed.

Side B has a file on each track from 7 on. A track has 9 sectors of 512 bytes with the numbers 177 to 185. The first 14 bytes are 0xAA, a name and spaces. File n is on track n + 8.

| File | Name | Loads to | What |
|---|---|---|---|
| -1 | `M@` | the screen | the last picture, packed |
| 0 to 20 | `MA` to `MU` | 0x6E00, 0x1092 bytes | a level |
| 21 to 26 | `CA` to `CF` | 0x6200, 0xC00 bytes | a set of tiles, for the levels from 0, 4, 8, 12, 17 and 19 on |
| 27 to 30 | `CG` to `CJ` | 0x7E92, 0xD00 bytes, then 0x100 to 0x9AFA | the sprites of a boss |
| 31 | `CK` | the same | the first sprites again |

**The packed picture.** A number of marks, then the marks, then the bytes of a screen. After a byte that is a mark comes how many times it is there. 0 is 256.

## A level

| Address | What |
|---|---|
| 0x6200 | 256 tiles of 8 x 8. Row r of tile t is at 0x6200 + 256 r + t |
| 0x6A00 | the type of each tile, in the low 3 bits |
| 0x6B00 | 192 blocks of 2 x 2 tiles: upper left, upper right, lower left, lower right |
| 0x6E00 | the width and the height in blocks, then the blocks, a row after the other |
| 0x7E02 | the time |
| 0x7E03 | the things: kind, x and y in blocks, what it does or rides. 0xFF ends the list |

Types: 0 air, 1 solid, 2 water, 3 water that falls, 4 a current to the side, 7 deadly. Air and spikes stop nothing. Water stops vehicles only.

The window is 256 x 144 pixels. The map goes on at its other side.

**A fault.** The game finds a row by adding the width as many times as the row says, and 0 means 256. So a thing in the upper 16 pixels of a map meets bytes of the program instead of blocks.

## Things

36 records of 32 bytes at 0x5CB2: 0 is the player, 1 his weapon, the last 10 are shots. `thing_t` in `src/rules/rules.h` has the fields in the same order. x is in steps of 2 pixels and y in pixels. The place is the middle of the foot.

**Sprites.** 6 bytes each at 0x9AFA: the offset of the pixels from 0x7E92, the width in bytes, the height, and where the place is, from the left and from the top. A set dot is dark. In a line, what is before the first dot of the first byte and after the last dot of the last byte shows what is behind.

**Lists.** A thing has the address of a list and a place in it. A number below 0x8C is a sprite, 0 is none. 0xFF starts the list again, 0xFE starts again and mirrors, 0xFD stays. The table at 0xCFE9 has the first list for each kind.

**The box** of a thing is that of its sprite: columns of 8 pixels, and lines. It is cut at the window. Two things meet when their boxes do.

**Order of a pass:** the camera, all things move and get their boxes (from the last to the first), shots hit, the cell under the player, doors, shots, things, the panel, the time.

**Out of view.** Most things do nothing then. After 100 passes they are gone, with who rides them. Doors, cages, plants, crabs and fish stay.

## Time

The main loop waits for nothing. With the drawing a pass takes 3.5 to 5 frames of 1/50 s. The new game takes 4.

The interrupt counts 50 for each unit of the level's time. At 20 units "HURRY UP!" shows for a second and all stands still. At 0 a ghost comes, that flies to the player through everything.

## Random numbers

`h = h + l; hl = hl + 0xABCD; result = h XOR l`, with the number at 0xE12C. The interrupt changes the number too, with what is in a register.

## The player

Lives: 5. One more when the digit of the 10,000s is 5, then 7, 0, 2, 4 and so on.

**Walk.** 2 steps of x in a pass. The first press to a side only turns him. **Jump:** the speed is -20 + 4 and gets 2 more in each pass, to 6 at most. Without the key, the rise ends. He goes on to the side with the speed that he had. **Edge of the window:** he stops at x 4 and 127.

**Weapons.** One key press each 5 passes.

| | Kind | Flies |
|---|---|---|
| arrow | 0x2B | 3 in a pass |
| bomb | 0x2A | falls and lies, then bursts |
| laser | 0x2C | 8 in a pass, through everything |
| boomerang | 0x2D | 4 in a pass, comes back from walls, for 50 passes. Two at a time |

**Water.** The air is 320. It is 1 less in each pass under water and 1 more at the surface, and 4 more on land. At the surface, fire spits water: 3 drops, then he must let go. Types 3 and 4 carry him on.

**Vehicles.** From above, or in a fall, he gets on. When a balloon or a pod is above him while he jumps, he hangs under it. Who was on it is out. Down lets go.

| `act` | Vehicle | Up | Down |
|---|---|---|---|
| 0x18 | pod, he sits in it | flies | falls 4 in a pass |
| 0x19 to 0x1D | balloons and others | flies | falls |
| 0x1E | duck | flies | falls |
| 0x1F | flying saucer with a gun, rows of 8 shots | flies | flies |

A balloon (0x1B) needs 4 hits. Spikes break a vehicle.

**A death.** He starts again where he was, with the time 20 to 45 more, and cannot be hurt for 64 passes. In the last level without its boss, he starts at the start of the level.

## Enemies

`act` is the number in the level's list or in a door's script.

| `act` | What it does |
|---|---|
| 3 | walks, turns at edges but goes down after the player, throws when he is at its height |
| 4 | walks and turns, throws by chance |
| 5, 8, 9 | ride and follow, not nearer than 64 pixels to the side, and throw |
| 6 | walks and jumps, throws a boomerang |
| 7 | rides at a height of 64 over the player, throws a yo-yo |
| 10 | walks, splits in two at the player's height |
| 11 | rides, follows |
| 12 | rides over the player and drops things |
| 13 | rides and shoots rows of 8. A fault: only to the left |
| 14 | walks and jumps, throws by chance |
| 15 | falls, walks, and lets others out |
| 16 | bounces. A fish turns at the edge of the water |
| 17 | flies over and lets go of what it carries |
| 18 | a plant with a tongue. A caught player and the tongue change places in the list |
| 19 | crawls |
| 20 | the ghost |
| 21 | a door |
| 22 | the cage at the end |
| 23 | a gift |
| 32 | what the bird carries |
| 33, 34 | a boss, and its second part |

**Another fault.** When an enemy with `act` 6 is about to throw and the player is not at its height, it writes the time of the shot to the last thing that the program looked at. When that is the player, his next death has no fall. `other` in `src/rules/` keeps this thing.

**Doors.** A place in the level has a script from the table at 0xD20B: how near the player must be, then codes. 0xFB opens, 0xFC closes, 0xFD n waits, 0xFE waits until the player is away and starts again. A number below 0x80 with a kind makes an enemy, to 0xFF.

**Gifts.** An enemy that is shot leaves fruit: 100 to 8,800 points. Every seventh gift is another one, from the 8 kinds at 0xCABE: a weapon, a vehicle that stays in the air, a time without moves, a time without harm, or one that hits everything in view.

**Bosses** are in levels 3, 7, 11 and 20: a whale, a turtle, a doll and a seal. They start when the player touches the cage, at the place in 0xB417. A boss needs 40 hits. It comes from the left in 35 passes, then moves up and down 3 pixels in a pass and turns every 30, and throws.

Points: a hit enemy 100 to 500, one that loses its vehicle 1,000, a shot down in the air 50, a gift 1,000, a boss 1 to 4 times 10,000.

## The texts

A text starts with its column and row. Codes: 0 another place, 1 the ink, 2 the paper, 5 both, 7 go on at an address, 8 the text at an address, 0xFF the end. The letters are at 0xFC00, 8 bytes for each from the space on.

| Address | What |
|---|---|
| 0xD13A | the panel |
| 0xD178, 0xD186 | "GAME OVER", "HURRY UP!" |
| 0xD1A2, 0xD1B7 | the page before a level, the names of the levels, 4 bytes each |
| 0xD656, 0xD65D | the keys of two cheats, as codes, to 0xFF |
| 0xDFBC, 0xDFC1 | the keys: fire, up, down, right, left, and those of the joystick |
| 0xDFC6 | a letter for each code of a key |
| 0xE025, 0xE05B | the pages for the keys and of the title |

The code of a key is 8 times its row and its place in it. The rows are 7F, BF, DF, EF, F7, FB, FD, FE, and the joystick port.

**The cheats.** The first one gives lives without end, and ENTER ends a level. The second gives the laser. CAPS SHIFT with SYMBOL SHIFT ends a game.

**A new game** starts at the first level of the world that the last game reached.

## The sound

`src/game/sound.c` plays it. The player runs 50 times a second.

**A tune** has 7 bytes from 0xC845 on: the ticks for a step, and three lists of patterns.

**A list** has the addresses of patterns. 0 starts it again. 1 and a byte add half tones to what follows. 2, a byte and an address play a pattern so many times.

**A pattern** has notes below 0x80 and commands.

| Byte | What |
|---|---|
| 0x80 | silence |
| 0x81, 0x82, 0x83 | vibrato off, on, on at half the speed |
| 0x84 n m | the tone bends by n in each tick, from tick m on |
| 0x85, 0x86 | the note falls or rises in each step |
| 0x87 | the end of the pattern |
| 0x88 n m | the speed and the depth of the vibrato |
| 0x89 n | half tones for all voices |
| 0x8A, 0x8B, 0x8C | tone, noise, both |
| 0x8D | noise in every second tick |
| 0x8E | the end of the tune |
| 0x8F | the note goes on |
| 0x90, 0x91 | a click of noise at the start of each note, or none |
| 0xB0 to 0xB7 | the ticks for a step, 1 to 8 |
| 0xB8 to 0xCF | a chord: half tones that follow each other in each tick (0xC53A) |
| 0xD0 to 0xDF | the shape of the volume (0xC559), with its speed in the byte before |
| 0xE0 to 0xFF | the length of the notes, 1 to 32 steps |

| Tune | When |
|---|---|
| 0 | a life starts |
| 1 | the game |
| 2 | the end |
| 3 | hurry up |
| 4 | a boss |
| 5 | game over |
| 6 | a cage opens |
| 7 | a death |
| 8, 9, 10 | gifts: no harm, hit all, no moves |
| 11 | one more life |

**An effect** has 17 bytes: the time, the ticks of a step, two periods, the speed of the shape, the mixer, how much the periods change in each tick, which way, how many steps, if the period changes by chance, and the shape of the chip.

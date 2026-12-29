# The New Zealand Story Enhancer

The New Zealand Story of 1989 for the ZX Spectrum, by Choice for Ocean, as a program of its own for the ZX Spectrum Next. It is the same game: the same 21 levels, enemies, bosses, rules, tunes and effects of the 128K disk version. The pictures have 256 colours, each part of New Zealand has a scenery behind it, and everything goes smoothly at 50 or 60 pictures a second. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/seal.png" width="256" height="192" alt="Tiki and the leopard seal in front of snowy mountains"> <img src="docs/screenshots/coast.png" width="256" height="192" alt="Tiki jumps by a wall of blocks at the coast"> <img src="docs/screenshots/cave.png" width="256" height="192" alt="Tiki dives below a waterfall in a cave">

## Get the game

The game is on SPUN, the Next's package manager: [The New Zealand Story Enhancer](https://spun.nextbestnetwork.com/catalogue/29znyo). On a Next with SPUN:

```
.spun get 29znyo
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/29znyo/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/the_new_zealand_story](https://www.stalepixels.com/dev/spooge/the_new_zealand_story/).

## The story

A leopard seal took the kiwis and sells them. Tiki got away. Help him to the cage at the end of each level.

## What you need

- A ZX Spectrum Next, with 1 MB or 2 MB.
- `TheNewZealandStory.nex`.
- The original's two disk files, `The New Zealand Story - Side A.dsk` with 62720 bytes and `The New Zealand Story - Side B.dsk` with 194816 bytes. The program reads its pictures, levels, texts and tunes from them. Put them in the folder of `TheNewZealandStory.nex`. When they are not there and the Next is on a WiFi network, the program downloads them at the first start.

You must own the original or be allowed to use it. It belongs to its owners.

## Controls

| What | Keys |
|---|---|
| left, right | J or 6, L or 7 |
| jump, and up | I or 9 |
| down, and let go | K or 8 |
| fire, and spit water at the surface | SPACE or 0 |
| end the game | CAPS SHIFT with SYMBOL SHIFT |

A Kempston joystick works too. On the title page, K changes the keys and M switches the music.

Tiki rides on what his enemies fly. Fall on a balloon to take it, or jump up to it from below. Under water his air runs out, so come up to breathe. A new game starts in the part of New Zealand where the last one ended.

## Build

You need Docker, git, GNU make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/TheNewZealandStory.nex
make release    build/release/TheNewZealandStory.nex
```

The build does not need the original. The tools for the pictures, the map and the tests read it in `original/`, which git ignores. The programs that paint need Pillow and NumPy.

## More

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): the original, its data and its rules.
- [gfx/README.md](gfx/README.md): pictures and masks. [tools/art/README.md](tools/art/README.md): the programs that paint them.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).

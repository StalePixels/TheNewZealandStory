# TheNewZealandStory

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
- `make` builds `build/debug/TheNewZealandStory.nex`. `make release` builds `build/release/TheNewZealandStory.nex`,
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

`docs/map.md` has the original's data and rules. Read it before you change `src/rules/` or `src/acts/`.

| Path | What it is |
|---|---|
| `src/flow/` | bank `flow`, 18: the title, the levels, the lives and the end (`flow.c`), and the load at the start (`load.c`) |
| `src/game/` | main memory: the state (`things.c`, `state.c`), the interrupt, keys and time (`machine.c`), the sound (`sound.c`), the ways to the banks (`ways.c`) |
| `src/rules/` | bank `rules`, 16, at 0xC000: the pass, the enemies, the cells of the map |
| `src/acts/` | bank `acts`, 19, at 0x0000: the player, the shots, doors and bosses |
| `src/view/` | bank `view`, 17: the map, things, letters, panel and scenery. It reads the state |
| `data/` | our sceneries and the colours of the last picture, in the banks `scene1` to `scene4` |
| `tools/art/` | the programs that paint |
| `tools/map/` | the map of the original. `tables.py` writes `gfx/pictures.json`, `items.py` writes `map.json`, `check.py` checks it |

`src/game/pages.h` has the plan of the RAM. Everything loads at the start, and the card is not needed after that. In play, 0x0000 to 0x3FFF is for pages that come and go, 0x4000 has the pictures that wait, and 0x6000 the level at the original's addresses. `ORIG()` and `TAB()` read the original.

**The rules are in two banks at the same time.** `rules()` puts `acts` at 0x0000 and calls the bank at 0xC000, and each calls the other directly. A function that they call and that changes the slots 0 and 1 puts them back. `sp.py audit` reports these calls, and they are right.

**Time.** A pass of the rules is 4 steps of 1/50 s, or 24 parts. A frame is 6 parts, or 5 at 60 Hz, so both have the same speed. `V_FRAME` makes a picture between the last two passes.

**Pictures ahead.** A picture is two scrolls and the bytes of the sprites. The view puts them in a queue, and the interrupt shows one in each frame. Three can wait, so a pass can take longer than a frame.

**The layers.** Layer 2 is 320 x 256 and holds the map around the camera, each pixel at its place modulo 320 and 256. A pass draws only the tiles that come in. Air is transparent. Behind it, the tilemap has the scenery, with a scroll of its own. The copper changes that scroll for the panel, which has the last 6 rows. The letters of the texts and the panel are tiles 176 to 255.

**Things.** The start cuts each picture into 4-bit patterns. Pattern RAM is a cache of 122, and 6 more have the words over the game. A picture has one row of 16 colours. A boss's sprites take the numbers 20 to 42, as in the original.

**Sound.** The tune has the first chip, the effects the second. `tune()` returns when the interrupt has started the tune.

### Rules for a change

- `src/rules/`, `src/acts/`, `src/game/things.c` and `src/game/sound.c` also compile on a computer with `-DHOST`, for the tests. Keep the Next out of them.
- A change in the rules must stay equal to the original: run `test/rules/rules.py`. One in the sound: `test/sound/sounds.py`.
- The order in which the rules ask for `rnd()` is part of the game.
- Faults of the original that a player can see stay, with a comment.
- A variable in a bank has no starting value in the NEX. Constants are right.
- The interrupt writes to port 0x303B. A pattern goes to the sprites with interrupts off.
- After a change of a program in `tools/art/`, make the palette and the masks again (`tools/art/README.md`).
- `make` does not compare the pages of the banks with those in `gfx/pictures.json`. Compare them with `src/game/pages.h`.

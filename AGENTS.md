# Thunderbirds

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
- `make` builds `build/debug/Thunderbirds.nex`. `make release` builds `build/release/Thunderbirds.nex`,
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

## How this game works

| Folder | Where it runs | What |
|---|---|---|
| `src/main.c`, `src/game/` | main memory | the loop, the loads, keys, time, the interrupt, `og()` for a byte of the original |
| `src/rules/` | `state.c`, `who.c`, `pass.c` in main memory, `m1.c` and `m2.c` in bank `rules`, `m3.c` and `m4.c` in bank `late`. Each bank starts its own missions: `begin_early`, `begin_late` | the rules. They change the state and never the screen |
| `src/view/`, `src/paint/` | bank `view` | the picture. It reads the state |
| `src/beep/` | page `beep` | the interrupt's sound: the tune, and the effects in the copper's list |
| `src/late/effects.c` | bank `late` | makes the effects as samples, before a mission |
| `tools/map/` | | the map of the original. `tables.py` writes `gfx/pictures.json`, `check.py` checks `map.json` |
| `tools/art/` | | `paint.py` paints all pictures, `all.sh` also makes the palettes and masks |

`src/game/game.h` has the plan of the RAM. `docs/map.md` has the original's data and rules.

**Loads.** A mission loads from the card when the player chooses it: its screen, then its program and its pictures. All four use the same pages. `card_begin` puts the ROM and page 10 back for a read.

**Low memory.** While the game runs, 0x0000 is a page of pictures, 0x2000 a page of the drawing and 0x4000 a page of the original. The interrupt uses 0x6000 and puts it back.

**Time.** A pass of the rules is 3 steps of 1/50 s. The interrupt counts time in 1/300 s, so 60 Hz has the same speed. `view_pass` shows the pass: every thing goes from its old place to its new one, in each frame.

**Room.** `room_paint` draws the clean room in pages 73 to 76, one character of a block at a time. Its two inner loops are assembly, with the C for a computer beside them. The old room stays on the screen until the new one is ready. `dress.c` adds what can change, such as doors, there. `room_show` copies a rectangle to the screen.

**Colours.** The room has 64 indexes. Index + 64 is the same colour under water, and index + 128 the same colour in front of the sprites. The panel has the second palette of Layer 2, and the copper changes between them at line 87. The sprites have a palette of their own. Index 227 is transparent.

**Sprites.** `things` has the six things of a pass. Each has 4 patterns of 16 x 16 in 256 colours, and new ones only when its picture changes. The palette offset of a thing is its owner's, but an item always has its own colours.

### Rules for a change

- `src/rules/`, `src/paint/` and `src/beep/tune.c` also compile on a computer, for the tests. Keep the Next out of them.
- The order in which the rules call `chance()` is part of the game. So is `rumble` for effect 22, and the numbers that `room_enter` takes for the picture.
- Faults of the original that a player can see stay, with a comment.
- A variable in a bank has no starting value in the NEX. Set it before its first use.
- Nothing that the interrupt uses can be in bank `view`, `rules` or `late`.
- `make` does not compare the pages of the banks with those in `gfx/pictures.json`. Compare them with `src/game/game.h`.
- `far` is a word of the compiler. Do not use it as a name.
- Run the test that covers the change: `test/README.md`.

# Tests

All of them need the original in `original/`, Python 3.9 or later and a C compiler (`cc`). Their output goes to `build/test/`. `python3 tools/map/disk.py` writes the files of both disks to `build/map/`, and the tests run it when they miss one.

| Test | What it checks |
|---|---|
| `rules/build.sh`, then `rules/many.sh MISSION [CASES [PASSES]]` | The rules of a mission beside the original's own code, which runs in a small Z80. Each case puts both characters in a room, with items and keys by a formula. After each pass the state must be equal: characters, sprites, items, clock, random numbers and the mission's variables. Every second case starts at a puzzle |
| `rules/cover.sh MISSION [CASES [PASSES]]` | The same, and it lists the lines of the rules that no case reached. It needs LLVM's coverage tools |
| `tune/compare.c FILE INTERRUPTS` | The AY registers after each interrupt, against the original's player |
| `paint/rooms.py [MISSION ...]` | Which pixels each block of each room covers, and which are in front. It writes a sheet of all rooms. It needs Pillow and the PNGs in `art/` |
| `effects/build.sh ROM` | The samples of all sound effects against the speaker of the original's routines: length and level. `ROM` is the 16K of 48K BASIC |
| `next/title.py RUN` | The loading screen in Layer 2 against the original, for a loading screen with no mask |
| `next/run.sh NAME SECONDS [BUILD]` | Starts the program on the Next from NextZXOS on a copy of the SD card. `next/play.lua` reads its variables and presses keys, and `next/start.lua` goes from the title into a mission. `next/walk.lua` is a short walk |
| `next/replay.py [MISSION [SECONDS [BUILD]]]` | The rules on the Next against the rules on this computer: `next/record.lua` presses keys by a formula and moves the characters to other rooms, and the state after each pass must be equal. The compiler has faults, so the other tests do not prove this |
| `next/memory.py [MISSION [SECONDS [BUILD [SEED]]]]` | What the hardware has while the mission plays: sprite attributes and patterns against the state and the PNGs in `art/`, the palettes against `gfx/palettes/`, and Layer 2 against the room. `TB_DARK=1` is mission 1 without a light |

These are steps for `next/run.sh`, in `$TB_STEPS`: `walk.lua` a short walk, `tour.lua` rooms of a list, `ends.lua` the ends of a mission, `smooth.lua` the frames of each picture, `costs.lua` the time of a pass, `speed.lua` the passes in a second, at 60 Hz with `TB_60=1`.

`BUILD` is `release` or `debug`.

## What the tests on the Next need

| Variable | What |
|---|---|
| `PINESY_HARNESS` | the folder of pinesy-harness, which starts the Next from a copy of an SD card |
| `PINESY_HARNESS_IMAGES` | a folder for the copies of the SD card |

A test that misses one of them stops and names it. These are for a choice:

| Variable | What |
|---|---|
| `TB_NET` | 1: the originals are not on the card, so the program downloads them, at real speed. 0: they are not there and there is no network, so the program must name them |
| `TB_MISSION` | the mission for `start.lua` |
| `TB_TIMEOUT` | the longest time of a run, in seconds |

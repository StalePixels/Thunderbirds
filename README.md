# Thunderbirds Enhancer

Thunderbirds of 1989 for the ZX Spectrum, by Teque Software for Grandslam, as a program of its own for the ZX Spectrum Next. It is the same game: the same four missions, rooms, rules, passwords, messages and music as the Spectrum +3 version. The pictures have 256 colours, and the people and things move smoothly at 50 or 60 pictures a second. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/sub-crash.png" width="256" height="192" alt="Alan beside Thunderbird 4 in the submarine"> <img src="docs/screenshots/mine-rescue.png" width="256" height="192" alt="Alan and Brains at the start of the mine"> <img src="docs/screenshots/title.png" width="256" height="192" alt="The title of the game">

1. **Mine Rescue**: Alan and Brains must find the way out of a mine that fills with water.
2. **Sub Crash**: Alan and Gordon pump a submarine dry and shut its reactor down.
3. **Bank Job**: Lady Penelope and Parker get secret papers out of a bank.
4. **Evil Hood**: Scott and Virgil stop a missile and take a film back.

Each mission needs both of its characters. Many things work only when one of them helps the other.

## Get the game

The game is on SPUN, the Next's package manager: [Thunderbirds Enhancer](https://spun.nextbestnetwork.com/catalogue/vl1f1e). On a Next with SPUN:

```
.spun get vl1f1e
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/vl1f1e/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/thunderbirds](https://www.stalepixels.com/dev/spooge/thunderbirds/).

## What is different from the original

- One title has all four missions. The original has two titles, one on each side of the disk.
- CAPS SHIFT and SPACE leads back to the title.
- A new room is there in about a third of a second. The original needs almost a second.
- People and things move on every frame, in colours of their own.

## What you need

- A ZX Spectrum Next, with 1 MB or 2 MB.
- `Thunderbirds.nex`.
- The two sides of the original disk, `Thunderbirds - Side A.dsk` and `Thunderbirds - Side B.dsk`, 194816 bytes each. Missions 1 and 2 are on side A, missions 3 and 4 on side B. Put both in the folder of `Thunderbirds.nex`. When they are not there and the Next is on a WiFi network, the program downloads them at the first start.

You must own the original or be allowed to use it. It belongs to its owners.

## Controls

The title takes the number of a mission, 1 to 4. Fire goes on from the picture of the mission. Then choose the controls with 1, 2 or 3.

| What | Keys | Interface 2 |
|---|---|---|
| left, right | Z, X | 6, 7 |
| up, down | O, K | 9, 8 |
| fire: use the chosen item | ENTER | 0 |

A Kempston joystick in the first port is the third choice.

| Key | What it does |
|---|---|
| SPACE | change to the other character |
| 1, 2 | choose the left or the right item |
| H | tell what the character has |
| down, away from a ladder | pick up or put down |
| up, at a door | go through it |
| CAPS SHIFT and P | pause. P goes on |
| CAPS SHIFT and M | music on and off |
| CAPS SHIFT and Q | start the mission again |
| CAPS SHIFT and SPACE | back to the title |

Missions 2, 3 and 4 ask for a password. You get it when you complete the mission before. CAPS SHIFT and 0 deletes a letter.

Before a mission each character takes two items from a wheel, with left, right and fire.

## Build

You need Docker, git, GNU make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/Thunderbirds.nex
make release    build/release/Thunderbirds.nex
```

The build does not need the original. The tools for the pictures, the map and the tests read it in `original/`, which git ignores.

## More

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): the original, its data and its rules.
- [gfx/README.md](gfx/README.md): pictures and masks.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).

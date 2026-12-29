# The map of the original

Where each thing is on the two disks, how to decode it, and how the game uses it. Addresses are those of the running game. A mission is a program of its own, so an address belongs to one mission.

## The disks

Both sides are plain +3DOS disks: 40 tracks of 9 sectors of 512 bytes, one reserved track, blocks of 1K, 64 directory entries. Each file has a +3DOS header of 128 bytes. Nothing is packed or scrambled. `tools/map/disk.py` gives the bytes of a file with the place of each one in the `.dsk`.

| File | Side | Loads at | What |
|---|---|---|---|
| `DISK` | both | BASIC | the start: shows the title, waits for a mission key, runs `THn` |
| `PLUS3SCR`, `PLUS3SCB` | A, B | screen | the title with the keys of the two missions of that side |
| `TH1` to `TH4` | 1, 2 on A, 3, 4 on B | BASIC | loads the mission screen, the music and the mission |
| `L1SCR` to `L4SCR` | same | screen | the mission screen. Its top 88 lines are the panel of the game |
| `MUSIC` | both, the same | bank 6, 0xC000 | the tune and its player for the AY. Start at 0xC421, one call of 0xC00C for each interrupt |
| `MOVEPLAY` | both | 0x6000 | moves the music to bank 6 |
| `TBIRDS1` to `TBIRDS4` | same | 0x6000, 40960 bytes | the missions. Start at 0x6080 |

A key 1 or 2 on side A and 3 or 4 on side B chooses the mission. Directory entries that were deleted, and the space that belongs to no file, hold older versions. No code uses them.

## The picture

The panel is in lines 0 to 87. The play area is lines 88 to 183, 256 by 96 pixels, 12 rows of colour cells. The last row of characters, 184 to 191, is the ground: each of its 32 cells is one of 4 characters, chosen at random, in red.

A room is drawn in memory at 0xE000 (pixels, 32 bytes for a line) and 0xF000 (0 where the front layer hides the sprites), then copied to the screen in each pass.

### Rooms

| | Mission 1 | Mission 2 | Mission 3 | Mission 4 |
|---|---|---|---|---|
| Rooms | 69 | 46 | 38 | 36 |
| Table of rooms | 0x61D8 | 0x6298 | 0x6298 | 0x6298 |
| Lists of blocks | 0x6278 | 0x6338 | 0x6338 | 0x6338 |
| Blocks | 0x8072 | 0x7F34 | 0x7678 | 0x790E |
| Characters, first set | 0x7072 | 0x6F34 | 0x6BF8 | 0x6B0E |
| Characters, second set | 0x7872 | 0x7734 | 0x7078 | 0x710E |
| Colours, first set | 0x9072 | 0x87EC | 0x7ED0 | 0x820E |
| Colours, second set | 0x9172 | 0x88EC | 0x7FD0 | 0x830E |
| Exits | 0xA027 | 0x92C5 | 0x8B03 | 0x8E1D |
| Kind of room | 0xC7D6 | 0xC7A4 | 0xBE7D | 0xC490 |
| Ladders, index | 0xC4AC | 0xB60B | 0xACD9 | 0xB2EB |
| Ladders | 0xC425 | 0xB5E1 | 0xAC91 | 0xB2B5 |
| Items at the start | 0xC7BC | 0xC794 | 0xBE6B | 0xC47E |
| Start of the clock | 99 | 50 | 45 | 25 |

- **Table of rooms**: one word for each room, the offset of its list. The list ends where the next one starts. Its length is counted in one byte, and 68 blocks mean 25: that is room 0, the last entry. Room `r` uses entry `r` - 1, and room 0 uses entry (number of rooms) - 1.
- **List**: 2 bytes for each block. The first is the place: bits 0 to 4 the column of characters, bits 5 to 7 the row, in steps of 2 characters. The second is the number of the block.
- **Block**: 16 characters, 4 by 4, row by row. Numbers below 0xC0 are the back layer. Numbers from 0xC0 are the front layer, and block `n` - 0xC0 is their shape. Numbers 0x60 to 0xBF use the second set of characters and colours. Character 0 leaves the colour as it is.
- **Order**: all blocks of the back layer, then all of the front layer, each in the order of the list.
- **Outline**: a pixel of a block covers what is under it when it or one of its 8 neighbours in the block is set. So every shape has an edge of one black pixel.
- **Colours**: the back layer takes ink and bright. The front layer takes paper too. A cell with no block has bright cyan ink.
- **Background**: a noise of single pixels on every fourth line. Each byte is a random number AND 0x22. After each group of 4 lines one more random number goes by. The noise starts at the second byte of the first line, but in mission 3 at the first. The seed is the room number + 1 in all four bytes, so a room always looks the same.

### Exits and ladders

An exit entry has 4 bytes: up, down, left, right. Bit 7 set is no exit.

A ladder has 3 bytes: the column, then the top in the high and the bottom in the low 4 bits (top = high * 8 + 23, bottom = low * 8 + 23), then its flags. Flag bit 0: the ladder goes on in the room below. Bit 1: it goes on in the room above.

### The bodies

Two characters are in the game at all times, each in a room of its own. The player moves one and changes to the other with SPACE.

| | Mission 1 | Mission 2 | Mission 3 | Mission 4 |
|---|---|---|---|---|
| Characters | Alan, Brains | Alan, Gordon | Lady Penelope, Parker | Scott, Virgil |
| 24x24 pictures | 0xB125, 50 | 0xA409, 41 | 0x9B89, 47 | 0x9F8D, 49 |
| 16x16 pictures | 0xBF35, 25 | 0xAF91, 36 | 0xA8C1, 21 | 0xAD55, 33 |
| Items | 0xC255 | 0xB411 | 0xAB61 | 0xB175 |
| Frames | 0x6098 | 0x6098 | 0x6098 | 0x6098 |

- 24x24 is a body and 16x16 a head. Pictures are in columns of 8 pixels: 3 columns of 24 bytes, or 2 of 16. There is no mask: the picture covers its set pixels and one pixel left and right of them. In mission 2 the lever of a torpedo comes after the items: pictures 9 and 10 there, up and pulled.
- A frame has 4 bytes: the head, the body, and the place of the head from the body, x and y. Frames 0 to 43 belong to the second character, and frames from 44 to the first one.
- Bit 7 of a frame number turns the picture left to right. The head then goes to 8 - x.
- Body 0x7F is nothing.
- An item is 16x16 in 2 columns of 16 bytes. Its colour comes from a table of one byte for each item.

## The rules that all missions have

### Time

The main loop has no wait. A pass takes as long as its work: about 3 interrupts of 1/50 s in all missions. A pass that draws a room takes about 45. The interrupt, 50 times a second, plays the music and moves the message line by one pixel.

### Controls

| | Up | Down | Left | Right | Fire |
|---|---|---|---|---|---|
| Keys | O | K | Z | X | ENTER |
| Interface 2 | 9 | 8 | 6 | 7 | 0 |
| Kempston | up | down | left | right | fire |

Left with right, or up with down, is no movement at all.

| Key | What it does |
|---|---|
| SPACE | change the character, when the other one is alive |
| 1 / 2 | choose the left or the right item of the character |
| H | say what the character has |
| CAPS SHIFT and P | pause. P goes on |
| CAPS SHIFT and Q | start the mission again |
| CAPS SHIFT and M | tune on and off |

### A character

A character has: in control, alive, state, frame, place, step of its walk, step of its action, room, two items with the one chosen, and health.

| State | What |
|---|---|
| 0 | dead or in danger, and does nothing |
| 1 | stands and walks |
| 3 | on a ladder |
| 15 | looks around. While standing, a pass goes to it with 7 chances in 256 |
| 16 | picks up or puts down |
| others | actions of one mission |

**Walking** has 6 frames with steps of 4 pixels. At x 232 and more the character goes to the room on the right, at x 6. Below x 4 it goes to the left, at x 230. With no exit it stops at x 216 and more, and below 16.

**Ladders**: the character is on one when its x + 16 is inside the 16 pixels of the ladder. The x then becomes column * 8 - 12. A step is 2 pixels, with 4 frames. Above y 4 it goes to the room above at y 124, and below y 124 to the room below at y 4.

**Items**: a character has 2, a room at most 4. Down, away from a ladder, starts state 16. It changes the chosen item for one that is within 8 pixels of the character's hand. With no item there, it puts the chosen one down, when the room has fewer than 4 and the character is not at the edge. An item in the list has 2 bytes: its number in the high 4 bits with its place in steps of 16 pixels, then its room.

**Health and time**: each character has a health of 191 at the start. The panel shows one line for each 8. The clock counts down from its start value. A turn of the clock hand has 16 passes, and a unit of the clock has 20 turns. When the clock is 0 the mission is lost.

**The end of a mission**: 1 a character is dead, 2 the mission is won, 3 the time is over. A message line says it, and fire starts the mission again.

### Random numbers

32 bits. Each call moves them left by one bit. When the bit that goes out is 0, the number is changed with XOR 0x1D872B41. The result is the low byte. A change of room sets all four bytes to the room number + 1.

### Before a mission

The control menu has keys 1 to 3. Then missions 2, 3 and 4 ask for a password of 8 letters. CAPS SHIFT and 0 deletes a letter. A wrong one goes back to the menu. Then each character takes 2 items from a wheel of 6, turned with left and right, 36 positions in all. An item is taken when it is at the front.

### Messages

A table of words, one for each message, that ends with a 0 byte. The line is 18 characters wide, in lines 56 to 63 from x 16, in the ROM's font with the lower half drawn 2 pixels wide.

| | Mission 1 | Mission 2 | Mission 3 | Mission 4 |
|---|---|---|---|---|
| Table | 0xA870 | 0x9AB2 | 0x92D0 | 0x95E2 |

A message from the game stops the answer to "what do I have". A sound effect has a number in steps of 2, and the game stands still while it plays.

### The monitors

Two small faces in the panel show how the characters are. A face rolls in at the start, in 23 steps. Below a health of 50 there is static over it, which takes 72 random numbers in each pass. Without health, the picture closes to a white bar in 11 steps, then goes black.

## Mission 1: mine rescue

Alan starts in room 0 and Brains in room 67. The mission is won when Brains is at the exit, in room 67 left of x 64, after Alan went up with the claw.

| Kind | Rooms | What |
|---|---|---|
| 0x02 | 25 | the cart. It is dark here |
| 0x04, 0x06, 0x08 | 18, 30, 31 | the ride between the two shafts, 100 passes in room 30 |
| 0x0C | 40, 41 | rocks with dynamite. One character with plunger and fuse blows them up |
| 0x0E | 49 | the water pump. The spanner starts it |
| 0x16 | 19 to 21, 32, 60, 62 to 64 | falling stones |
| 0x18 | 28 | a floor that breaks at x 168 |
| 0x1A | 23, 24, 42 to 44 | dark |
| 0x1C | 50 to 54, 56 | the lift, jammed until the hammer |
| 0x1E | 6, 22, 36 | holes in the floor, and the claw in room 36 |
| 0x20 | 34 | the laser drill, with cable |
| 0x22 | 67 | the exit |

- **Dark**: without torch or lamp, the one in control loses 1 health in each pass, and the room shows in one colour. The light of the other one helps the eyes when both are in the room.
- **Water**: a level in lines, over all rooms. It rises by 1 every 4 passes, and falls by 1 with the pump on. A room's height is 104 times the row of the room. A character in deep water swims, and loses 2 health in each pass. In a full room it drowns.
- **Cart**: with the grease gun it runs 20 times faster. Fire pushes it to the left, through 3 rooms, to close the hole in room 22.
- **Hole in room 6**: the ladder closes it for 3 crossings. A fall costs 40 health.
- **Stones**: one at a time, after 4 to 31 passes, faster and faster. A hit costs 10 in each pass.
- **Lift**: between rooms 50 and 56, but not 55. It waits 100 passes at each floor.
- **Claw**: Alan stops at x 96 and Brains at x 136. When both are there, Brains calls and Alan goes up. From then on only Brains is left, and that is right.

A fault that a player can see: when the one in control has no light and the other one has, in the same room, the original draws the room again in every pass.

## Mission 2: sub crash

Both start in room 3. Won: the reactor is off, the water is pumped out, and the one in control is in room 3 near x 144.

| Kind | Rooms | What |
|---|---|---|
| 0x24 | 43 | the shark. The spray sends it away. Without the spray it takes the aqua lung |
| 0x26 | 0 | a sailor, who gives the blue card and goes |
| 0x28 | 27 | the reactor's radiation: 1 health in each pass without pills |
| 0x2A | 15 to 18, 28 to 33 | a valve with a wheel |
| 0x2C | 26 | the control desk with two locks |
| 0x2E | 3 | Thunderbird 4, the exit |
| 0x30, 0x32 | 14, 41 | a torpedo each |
| 0x34 | the others | nothing of its own |
| 0x36 | 45 | the fish that has the yellow card |
| 0x38 | 42 | the way out for a diver |

- **Water**: each room has a level from 0 to 104. Rooms with open doors between them are one section, and their valves decide together: more open than closed ones pump it out, else it fills. The level moves by 1 in each pass, and stops at 1 or 104. A room with 48 or more needs the aqua lung.
- **Doors**: fire within 8 pixels opens or closes one, in 7 passes. Not while the water of its section moves, and not when the levels of the two rooms differ.
- **Radiation**: every 32 passes both characters lose 1 health, until they take a pill.
- **Desk**: a card at x 20 and one at x 176, both within 50 passes, shut the reactor down. Blue or credit card left, yellow card right. The red card starts the missile, and the mission is lost.

## Mission 3: bank job

Lady Penelope and Parker start in room 0. Won when one of them has the papers.

| Kind | Rooms | What |
|---|---|---|
| 0x3A | 1 | the guard at the door. Lady Penelope's hair spray puts him to sleep. Else the mission is over |
| 0x3C | 8 | nine filing cabinets. One has a key |
| 0x3E | 10 to 12, 14, 15, 18 | the lift |
| 0x40 | 17 | the laser |
| 0x42 | 22 to 25, 37 | a guard who walks through these rooms |
| 0x44 | 20, 21 | the safe. Explosive or stethoscope opens it |
| 0x46 | 34 to 36 | a rat, 10 health for a bite |
| 0x48, 0x4A | 28, 31 and 29, 32 | 6 switches that move a wall in another room |
| 0x4C | 30 | the vault with 4 locks. Each takes a key |
| 0x4E | 4, 7 | the stairs |

- **Cabinets**: one character holds a drawer open at one place, and the other looks into it at the place that belongs to it.
- **Lift**: Parker pushes the trolley with the gold into it. Without the trolley in it, it does not go down from room 11.
- **Laser**: it flies up and down through the room. A mouse that runs to the left end switches it.
- **Explosive**: 200 passes, then the safe is open. Whoever is in room 20 then is dead.
- **Switches**: the first one of the 6 that is wrong says where the wall is.
- **Mouse**: it runs in the room until somebody with a free hand walks over it.

## Mission 4: the Hood

Scott starts in room 2 and Virgil in room 6. Won when the rocket is out of order and somebody has the film.

| Kind | Rooms | What |
|---|---|---|
| 0x50 | 4 | the piano. Key, then music: it goes down to room 10, with whoever is at it |
| 0x52 | 0 | the desk with two drawers. One shows what is hidden here, the other kills |
| 0x54 | 8 to 12 | the guard. The pistol stops him, and so does superglue on the floor |
| 0x56 | 14 | a laser with 3 sensors. A shot at each switches it off |
| 0x58 | 35 | the lever for the gates in rooms 19 and 23 |
| 0x5A | 20 | the lever for the bridge in room 19 |
| 0x5C, 0x60 | 17 to 19, 21 to 23, 25 to 34 | the Hood's man walks and climbs here |
| 0x5E | 24 | the launch lever. The missile goes up 20 passes later, and the mission is lost |

- **The Hood's man** sees everybody without the shades, from x 32 to 215, and takes 1 health in each pass.
- **Rocket**: the limpet mine at x 32 in room 19, with the bridge down.
- **Superglue**: in rooms 0 to 7 and from 13 on, the one who laid it cannot pick anything up any more.
- **Pistol**: one shot in 50 passes. It is empty after it hit the guard or the third sensor.

## The tune

`MUSIC` runs at 0xC000 in bank 6. Its player starts at 0xC421 and has a step at 0xC00C for each interrupt. Both sides have the same file. When the song ends it starts again.

| Address | What |
|---|---|
| 0xC041 | the period of each note, 2 bytes |
| 0xCB29 | the start of the sequence of each of the 3 channels |
| 0xCAF3, 0xCB0E | the low and the high byte of the address of each part |
| 0xCB82 | the sounds, 10 bytes each |
| 0xCBA2 | the ornaments, 8 bytes each |

- **Sequence**: a byte below 0x80 plays that part. 0x80 to 0xBF: play the next part that many times. 0xC0 to 0xC7: the number of a sound comes after it, for one of 8 places that parts use. 0xFE: move all notes by the byte after it. 0xFF: the end.
- **Part**: a byte below 0x7E is a note, and its length comes after it. The note goes up by 12 and by what 0xFE said. 0x7E: a period of 2 bytes, then the length. 0x7F: no new note for a length. 0x80 to 0x87: the sound from that place. 0x88 to 0xBF: an ornament, in the low 4 bits. 0xFF: the end. A part can name the next ornament while a note plays, and the note keeps its own.
- **Sound**: how fast the level rises, how fast it falls, the level that stays, how fast it falls at the end, the top level, the delay of the wave, its length, its step in 2 bytes, then bits: 0 tone, 1 noise, 2 the AY's own envelope. A level counts to 0x7F, and the AY gets its high 4 bits.
- **Ornament**: bits 0 to 2 of the first byte say how many notes come after the first one, and bits 3 to 5 the length of the first one. Each other byte has a length in bits 0 to 2, and how far the note goes up in bits 3 to 7. When the first byte has bit 7 it starts again.

## The effects

A table of words has the code of each effect. The number that the rules use is the place in that table, so numbers go in steps of 2.

| | Mission 1 | Mission 2 | Mission 3 | Mission 4 |
|---|---|---|---|---|
| Table | 0xD7AE, 12 | 0xD9CD, 13 | 0xD1E8, 8 | 0xD481, 11 |

A pulse of length `b` holds the speaker for 21 * `b` T-states, then switches it back for the same time.

| Number | Pattern |
|---|---|
| 0 | noise: bit 4 of bytes of the ROM from 0, one in 57 T-states. 1000 of them in missions 1 and 2, 4000 in 3, 2000 in 4 |
| 2 | pulses from 128 down to 64, by 2 |
| 4 | pulses from 1 up to 255 |
| 6 | 25 pulses of 100, then 50 of 50 |
| 8 | pulses from 48 down to 1, then from 1 up to 63 |
| 10 | pulses from a random length down to 1. In mission 4: noise from its own memory, then pulses from 1 up to 63 |
| 12 | pulses from 1 up to 31, to 7 in mission 2, to 15 in mission 4 |
| 14 | 8 pulses for each length in a list |
| 16 | a crackle from the ROM and a pattern of bits |
| 18 | a warble. In mission 4: 500 bytes of the noise of effect 0 |
| 20 | noise from the ROM at 0x0080, slow. In mission 4: 255 bytes of the noise of effect 0 |
| 22 | a rumble from one of 4 random places, in missions 1 and 2 |
| 24 | a door, in mission 2, only while it moves |

## What is in no item

`tools/map/check.py` lists these. Most of the bytes are 0: work space of the running game.

- 0x6000 to 0x607F of each mission: a piece of a picture that no code of the game reads.
- 0xE7AC to 0xEC00, 0xEFB6 to 0xFD00: work space.
- 0xFDF3 to 0xFFFF: a table that turns bits around, and one that widens them, for the drawing of sprites.
- Tables of the missions' own code, such as the places of drawers and levers. This file names those that the game uses.
- `MOVEPLAY`: the code that copies the music, and older memory after it.
- `MUSIC` on side B: the same file as on side A.


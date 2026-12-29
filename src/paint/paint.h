/* Paints a room of the original, in colour, in a picture of 256 x 96 and the
 * ground of 8 lines under it. It also compiles on a computer, with -DHOST. */
#ifndef PAINT_H
#define PAINT_H

#include "rules/rules.h"

#define CLEAR   0xE3        /* no pixel here, in every picture */
#define FRONT   0x80        /* the same colour, in front of the sprites */
#define WET     0x40        /* the same colour, under water */

/* The first indexes of a room's palette are the same in all missions. */
#define C_BLACK     0
#define C_EDGE      1       /* black that covers */
#define C_NOISE     2
#define C_GROUND    3       /* and 4 */
#define C_METAL     5       /* and 6, 7: from light to dark, for doors and levers */

#define C_GREEN     8       /* and 9, for Thunderbird 2 */

#define ROOM_LINES  96
#define ALL_LINES   104

/* Where a mission has the shapes of its rooms. */
typedef struct {
    u16 rooms, lists;       /* the list of blocks of each room */
    u16 blocks;             /* 16 characters each */
    u16 bits[2];            /* the characters, 8 bytes each, in two sets */
    u16 ground;             /* 4 characters */
    u8 count;               /* rooms */
    u8 noise_from;          /* the noise starts at this byte */
} shapes_t;

extern const shapes_t shapes[4];

/* The original's bytes from a to the end of its 8K page, until the next og(). */
const u8 *og_at(u16 a);
/* The colours of character n of a set: 64 pixels, row by row. */
const u8 *tile_art(u8 set, u8 n);
/* Line y of the room, 256 pixels. Lines from one multiple of 32 to the next
 * follow each other. */
u8 *room_line(u8 y);

void room_paint(u8 mission, u8 r);

#endif

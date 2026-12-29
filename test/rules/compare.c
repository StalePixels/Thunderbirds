/* Runs a mission of the original in a small Z80 beside the rules of this
 * program, with the same keys, and compares the state after each pass.
 *
 * compare MISSION FILE CASES PASSES SEED [-v]: each case puts both characters
 * in a room, with items and keys by a formula. It stops a case at its first
 * difference and says what it is. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../src/rules/rules.h"
#include "z80.h"

static const mission_t *const missions[4] = { &mission_1, &mission_2, &mission_3, &mission_4 };

typedef struct {
    u16 first, wheel, loop, ends[4], draw, copy, message, sound, luck;
    u16 who[2], health, clock, seed, objects, things, line, room, say, say_code, monitor[2];
    u8 off_chosen;              /* where the fields differ */
    u16 hot, kind;
    u8 rooms;
} place_t;

static const place_t places[5] = {
    { 0 },
    { 0xD8F2, 0xC4F2, 0xD9A4, { 0xDA0B, 0xDA7F, 0xDA3E, 0 }, 0xEC00, 0xFD91,
      0xAE0E, 0xD792, 0, { 0x5B3C, 0x5B58 }, 0xA13B, 0xA13D, 0xDCB5, 0x5ED2,
      0xB10D, 0xAE0A, 0x5B0B, 0x5B37, 0xAD7F, { 0xA46B, 0xA473 }, 13, 0x9351, 0xC7BA, 69 },
    { 0xDB3F, 0xB63B, 0xDC0A, { 0xDC95, 0xDD31, 0xDCD3, 0xDCEA }, 0xEC00, 0xFD91,
      0xA0CC, 0xD9B1, 0, { 0x5B4B, 0x5B68 }, 0x937D, 0x937F, 0xDE72, 0x5EE3,
      0xA3F1, 0xA0C8, 0x5B10, 0x5B42, 0xA043, { 0x96AD, 0x96B5 }, 14, 0x8A85, 0xC792, 46 },
    { 0xD2AA, 0xAD09, 0xD37D, { 0xD3F6, 0xD424, 0xD40D, 0xD3E7 }, 0xEC00, 0xFD91,
      0x984C, 0xD1CC, 0xD039, { 0x5B62, 0x5B80 }, 0x8B9B, 0x8B9D, 0xD581, 0x5EFC,
      0x9B71, 0x9848, 0x5B10, 0x5B5E, 0x97BD, { 0x8ECB, 0x8ED3 }, 14, 0x81AF, 0xBE69, 38 },
    { 0xD5A1, 0xC1BB, 0xD66D, { 0xD6D0, 0xD73B, 0xD724, 0 }, 0xEC01, 0xFD91,
      0x9C50, 0xD465, 0, { 0x5B8A, 0x5BA7 }, 0x8EAD, 0x8EAF, 0xD850, 0x5F22,
      0x9F75, 0x9C4C, 0x5B10, 0x5B89, 0x9BC1, { 0x91DD, 0x91E5 }, 14, 0x84A7, 0xC47C, 36 }
};

/* Places and states of a mission where its puzzles are. Half of the cases
 * start from these: a room, an x, and values in both programs. */
typedef struct { u8 room, x, item, what; } spot_t;    /* what: a key, as in the switch */
typedef struct { u16 at; u8 *ours; u8 value[4]; } poke_t;

#define W3(n)   (0x5B0B + (n))

static u8 unused;           /* for a value that is a constant in ours */

static const spot_t spots3[] = {
    { 1, 0x98, 5, 10 }, { 8, 0x15, 0, 15 }, { 8, 0x5C, 0, 15 }, { 8, 0x5C, 0, 10 }, { 11, 0x5A, 0, 10 },
    { 11, 0x5E, 0, 10 }, { 8, 0x15, 0, 10 },
    { 8, 0xA2, 0, 12 }, { 8, 0x8A, 0, 12 }, { 8, 0x2A, 0, 12 }, { 10, 0xC2, 0, 8 },
    { 11, 0xC2, 0, 8 }, { 11, 0x66, 0, 10 }, { 12, 0xC2, 0, 8 }, { 14, 0xC2, 0, 8 },
    { 15, 0xC2, 0, 8 }, { 17, 0x40, 6, 10 }, { 17, 0x80, 6, 10 }, { 20, 0x6F, 4, 10 },
    { 20, 0x70, 2, 10 }, { 28, 0x40, 0, 10 }, { 28, 0x68, 0, 10 }, { 32, 0x40, 0, 10 },
    { 30, 0x3A, 1, 10 }, { 30, 0x52, 1, 10 }, { 30, 0xA0, 1, 10 }, { 30, 0xB8, 1, 10 },
    { 4, 0x78, 0, 8 }, { 7, 0x78, 0, 8 }, { 29, 0x60, 0, 3 }, { 31, 0x90, 0, 0 },
    { 34, 0x90, 0, 3 }, { 22, 0x82, 0, 3 }, { 21, 0x40, 0, 3 }, { 30, 0x20, 8, 12 }
};
static const poke_t pokes3[] = {
    { W3(78), &m3.lock[0], { 0, 0xFF, 0xFF, 0xFF } }, { W3(79), &m3.lock[1], { 0, 0xFF, 0xFF, 0xFF } },
    { W3(80), &m3.lock[2], { 0, 0xFF, 0xFF, 0xFF } }, { W3(81), &m3.lock[3], { 0, 0xFF, 0xFF, 0xFF } },
    { W3(28), &m3.laser_off, { 0, 0, 0, 0xFF } }, { W3(22), &m3.asleep, { 0, 0, 0, 0xFF } },
    { W3(57), &m3.mouse_room, { 0, 17, 17, 11 } }, { W3(56), &m3.mouse_runs, { 0xFF, 0xFF, 0xFF, 0xFF } },
    { W3(55), &m3.mouse_x, { 0x30, 0x60, 0x90, 0xD0 } }, { W3(73), &m3.left_wall, { 0xFF, 0xFF, 0x40, 0xFF } },
    { W3(74), &m3.right_wall, { 0xFF, 0xFF, 0x40, 0xFF } }, { W3(33), &m3.trolley_in, { 0, 0xFF, 0, 0xFF } },
    { W3(70), &m3.safe, { 0, 0, 0, 1 } }, { W3(71), &m3.fuse, { 3, 9, 20, 40 } },
    { W3(8), &m3.trolley, { 1, 1, 1, 1 } }, { W3(31), &m3.trolley_room, { 11, 11, 11, 12 } },
    { W3(32), &m3.trolley_x, { 0x5F, 0x5F, 0x5F, 0xB0 } }, { W3(18), &m3.push_wait, { 1, 2, 0x14, 0x14 } },
    { W3(19), &m3.push_time, { 0x14, 2, 0x14, 1 } }, { W3(84), &m3.lift_room, { 10, 11, 12, 14 } },
    { W3(61), &unused, { 0x60, 0x60, 0x60, 0x60 } }, { W3(64), &m3.patrol, { 0xFF, 0xFF, 0xFF, 0xFF } }, { W3(59), &m3.patrol_room, { 0x16, 0x25, 0x17, 0x18 } },
    { W3(60), &m3.patrol_x, { 0x82, 0xD8, 0x08, 0xE0 } }, { W3(65), &m3.patrol_right, { 0xFF, 0, 0, 0xFF } },
    { 0x8B9B, &who[0].health, { 0xBF, 0xBF, 0x28, 9 } }, { 0x8B9C, &who[1].health, { 0xBF, 0xBF, 0x28, 9 } },
    { 0x8BA1, &time_turns, { 20, 20, 20, 1 } }, { 0x5B80 + 3, &who[1].frame, { 0x80, 0x80, 0x8A, 0x0A } }
};

/* After the first drawing, which fills the cabinets. */
static const poke_t late3[] = {
    { 0xD190, &m3.cabinet[0], { 1, 1, 0, 0xFF } }, { 0xD191, &m3.cabinet[1], { 1, 1, 0, 0xFF } },
    { 0xD192, &m3.cabinet[2], { 1, 1, 0, 0xFF } }, { 0xD193, &m3.cabinet[3], { 1, 1, 0, 0xFF } },
    { 0xD194, &m3.cabinet[4], { 1, 1, 0, 0xFF } }, { 0xD195, &m3.cabinet[5], { 1, 1, 0, 0xFF } },
    { 0xD196, &m3.cabinet[6], { 1, 1, 0, 0xFF } }, { 0xD197, &m3.cabinet[7], { 1, 1, 0, 0xFF } },
    { 0xD198, &m3.cabinet[8], { 1, 1, 0, 0xFF } }
};

#define W1(n)   (0x5B0B + (n))

static const spot_t spots1[] = {
    { 6, 0x60, 8, 10 }, { 6, 0x58, 8, 10 }, { 6, 0x50, 0, 0 }, { 6, 0x90, 0, 3 }, { 22, 0x60, 0, 0 },
    { 22, 0x90, 0, 3 }, { 25, 0x91, 6, 10 }, { 25, 0x91, 1, 10 }, { 25, 0x92, 2, 10 },
    { 25, 0xA0, 1, 3 }, { 18, 0x68, 0, 3 }, { 31, 0x68, 0, 3 }, { 30, 0x40, 0, 0 },
    { 56, 0x6C, 12, 10 }, { 56, 0x72, 12, 3 }, { 56, 0x80, 0, 15 }, { 54, 0x80, 0, 15 },
    { 50, 0x80, 0, 15 }, { 52, 0x90, 0, 3 }, { 36, 0x60, 0, 0 }, { 36, 0x90, 0, 3 },
    { 36, 0x78, 0, 15 }, { 40, 0x6A, 10, 10 }, { 40, 0x6A, 11, 10 }, { 41, 0x20, 10, 3 },
    { 49, 0x7A, 13, 10 }, { 49, 0x7A, 0, 10 }, { 28, 0xA0, 0, 0 }, { 28, 0xA9, 0, 0 },
    { 34, 0xC2, 3, 0 }, { 34, 0xC6, 3, 10 }, { 34, 0xC8, 3, 10 }, { 67, 0x38, 0, 3 },
    { 19, 0x80, 0, 15 }, { 60, 0x80, 0, 15 }, { 62, 0x40, 0, 0 }, { 23, 0x80, 1, 0 },
    { 24, 0x20, 1, 3 }, { 42, 0x80, 0, 15 }
};
static const poke_t pokes1[] = {
    { W1(8), &m1.lift, { 0, 1, 2, 1 } }, { W1(6), &m1.lift_y, { 0x60, 0x61, 0x5F, 0x0B } },
    { W1(7), &m1.lift_room, { 0x38, 0x38, 0x36, 0x32 } }, { W1(9), &m1.lift_wait, { 0, 2, 0x64, 0 } },
    { W1(10), &m1.saved, { 0, 0, 0, 0xFF } }, { W1(5), &m1.pumped, { 0, 0, 0, 0xFF } },
    { W1(18), &m1.cart_loose, { 0, 0, 0xFF, 0xFF } }, { W1(22), &m1.cart_there, { 0, 0, 0, 0xFF } },
    { W1(41), &m1.ladder_laid, { 0, 0, 0xFF, 0xFF } }, { W1(42), &m1.ladder_uses, { 1, 1, 2, 3 } },
    { W1(35), &m1.drill_free, { 0, 0, 0, 0xFF } }, { W1(3), (u8 *)&m1.water, { 0x20, 0x80, 0xD6, 0x00 } },
    { W1(4), (u8 *)&m1.water + 1, { 0x10, 0x10, 0x10, 0x05 } },
    { 0x5B3C + 3, &who[0].frame, { 0, 0x80, 0x80, 0x8A } }, { 0x5B58 + 3, &who[1].frame, { 0, 0x80, 0x80, 0x8A } },
    { 0xA13B, &who[0].health, { 0xBF, 0xBF, 0x2C, 9 } }, { 0xA13C, &who[1].health, { 0xBF, 0xBF, 0x2C, 9 } },
    { 0xA141, &time_turns, { 20, 20, 20, 1 } }, { W1(15), &m1.cart_x, { 0x80, 0x02, 0x71, 0x30 } },
    { W1(16), &m1.cart_y, { 0x60, 0x60, 0x60, 0x60 } }, { W1(17), &m1.cart_room, { 25, 24, 23, 22 } },
    { W1(20), &m1.cart_wait, { 1, 1, 2, 0x14 } }, { W1(21), &m1.cart_time, { 1, 2, 3, 0x14 } },
    { W1(19), &m1.cart, { 0, 1, 1, 2 } }, { W1(14), &m1.ride_to, { 0x1F, 0x12, 0x1F, 0x12 } },
    { W1(28), &m1.rescue, { 0, 1, 2, 3 } }, { W1(33), &m1.claw_up, { 0, 2, 2, 0 } },
    { W1(34), &m1.rope, { 0x40, 2, 3, 0x44 } }, { W1(29), &m1.claw_x, { 0x78, 0x78, 0x78, 0x78 } },
    { W1(30), &m1.claw_y, { 0x68, 0x40, 0x30, 0x68 } }, { W1(36), &m1.drill, { 0, 0, 1, 1 } },
    { W1(38), &m1.drill_step, { 0, 0, 0x60, 0x20 } }, { W1(39), &m1.rocks, { 0, 0, 0, 1 } }
};

#define W2(n)   (0x5B0B + (n))

static const spot_t spots2[] = {
    { 0, 0xBA, 0, 0 }, { 0, 0xB0, 0, 0 }, { 0, 0xE0, 0, 0 }, { 0, 0x08, 0, 10 }, { 3, 0x90, 0, 15 },
    { 14, 0xA2, 0, 10 }, { 41, 0x1A, 0, 10 }, { 15, 0x80, 0, 10 }, { 16, 0x88, 0, 10 },
    { 17, 0x90, 0, 10 }, { 18, 0x7E, 0, 10 }, { 28, 0x86, 0, 10 }, { 29, 0x80, 0, 10 },
    { 31, 0x90, 0, 10 }, { 33, 0x7C, 0, 10 }, { 26, 0x14, 1, 10 }, { 26, 0xB0, 2, 10 },
    { 26, 0x14, 6, 10 }, { 26, 0x14, 8, 10 }, { 26, 0xB0, 8, 10 }, { 27, 0x60, 4, 10 },
    { 42, 0x8D, 3, 15 }, { 42, 0x8E, 3, 15 }, { 30, 0x8D, 3, 15 }, { 43, 0x84, 5, 15 },
    { 43, 0x84, 3, 15 }, { 45, 0x70, 0, 0 }, { 7, 0xE0, 0, 10 }, { 7, 0x06, 0, 10 },
    { 19, 0xE0, 0, 10 }, { 18, 0xE0, 0, 10 }, { 33, 0xE0, 0, 10 }, { 12, 0x08, 0, 10 },
    { 18, 0xAE, 0, 6 }, { 30, 0x60, 3, 0 }
};
static const poke_t pokes2[] = {
    { 0xD8A2 + 7, &m2.door[7], { 1, 3, 3, 1 } }, { 0xD8A2 + 8, &m2.door[8], { 1, 3, 5, 9 } },
    { 0xD8A2 + 15, &m2.door[15], { 1, 3, 3, 1 } }, { 0xD8A2 + 16, &m2.door[16], { 1, 3, 3, 1 } },
    { 0xD8A2 + 17, &m2.door[17], { 1, 3, 3, 1 } }, { 0xD8A2 + 29, &m2.door[29], { 1, 3, 3, 1 } },
    { 0xD8A2 + 30, &m2.door[30], { 1, 3, 3, 1 } }, { 0xD8D1 + 12, &m2.level[12], { 0, 0, 0x28, 0x68 } },
    { 0xD8D1 + 18, &m2.level[18], { 0x68, 0x40, 0x28, 0x20 } }, { 0xD8D1 + 17, &m2.level[17], { 0x68, 0x40, 0, 1 } },
    { 0xD8D1 + 30, &m2.level[30], { 0x68, 0x68, 0x68, 0x31 } }, { 0xD8D1 + 7, &m2.level[7], { 0, 0, 0x35, 0 } },
    { W2(17), &m2.moves_low, { 0, 1, 0x81, 0 } }, { W2(23), &m2.moves_high, { 0, 1, 0x81, 0 } },
    { W2(18), &m2.valve_low[0], { 0, 1, 1, 0 } }, { W2(19), &m2.valve_low[1], { 0, 1, 1, 0 } },
    { W2(20), &m2.valve_low[2], { 0, 1, 1, 0 } }, { W2(24), &m2.valve_high[0], { 0, 1, 1, 0 } },
    { W2(25), &m2.valve_high[1], { 0, 1, 1, 0 } }, { W2(13), &m2.door_step, { 0, 0, 0, 0 } },
    { W2(6), &m2.reactor_off, { 0, 0, 0xFF, 0 } }, { W2(39), &m2.shark, { 0, 1, 2, 3 } },
    { W2(37), &m2.shark_x, { 0x86, 0x82, 0xD6, 0x31 } }, { W2(38), &m2.shark_y, { 0x50, 0x50, 0x50, 0x50 } },
    { W2(41), &m2.shark_time, { 2, 3, 1, 4 } }, { W2(40), &m2.shark_right, { 0, 0xFF, 0xFF, 0 } },
    { W2(30), &m2.sailor, { 0, 1, 2, 3 } }, { W2(32), &m2.sailor_x, { 0xBE, 0xBE, 0xBE, 0xE0 } },
    { W2(33), &unused, { 0x60, 0x60, 0x60, 0x60 } }, { W2(34), &m2.sailor_frame, { 0x24, 0x24, 0x24, 0x24 } },
    { W2(45), &m2.fish, { 0, 1, 1, 1 } }, { W2(43), &m2.fish_x, { 0x78, 0x72, 0xEE, 0x28 } },
    { W2(44), &m2.fish_y, { 0x60, 0x60, 0x64, 0x67 } }, { W2(47), &m2.fish_time, { 1, 2, 0x32, 5 } },
    { W2(46), &m2.fish_right, { 0, 0xFF, 0xFF, 0 } }, { W2(51), &m2.swim, { 0, 0, 1, 2 } },
    { W2(52), &m2.swum, { 0, 0xFF, 0, 0xFF } }, { 0x5B4B + 28, &who[0].flag, { 0, 0, 0, 0xFF } },
    { 0x937D, &who[0].health, { 0xBF, 0xBF, 0x2C, 3 } }, { 0x937E, &who[1].health, { 0xBF, 0xBF, 0x2C, 3 } },
    { 0x9383, &time_turns, { 20, 20, 20, 1 } }, { 0x5B0B, &passes, { 0, 0x1E, 0x1F, 7 } }
};

#define W4(n)   (0x5B0B + (n))

static const spot_t spots4[] = {
    { 4, 0x64, 7, 10 }, { 4, 0x64, 8, 10 }, { 4, 0x66, 7, 10 }, { 4, 0x60, 8, 15 }, { 0, 0x54, 0, 10 },
    { 0, 0xA6, 0, 10 }, { 0, 0x50, 0, 10 }, { 0, 0xA8, 0, 10 }, { 11, 0x90, 0, 0 }, { 11, 0x40, 4, 10 },
    { 11, 0xC0, 4, 10 }, { 11, 0x80, 2, 10 }, { 9, 0x80, 2, 10 }, { 10, 0x40, 3, 10 }, { 14, 0x60, 4, 10 },
    { 14, 0x40, 4, 10 }, { 14, 0x30, 4, 10 }, { 35, 0x98, 0, 10 }, { 35, 0x9A, 0, 10 }, { 20, 0x20, 0, 10 },
    { 19, 0x20, 6, 10 }, { 19, 0xE0, 0, 0 }, { 23, 0xE0, 0, 0 }, { 24, 0xE0, 0, 10 }, { 19, 0x80, 1, 3 },
    { 19, 0x80, 0, 3 }, { 22, 0x60, 0, 3 }, { 18, 0x60, 0, 0 }, { 25, 0x80, 0, 3 }, { 30, 0x90, 1, 0 },
    { 27, 0x40, 0, 3 }, { 16, 0x40, 9, 10 }, { 5, 0x60, 5, 10 }, { 2, 0x80, 2, 10 }, { 33, 0x60, 2, 6 }
};
static const poke_t pokes4[] = {
    { W4(108), &m4.crate, { 0, 1, 2, 3 } }, { W4(110), &m4.crate_picture, { 0x24, 0x24, 0x24, 0x24 } },
    { W4(111), &m4.crate_x, { 0x64, 0x64, 0x64, 0x64 } }, { W4(112), &m4.crate_y, { 0x60, 0x60, 0x60, 0x70 } },
    { W4(113), &m4.crate_room, { 4, 4, 4, 4 } }, { W4(109), &m4.crate_time, { 0, 0x92, 0x94, 0x50 } },
    { W4(116), &m4.ride_x[0], { 0x60, 0x62, 0x64, 0x66 } }, { W4(117), &m4.ride_x[1], { 0x60, 0x62, 0x64, 0x66 } },
    { W4(63), &m4.guard_ready, { 0xFF, 0xFF, 0xFF, 0xFF } }, { W4(58), &m4.guard_room, { 11, 11, 12, 8 } },
    { W4(59), &m4.guard_x, { 0x90, 0x60, 0xD6, 0x04 } }, { W4(60), &unused, { 0x60, 0x60, 0x60, 0x60 } },
    { W4(64), &m4.guard_right, { 0xFF, 0, 0xFF, 0 } }, { W4(61), &m4.guard_frame, { 0x80, 0, 0x80, 0 } },
    { W4(62), &m4.guard_step, { 0, 1, 2, 5 } }, { W4(82), &m4.guard, { 0, 0, 0, 0 } },
    { W4(83), &m4.glue_room, { 0xFF, 0xFF, 11, 12 } }, { W4(84), &m4.glue_x, { 0x90, 0x70, 0x80, 0xD0 } },
    { W4(85), &m4.spy, { 1, 1, 1, 1 } }, { W4(91), &m4.spy_ready, { 0xFF, 0xFF, 0xFF, 0xFF } },
    { W4(86), &m4.spy_room, { 19, 22, 25, 30 } }, { W4(87), &m4.spy_x, { 0x80, 0x22, 0xB2, 0xE4 } },
    { W4(88), &m4.spy_y, { 0x60, 0x60, 0x60, 0x60 } }, { W4(92), &m4.spy_way, { 0, 1, 0, 1 } },
    { W4(90), &m4.spy_step, { 0, 1, 4, 5 } }, { W4(89), &m4.spy_frame, { 0, 0x80, 0, 0x80 } },
    { W4(93), &m4.laser, { 0, 1, 2, 3 } }, { W4(94), &m4.laser_on, { 0x40, 0x40, 0x20, 4 } },
    { W4(100), &m4.gun_done, { 0, 0, 0, 0xFF } }, { W4(119), &m4.gate, { 0, 0xFF, 0, 0xFF } },
    { W4(122), &m4.bridge, { 0, 0xFF, 0xFF, 0 } }, { W4(10), &m4.disarmed, { 0, 0, 0, 0xFF } },
    { W4(121), &m4.fuse, { 0, 0, 0, 5 } }, { 0x5B8A + 3, &who[0].frame, { 0, 0x80, 0x80, 0x8A } },
    { 0x8EAD, &who[0].health, { 0xBF, 0xBF, 0x2C, 9 } }, { 0x8EAE, &who[1].health, { 0xBF, 0xBF, 0x2C, 9 } },
    { 0x8EB3, &time_turns, { 20, 20, 20, 1 } }
};

typedef struct { const spot_t *spots; int spots_n; const poke_t *pokes; int pokes_n; const poke_t *late; int late_n;
    u8 states[20]; } hints_t;   /* the mission's own states, to a 0 */
#define COUNT(a) (int)(sizeof a / sizeof a[0])
static const hints_t hints[5] = {
    { 0 }, { spots1, COUNT(spots1), pokes1, COUNT(pokes1), 0, 0,
      { 6, 7, 8, 9, 10, 11, 12, 14, 17, 18, 19, 19, 20, 21, 22, 23, 24, 24 } },
    { spots2, COUNT(spots2), pokes2, COUNT(pokes2), 0, 0, { 10, 10, 0x16, 0x19 } }, { spots3, COUNT(spots3), pokes3, COUNT(pokes3), late3, COUNT(late3), { 0x1A, 0x1B, 0x1C, 0x12, 0x16 } },
    { spots4, COUNT(spots4), pokes4, COUNT(pokes4), 0, 0, { 18, 29, 30 } }
};

static const place_t *p;
static u8 half[8];              /* the key rows: 0 is a key that is down */
static int got_message, got_sound, got_luck, calls;
static int verbose, number;


u8 og(u16 a) { return z.m[a]; }
u8 luck(void) { return got_luck; }

static uint8_t port_in(uint16_t port)
{
    u8 v = 0xFF, n;

    if ((port & 0xFF) == 0xFE)
        for (n = 0; n != 8; ++n)
            if (!(port >> (8 + n) & 1))
                v &= half[n];
    return v;
}

static void key(u8 row, u8 bit) { half[row] &= ~(1 << bit); }

/* Runs the original to an address in the list. */
static int run_to(const u16 *stop, int n)
{
    static long long next;
    long limit = 40000000;
    int k;

    for (;;) {
        z80_step();
        if (z.pc == p->message)
            got_message = z.a;
        else if (z.pc == p->sound)
            got_sound = z.a;
        else if (z.pc == p->luck && !calls++)
            got_luck = z.b;
        /* The line can end in the middle of a pass. */
        if (z.pc == p->say_code && !(z.m[p->line] | z.m[p->line + 1]))
            message_on = 0;
        for (k = 0; k != n; ++k)
            if (z.pc == stop[k])
                return k;
        if (z.t >= next) {
            if (z.iff) {
                z.halt = 0;
                z80_interrupt();
            }
            next = z.t - z.t % 70908 + 70908;
        }
        if (!--limit) {
            printf("the original is lost at %04X\n", z.pc);
            exit(2);
        }
    }
}

static unsigned dice;
static unsigned roll(unsigned n) { dice = dice * 1103515245u + 12345u; return (dice >> 16) % n; }

static int bad;
static void same(const char *what, int n, int ours, int its)
{
    if (ours == its)
        return;
    ++bad;
    printf("  %s %X: ours %02X, the original %02X\n", what, n, ours, its);
}

static void compare(void)
{
    int n, k;
    u8 *w;
    const who_t *o;

    for (n = 0; n != 2; ++n) {
        w = z.m + p->who[n];
        o = &who[n];
        same("control", n, o->control, w[0]);
        same("dead", n, o->dead, w[1]);
        same("state", n, o->state, w[2]);
        same("frame", n, o->frame, w[3]);
        same("x", n, o->x, w[4]);
        same("y", n, o->y, w[5]);
        same("step", n, o->step, w[9]);
        same("its room", n, o->room, w[10]);
        same("act", n, o->act, w[11]);
        same("climbing", n, o->climbing, w[12]);
        same("chosen", n, o->chosen, w[p->off_chosen]);
        same("item", 2 * n, o->item[0], w[p->off_chosen + 4]);
        same("item", 2 * n + 1, o->item[1], w[p->off_chosen + 7]);
        same("monitor", n, monitors[n].state, z.m[p->monitor[n]]);
        same("monitor step", n, monitors[n].step, z.m[p->monitor[n] + 1]);
        same("health", n, o->health, z.m[p->health + n]);
    }
    same("hot", 0, hot == &who[1], (z.m[p->hot] | z.m[p->hot + 1] << 8) == p->who[1]);
    same("kind", 0, kind, z.m[p->kind]);
    same("room", 0, room, z.m[p->room]);
    same("hand", 0, time_hand, z.m[p->clock]);
    same("roll", 0, time_roll, z.m[p->clock + 1]);
    same("shown", 0, time_shown, z.m[p->clock + 2]);
    same("time", 0, time_left, z.m[p->clock + 3]);
    same("turns", 0, time_turns, z.m[p->clock + 4]);
    for (n = 0; z.m[p->objects + n] != 0xFF; ++n)
        same("object", n, objects[n], z.m[p->objects + n]);
    for (n = 0; n != 6; ++n) {
        k = z.m[p->things + 4 * n + 2];
        same("picture", n, things[n].picture, k);
        if ((k & 0x7F) != 0x7F) {
            same("place x", n, things[n].x, z.m[p->things + 4 * n]);
            same("place y", n, things[n].y, z.m[p->things + 4 * n + 1]);
            same("small", n, !!things[n].small, !!z.m[p->things + 4 * n + 3]);
        }
    }
    for (n = 0; n != 4; ++n)
        same("seed", n, (u8)(seed >> 8 * n), z.m[p->seed + n]);
    if (mission == &mission_2)
        for (n = 0; n != 47; ++n) {
            same("door", n, m2.door[n], z.m[0xD8A2 + n]);
            same("level", n, m2.level[n], z.m[0xD8D1 + n]);
        }
    same("say", 0, say_state, z.m[p->say]);
    /* Every value of the mission that has a place in the tables above. */
    for (n = 0; n != hints[number].pokes_n; ++n)
        if (hints[number].pokes[n].ours != &unused)
            same("value", hints[number].pokes[n].at, *hints[number].pokes[n].ours,
                 z.m[hints[number].pokes[n].at]);
}

static void put_who(int n, u8 at_room, u8 x, u8 a, u8 b)
{
    u8 *w = z.m + p->who[n];

    who[n].room = w[10] = at_room;
    who[n].x = w[4] = x;
    who[n].item[0] = w[p->off_chosen + 4] = a;
    who[n].item[1] = w[p->off_chosen + 7] = b;
}

int main(int argc, char **argv)
{
    static u8 image[40960];
    u16 stops[5];
    int cases = atoi(argv[3]), passes_ = atoi(argv[4]);
    int then = -1, c, n, k, held = 0, what = 0, failed = 0, end, theirs;
    long long all = 0, count = 0, worst = 0, t;
    int histogram[16] = { 0 };
    const hints_t *h;
    FILE *f = fopen(argv[2], "rb");

    if (!f || fread(image, 1, sizeof image, f) != sizeof image)
        return 2;
    number = atoi(argv[1]);
    verbose = argc > 6;
    p = &places[number];
    h = &hints[number];
    z80_in = port_in;
    z80_contended = 1;
    stops[0] = p->loop;
    memcpy(stops + 1, p->ends, sizeof p->ends);
    for (c = 0; c != cases; ++c) {
        dice = atoi(argv[5]) * 7919 + c * 104729;
        memset(&z, 0, sizeof z);
        memcpy(z.m + 0x6000, image, sizeof image);
        /* The start-up of the original, without its menus: the interrupt and
         * the tables, then the mission. */
        memset(half, 0xFF, sizeof half);
        memset(z.m + 0xFC00, 0xFD, 257);
        z.i = 0xFC;
        z.iff = 1;
        z.m[0xFDFD] = 0xC3;
        memcpy(z.m + 0xFDFE, image + (0xE019 - 0x6000) + 1, 2);
        z.m[p->wheel] = 0xC9;   /* no wheel of items */
        z.pc = p->first;
        calls = 1;              /* luck: only in a pass */
        run_to(stops, 1);
        keys_now = key_change = key_first = key_second = key_say = 0;
        who[0].item[0] = who[0].item[1] = who[1].item[0] = who[1].item[1] = 0;
        rules_first(missions[number - 1], number);
        room = who[0].room = z.m[p->who[0] + 10];
        who[1].room = z.m[p->who[1] + 10];
        /* Both at a place of this case. */
        k = roll(p->rooms);
        put_who(0, k, 0x18 + roll(0xC0), roll(9), roll(9));
        put_who(1, roll(3) ? k : (int)roll(p->rooms), 0x18 + roll(0xC0), roll(9), roll(9));
        if ((c & 1) && h->spots_n) {
            int s = roll(h->spots_n), o;
            const spot_t *at = &h->spots[s];

            k = at->room;
            what = at->what;
            held = 2 + roll(12);
            then = -1;
            if (roll(2)) {          /* the other character does it */
                then = what;
                what = 12;
                held = 1;
            }
            o = roll(2);            /* which of the two is at the place */
            put_who(o, k, at->x - 2 + roll(5), at->item ? at->item : roll(9), roll(9));
            at = roll(3) ? at : &h->spots[roll(h->spots_n)];
            put_who(!o, at->room, at->x - 2 + roll(5), at->item ? at->item : roll(9), roll(9));
            if (o)
                k = who[0].room;
            if ((c & 3) == 3) {     /* in the middle of an action */
                for (s = 0; h->states[s]; ++s)
                    ;
                who[0].state = z.m[p->who[0] + 2] = h->states[roll(s)];
                who[0].act = z.m[p->who[0] + 11] = roll(3);
                then = -1;
                what = at->what;
                held = 3;
            }
            for (s = 0; s != h->pokes_n; ++s)
                *h->pokes[s].ours = z.m[h->pokes[s].at] = h->pokes[s].value[roll(4)];
        }
        z.m[p->room] = room = k;
        time_left = z.m[p->clock + 3] = 1 + roll(40);
        keys_now = key_change = key_first = key_second = key_say = 0;
        message_on = z.m[p->line] | z.m[p->line + 1] ? 1 : 0;
        calls = 0;
        got_luck = 1;
        z.sp -= 2;              /* the call of the drawing, back to the loop */
        z.m[z.sp] = p->loop & 0xFF;
        z.m[z.sp + 1] = p->loop >> 8;
        z.pc = p->draw;
        run_to(stops, 1);
        room_enter();
        if (c & 1)
            for (n = 0; n != h->late_n; ++n)
                *h->late[n].ours = z.m[h->late[n].at] = h->late[n].value[roll(4)];
        bad = 0;
        for (n = 0; n != passes_; ++n) {
            if (!held && then >= 0) {
                what = then;
                then = -1;
                held = 2 + roll(12);
            } else if (!held) {
                what = roll(16);
                held = 1 + roll(what < 9 ? 40 : 3);
            }
            --held;
            memset(half, 0xFF, sizeof half);
            keys_now = key_change = key_first = key_second = key_say = 0;
            switch (what) {
            case 0: case 1: case 2: key(0, 2); keys_now = RIGHT; break;
            case 3: case 4: case 5: key(0, 1); keys_now = LEFT; break;
            case 6: case 7: key(6, 2); keys_now = DOWN; break;
            case 8: case 9: key(5, 1); keys_now = UP; break;
            case 10: case 11: key(6, 0); keys_now = FIRE; break;
            case 12: key(7, 0); key_change = 1; break;
            case 13: key(3, 0); key_first = 1; break;
            case 14: key(3, 1); key_second = 1; break;
            default: key(6, 4); key_say = 1; break;
            }
            message_on = z.m[p->line] | z.m[p->line + 1] ? 1 : 0;
            message_rest = z.m[p->line + 3];
            got_message = got_sound = -1;
            calls = 0;
            got_luck = 1;
            t = z.t;
            theirs = run_to(stops, 5);
            t = z.t - t;
            all += t;
            ++count;
            if (t > worst)
                worst = t;
            ++histogram[t / 70908 > 15 ? 15 : t / 70908];
            want_message = want_sound = 0;
            end = rules_pass();
            same("end", 0, end, theirs);
            if (got_message >= 0 || want_message)
                same("message", 0, want_message - 1, got_message);
            if (got_sound >= 0 || want_sound)
                same("sound", 0, want_sound - 1, got_sound);
            if (!theirs)
                compare();
            if (bad) {
                printf("case %d pass %d: room %d kind %02X keys %02X what %d, %d differences\n",
                       c, n, room, kind, keys_now, what, bad);
                ++failed;
                break;
            }
            if (theirs)
                break;
        }
    }
    printf("mission %d: %d of %d cases differ, %lld passes\n", number, failed, cases, count);
    printf("a pass: %.2f frames on average, %.2f at most; by whole frames:",
           all / 70908.0 / count, worst / 70908.0);
    for (n = 0; n != 16; ++n)
        printf(" %d", histogram[n]);
    printf("\n");
    return failed != 0;
}

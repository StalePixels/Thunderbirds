/* What a mission draws into its rooms while it runs: doors, levers, walls. The
 * room's own picture is in the pages of the room. A change goes there first and
 * from there to the screen. */
#include <stdint.h>
#include <string.h>

#include "mem/mem.h"
#include "view/view.h"

#define DOOR_OPENS_2    0x04
#define DOOR_CLOSES_2   0x08

#define FACE        ((uint8_t)(C_METAL | FRONT))        /* hides the sprites */
#define FACE_LOW    ((uint8_t)((C_METAL + 1) | FRONT))

static uint8_t door_was, wall_was, open_was;

/* --- mission 3 --------------------------------------------------------------*/

#define DOOR_ROWS   0xCDD2      /* one row of 3 bytes for each step */
#define SAFE_OPEN   0xCBA0
#define LEVERS      0xCFE2
#define LASER_BOX   0xC616

static void door_3(void)
{
    uint8_t y;

    door_was = m3.door_open;
    for (y = 56; y != 96; ++y)
        bits_draw(m3.door_x, y, 3, 1, DOOR_ROWS + 3 * (uint16_t)m3.door_open, FACE, C_BLACK);
}

static void levers_3(void)
{
    uint8_t n, up;
    uint16_t at = room == 0x1C ? 0xC93F : 0xC957;
    const uint8_t *v = room == 0x1C ? m3.switch_left : m3.switch_right;

    for (n = 0; n != 6; ++n) {
        up = v[n] ^ og(at + 13 + 2 * n);
        columns_draw((og(at + 2 * n) * 4 + 5) << 3, 64, 2, 16, LEVERS + (up ? 32 : 0), C_METAL, C_BLACK);
    }
}

/* A wall of darkness with a post at its end. */
static void wall_3(void)
{
    uint8_t x, y, at, right = room == 0x1D;
    uint8_t *to;

    wall_was = right ? m3.right_wall : m3.left_wall;
    if (wall_was == 0xFF)
        return;
    at = right ? ((uint8_t)(wall_was - 16) >> 3) - 1 : ((uint8_t)(wall_was + 16) >> 3) - 1;
    x = (at << 3) + 4;
    for (y = 0; y != 96; ++y) {
        to = room_line(y);
        if (right)
            memset(to + x, C_BLACK, 256 - (uint16_t)x);
        else
            memset(to, C_BLACK, x + 8);
        if (y >= 32) {
            to += x;
            memset(to, C_METAL + 1, 8);
            to[0] = C_METAL;
            to[1] = C_METAL;
            to[7] = C_METAL + 2;
            if (!(y & 7))
                memset(to, C_METAL + 2, 8);
        }
    }
}

static void room_3(void)
{
    door_was = open_was = 0xFF;
    if (kind == 0x3E || kind == 0x4E)
        door_3();
    else if (room == 0x1C || room == 0x20)
        levers_3();
    else if (room == 0x1F || room == 0x1D)
        wall_3();
    else if (kind == 0x40)
        bits_draw(24, 84, 1, 11, LASER_BOX + (m3.laser_off ? 0 : 11), C_METAL, C_BLACK);
    open_was = m3.safe_open;
    if (open_was)
        columns_draw(open_was << 3, 56, 4, 40, SAFE_OPEN, C_METAL, C_BLACK);
}

static void pass_3(void)
{
    static uint8_t laser_was;

    if ((kind == 0x3E || kind == 0x4E) && door_was != m3.door_open) {
        door_3();
        room_show(m3.door_x, 56, 24, 40);
    }
    if (m3.switch_held == 0xFF && (room == 0x1C || room == 0x20)) {
        levers_3();
        room_show(32, 64, 192, 16);
    }
    if (kind == 0x40 && laser_was != m3.laser_off) {
        laser_was = m3.laser_off;
        bits_draw(24, 84, 1, 11, LASER_BOX + (m3.laser_off ? 0 : 11), C_METAL, C_BLACK);
        room_show(24, 84, 8, 11);
    }
    if (open_was != m3.safe_open && m3.safe_open) {
        open_was = m3.safe_open;
        columns_draw(open_was << 3, 56, 4, 40, SAFE_OPEN, C_METAL, C_BLACK);
        room_show(open_was << 3, 56, 32, 40);
    }
}

/* --- mission 1 --------------------------------------------------------------*/

#define GROUND      ROOM_LINES
#define HOLE        0xD6D2      /* 4 bytes by 8 lines, in the ground */
#define FLOORS      0xD6F2      /* five steps of the floor that breaks */
#define LAID_LADDER 0xC415
#define ROCKS       0xD652      /* 4 bytes by 32 lines */
#define CABLE       0xCD23
#define SEAM        0xD572      /* the rock before the drill, 2 bytes by 16 */
#define HOOK        0xD56A

static uint8_t rope_was, lift_was, step_was, rocks_was, ladder_was, seam_was;

static void hole_1(void)
{
    ladder_was = m1.ladder_laid;
    if (room == 6 && m1.ladder_laid) {
        columns_draw(112, GROUND, 2, 8, LAID_LADDER, C_METAL, C_BLACK);
        columns_draw(128, GROUND, 2, 8, LAID_LADDER, C_METAL, C_BLACK);
    } else
        bits_draw(112, GROUND, 4, 8, HOLE, C_GROUND, C_BLACK);
}

static void cable_1(void)
{
    uint8_t y, n = ~m1.lift_y;

    for (y = 0; y != 96; ++y, ++n)
        bits_draw(136, y, 1, 1, CABLE + (n & 3), C_METAL + 1, C_BLACK);
    lift_was = m1.lift_y;
}

/* The rock wall that the drill opens, in four steps. */
static uint8_t seam_step(void)
{
    if (m1.drill == 3)
        return 3;
    if (m1.drill != 1 || m1.drill_step < 0x32)
        return 0;
    return m1.drill_step < 0x4B ? 1 : 2;
}

static void seam_1(void)
{
    uint8_t y, n;

    seam_was = seam_step();
    for (n = 0; n != 6; ++n)
        bits_draw(216, n << 4, 2, 16, SEAM, C_GROUND, C_BLACK);
    if (seam_was)
        for (n = 2, y = 32; n != 6; ++n, y += 16)
            bits_draw(216, y, 2, 16, SEAM + 64 * (uint16_t)seam_was - (n == 2 ? 32 : 0), C_GROUND, C_BLACK);
}

static void room_1(void)
{
    if (kind == 0x1E)
        hole_1();
    else if (kind == 0x1C)
        cable_1();
    else if (kind == 0x20)
        seam_1();
    else if (kind == 0x18) {
        step_was = m1.floor_step;
        bits_draw(160, GROUND, 4, 8, FLOORS + 32 * (uint16_t)(step_was > 4 ? 4 : step_was), C_GROUND, C_BLACK);
    } else if (room == 0x28 && m1.rocks != 2)
        bits_draw(80, 64, 4, 32, ROCKS, C_GROUND, KEEP);
    rocks_was = m1.rocks;
    rope_was = 0;
}

static void pass_1(void)
{
    uint8_t y, n;

    if (kind == 0x1E && room == 6 && ladder_was != m1.ladder_laid) {
        hole_1();
        room_show(112, GROUND, 32, 8);
    }
    if (kind == 0x1C && lift_was != m1.lift_y) {
        cable_1();
        room_show(136, 0, 8, 96);
    }
    if (kind == 0x20 && seam_was != seam_step()) {
        seam_1();
        room_show(216, 0, 16, 96);
    }
    if (kind == 0x18 && step_was != m1.floor_step) {
        step_was = m1.floor_step;
        bits_draw(160, GROUND, 4, 8, FLOORS + 32 * (uint16_t)(step_was > 4 ? 4 : step_was), C_GROUND, C_BLACK);
        room_show(160, GROUND, 32, 8);
    }
    /* The rope of the claw goes over the picture of the screen only. */
    if (room == 0x24 && rope_was != m1.rope) {
        rope_was = m1.rope;
        room_show(128, 0, 8, 80);
        for (y = 0; y != rope_was; ++y)
            screen_line(ROOM_TOP + y)[131] = C_METAL;
        for (n = 0; n != 6; ++n) {
            y = og(HOOK + n);
            for (step_was = 0; step_was != 8; ++step_was, y <<= 1)
                if (y & 0x80)
                    screen_line(ROOM_TOP + rope_was + n)[128 + step_was] = C_METAL;
        }
    }
    if (rocks_was != m1.rocks) {
        rocks_was = m1.rocks;
        if (rocks_was == 2)
            want_flash = 1;
    }
}

/* --- mission 2 --------------------------------------------------------------*/

#define DOOR_STEPS  0xD512      /* 6 addresses of 2 bytes by 16 lines */
#define LAMP        0xD971      /* 16 x 16 in columns: shut, then open */
#define LAMP_LINES  0xCD49
#define WHEEL_PLACE 0xCD79

static uint8_t phase_was[2], wheel_was;

static uint8_t phase(uint8_t door)
{
    if (door & (DOOR_OPENS_2 | DOOR_CLOSES_2))
        return door & 2 ? m2.door_step : 7 - m2.door_step;
    return door & 2 ? 7 : 0;
}

static void door_2(uint8_t right)
{
    uint8_t d = m2.door[room + right], n, k, y = 0, x = right ? 240 : 0;
    uint16_t at, from;

    if (!(d & 1))
        return;
    phase_was[right] = phase(d);
    at = DOOR_STEPS + 16 * (uint16_t)phase_was[right];
    for (n = 0; n != 6; ++n, at += 2) {
        from = og(at) | (uint16_t)og(at + 1) << 8;
        for (k = 0; k != 16; ++k, ++y, from += 2) {
            bits_draw(x + 8, y, 1, 1, from, FACE_LOW, C_BLACK);
            bits_draw(x, y, 1, 1, from + 1, FACE_LOW, C_BLACK);
        }
    }
    y = 49 + og(LAMP_LINES + room);
    columns_draw(right ? 224 : 16, y, 2, 16, LAMP + (d & 2 ? 32 : 0), C_METAL, KEEP);
}

static uint8_t wheel_2(void)
{
    uint8_t n = room - (room < 0x1C ? 0x0E : 0x1C);

    return (room < 0x1C ? m2.valve_low[n] : m2.valve_high[n]) & 1;
}

static void wheel_draw(void)
{
    wheel_was = wheel_2();
    columns_draw((16 + og(WHEEL_PLACE + room)) << 3, 64, 2, 16, LAMP + (wheel_was ? 32 : 0), C_METAL, C_BLACK);
}

static void room_2(void)
{
    door_2(0);
    door_2(1);
    if (kind == 0x2A)
        wheel_draw();
}

static void pass_2(void)
{
    uint8_t n;

    for (n = 0; n != 2; ++n)
        if ((m2.door[room + n] & 1) && phase_was[n] != phase(m2.door[room + n])) {
            door_2(n);
            room_show(n ? 240 : 0, 0, 16, 96);
            room_show(n ? 224 : 16, 48, 16, 48);
        }
    if (kind == 0x2A && wheel_was != wheel_2()) {
        wheel_draw();
        room_show((16 + og(WHEEL_PLACE + room)) << 3, 64, 16, 16);
    }
}

/* --- mission 4 --------------------------------------------------------------*/

#define DRAWER      0xD262      /* 16 x 16 in columns: shut, then open */
#define HANDLE      0xD3F2
#define WEIGHT      0xD2A2      /* 48 x 24 */
#define LEVER       0xD332
#define ROCKET_BOX  0xD372
#define SENSOR      0xD3B2
#define SPLAT       0xD402

static uint8_t signs_was, weight_was, splat_was;

static void switch_draw(uint8_t x, uint8_t y, uint16_t from, uint8_t on)
{
    columns_draw(x, y, 2, 16, from + (on ? 32 : 0), C_METAL, C_BLACK);
}

/* Everything in the room that can change, as one number. */
static uint8_t signs(void)
{
    switch (room) {
    case 0: return (m4.drawer[0] & 1) | (m4.drawer[1] & 2);
    case 14: return (m4.sensor[0] & 1) | (m4.sensor[1] & 2) | (m4.sensor[2] & 4);
    case 19: return (m4.gate & 1) | (m4.bridge & 2) | (m4.disarmed & 4);
    case 20: return m4.bridge & 1;
    case 23: return m4.gate & 1;
    case 24: return m4.film & 1;
    case 35: return m4.gate & 1;
    }
    return 0;
}

static void gate_4(void)
{
    uint8_t y;

    for (y = 56; y != 96; ++y)
        memset(room_line(y) + 248, m4.gate ? C_BLACK : y & 7 ? C_METAL + 1 : C_METAL, 8);
}

static void signs_draw(void)
{
    signs_was = signs();
    switch (room) {
    case 0:
        if (m4.drawer[0]) {
            columns_draw(80, 64, 1, 16, HANDLE, C_METAL, C_BLACK);
            columns_draw(88, 64, 2, 16, DRAWER + 32, C_METAL, C_BLACK);
        } else
            columns_draw(80, 64, 2, 16, DRAWER, C_METAL, C_BLACK);
        columns_draw(m4.drawer[1] ? 168 : 160, 64, 2, 16, DRAWER + (m4.drawer[1] ? 32 : 0), C_METAL, C_BLACK);
        break;
    case 14:
        switch_draw(136, 56, SENSOR, m4.sensor[0]);
        switch_draw(160, 56, SENSOR, m4.sensor[1]);
        switch_draw(184, 56, SENSOR, m4.sensor[2]);
        break;
    case 19:
        gate_4();
        if (m4.bridge)
            switch_draw(32, 64, ROCKET_BOX, m4.disarmed);
        break;
    case 20:
        switch_draw(32, 72, LEVER, m4.bridge);
        break;
    case 23:
        gate_4();
        break;
    case 24:
        switch_draw(224, 72, LEVER, m4.film);
        break;
    case 35:
        switch_draw(152, 64, LEVER, m4.gate);
    }
}

static void splat_4(void)
{
    uint8_t x = (uint8_t)(m4.glue_x + 16) >> 3;

    splat_was = m4.glue_room == room;
    if (splat_was)
        columns_draw(x << 3, 92, 2, 4, SPLAT, C_METAL, KEEP);
}

/* The two Thunderbirds that wait here are parts of the picture behind the
 * wheel, which has 32 bytes in a row. */
static void craft_4(uint8_t x, uint8_t y, uint8_t w, uint8_t rows, uint16_t from, uint8_t ink, uint8_t body)
{
    uint8_t *to, *end;

    for (; rows; --rows, ++y, from += 32) {
        bits_draw(x, y, w, 1, from, ink, KEEP);
        /* Between its outer lines it is solid. */
        to = room_line(y) + x;
        end = to + 8 * (uint16_t)w - 1;
        while (to != end && *to != ink)
            ++to;
        while (to != end && *end != ink)
            --end;
        for (; to != end; ++to)
            if (*to != ink)
                *to = body;
    }
}

static void room_4(void)
{
    signs_draw();
    splat_4();
    if (kind == 0x62)
        craft_4(168, 64, 11, 24, 0xBB30, C_GREEN, C_GREEN + 1);
    else if (kind == 0x64)
        craft_4(16, 56, 8, 40, 0xB632, C_METAL, C_METAL + 2);
    weight_was = 0;
}

static void pass_4(void)
{
    uint8_t y, x, n;

    if (signs_was != signs()) {
        signs_draw();
        room_show(0, 56, 256, 40);
    }
    if (m4.glue_room == room && !splat_was) {
        splat_4();
        room_show(0, 92, 256, 4);
    }
    /* A weight falls on the one who opened the wrong drawer. */
    if (kind == 0x52 && m4.desk == 2 && weight_was != m4.desk_step && m4.desk_step < 7) {
        weight_was = m4.desk_step;
        y = 32 + 8 * (weight_was > 5 ? 5 : weight_was);
        room_show(144, 24, 48, y - 24);
        columns_draw(144, y, 6, 24, WEIGHT, C_METAL, C_BLACK);
        room_show(144, y, 48, 24);
        if (y != 72) {              /* the picture behind it comes back */
            room_paint(mission_number, room);
            signs_draw();
        }
    }
    /* Lightning between the poles of the laser. */
    if (kind == 0x56) {
        n = m4.laser_on < 0x3F ? m4.laser_on : 0x3F;
        x = 84;
        for (y = 32; y != 96; ++y) {
            room_show(80, y, 16, 1);
            if (!n)
                continue;
            --n;
            x += (passes * 7 + y * 13 & 3) - (y & 1 ? 1 : 2);
            if (x < 80)
                x = 80;
            if (x > 94)
                x = 94;
            screen_line(ROOM_TOP + y)[x] = C_METAL;
        }
    }
}

/* --- all --------------------------------------------------------------------*/

void dress_room(void)
{
    switch (mission_number) {
    case 1: room_1(); break;
    case 2: room_2(); break;
    case 3: room_3(); break;
    default: room_4();
    }
}

void dress_pass(void)
{
    switch (mission_number) {
    case 1: pass_1(); break;
    case 2: pass_2(); break;
    case 3: pass_3(); break;
    default: pass_4();
    }
}

/* The people and the things, in hardware sprites of 256 colours.
 *
 * Patterns 0 to 23 are for the six things of the rules, 4 for each: a picture
 * of 24 x 24 in tiles of 16 x 16. Patterns 24 to 27 are for what lies in the
 * room. A pattern changes only when its picture does.
 *
 * The highest sprite is on top. Sprites 0 to 3 lie in the room, then come 4 for
 * each thing. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "mem/mem.h"
#include "sprite/sprite.h"
#include "view/view.h"

#define NONE    0xFE            /* no picture in the patterns */
#define NEAR    16              /* a longer way is a jump */

typedef struct {
    uint8_t x, y, picture, small;
} was_t;

static was_t was[6];            /* where they were in the last pass */
static uint8_t loaded[6], loaded_small[6], lying[4];

/* --- the patterns, made before a mission ------------------------------------
 *
 * A body is 4 patterns of 256 bytes, a head or an item 1. Heads come first and
 * the items after them, with an empty one between, as in the original. */
/* 8 bodies or 32 small ones are in a page. */
#define BODY_AT(n)  pattern_at(PAGE_BODIES + ((n) >> 3), (uint16_t)((n) & 7) << 10)
#define SMALL_AT(n) pattern_at(PAGE_SMALL + ((n) >> 5), (uint16_t)((n) & 31) << 8)

const uint8_t head_count[4] = { 25, 36, 21, 33 };
static const uint8_t body_count[4] = { 50, 41, 47, 49 };
static const uint8_t item_count[4] = { 13, 10, 8, 9 };

static uint8_t *pattern_at(uint8_t page, uint16_t off)
{
    ZXN_WRITE_MMU1(page);
    return SP_PTR(0x2000 | off);
}

/* A tile of 16 x 16 from a picture in columns of 8 pixels. */
static void tile_make(uint8_t *to, const uint8_t *from, uint8_t rows, uint8_t col, uint8_t line, uint8_t cols)
{
    uint8_t y, c;

    memset(to, CLEAR, 256);
    for (c = 0; c != 2 && col + c < cols; ++c)
        for (y = 0; y != 16 && line + y < rows; ++y)
            memcpy(to + ((uint16_t)y << 4) + (c << 3), from + 8 * ((uint16_t)(col + c) * rows + line + y), 8);
}

void patterns_make(void)
{
    uint8_t n, m = mission_number - 1, heads = head_count[m];
    const uint8_t *p;
    uint8_t *to;

    for (n = 0; n != body_count[m]; ++n) {
        p = body_at(n);
        to = BODY_AT(n);
        tile_make(to, p, 24, 0, 0, 3);
        tile_make(to + 256, p, 24, 2, 0, 3);
        tile_make(to + 512, p, 24, 0, 16, 3);
        tile_make(to + 768, p, 24, 2, 16, 3);
    }
    for (n = 0; n <= heads + item_count[m]; ++n) {
        to = SMALL_AT(n);
        if (n == heads) {
            memset(to, CLEAR, 256);
            continue;
        }
        p = n < heads ? head_at(n) : item_at(n - heads);
        tile_make(to, p, 16, 0, 0, 2);
    }
    memset(loaded, NONE, sizeof loaded);
}

static void body_load(uint8_t n, uint8_t picture)
{
    const uint8_t *p = BODY_AT(picture);

    z80_outp(0x303B, n << 2);
    z80_otir(p, 0x5B, 0);
    z80_otir(p + 256, 0x5B, 0);
    z80_otir(p + 512, 0x5B, 0);
    z80_otir(p + 768, 0x5B, 0);
}

static void small_load(uint8_t pattern, uint8_t picture)
{
    const uint8_t *p = SMALL_AT(picture);

    z80_outp(0x303B, pattern);
    z80_otir(p, 0x5B, 0);
}

void sprites_off(void)
{
    uint8_t n;

    z80_outp(0x303B, 0);
    for (n = 0; n != 28; ++n) {
        z80_outp(0x57, 0);
        z80_outp(0x57, 0);
        z80_outp(0x57, 0);
        z80_outp(0x57, 0);
    }
    for (n = 0; n != 6; ++n)
        was[n].picture = NOTHING;
    memset(lying, 0, sizeof lying);
}

void sprites_start(void)
{
    memset(loaded, NONE, sizeof loaded);
    sprites_off();
    sp_spr_hide_all(0, 0);
}

static uint8_t colours;         /* the palette offset of the owner, 64 indexes each */

static void put(uint8_t pattern, uint16_t x, uint8_t y, uint8_t turned)
{
    x += 32;
    z80_outp(0x57, (uint8_t)x);
    z80_outp(0x57, y + 32);
    z80_outp(0x57, colours | (turned ? 0x08 : 0) | (uint8_t)(x >> 8));
    z80_outp(0x57, 0x80 | pattern);
}

static void put_none(void)
{
    z80_outp(0x57, 0);
    z80_outp(0x57, 0);
    z80_outp(0x57, 0);
    z80_outp(0x57, 0);
}

/* The new pictures of this pass. */
void sprites_pass(void)
{
    uint8_t n, k, picture, found;
    const thing_t *t = things;
    const uint8_t *o;

    for (n = 0; n != 6; ++n, ++t) {
        picture = t->picture & 0x7F;
        if (picture == NOTHING)
            continue;
        if (loaded[n] != picture || loaded_small[n] != t->small) {
            loaded[n] = picture;
            loaded_small[n] = t->small;
            if (t->small)
                small_load(n << 2, picture);
            else
                body_load(n, picture);
        }
        if (was[n].picture == NOTHING || was[n].small != t->small
            || (uint8_t)(t->x - was[n].x + NEAR) > 2 * NEAR
            || (uint8_t)(t->y - was[n].y + NEAR) > 2 * NEAR) {
            was[n].x = t->x;
            was[n].y = t->y;
        }
    }
    if (want_objects) {
        want_objects = 0;
        found = 0;
        z80_outp(0x303B, 0);
        for (o = objects; *o != 0xFF && found != 4; o += 2) {
            k = *o >> 4;
            if (!k || o[1] != room)
                continue;
            if (lying[found] != k) {
                lying[found] = k;
                small_load(24 + found, head_count[mission_number - 1] + k);
            }
            z80_outp(0x303B, found);
            colours = 0;
            put(24 + found, (*o & 15) << 4, (uint8_t)(0x68 + ROOM_TOP - 24), 0);
            ++found;
        }
        for (; found != 4; ++found) {
            z80_outp(0x303B, found);
            put_none();
        }
    }
}

/* part of the way, 0 to PASS, from the old place to the new one. */
static uint8_t between(uint8_t from, uint8_t to, uint8_t part)
{
    int8_t way = (int8_t)(to - from);

    if (part >= PASS || !way)
        return to;
    if (way < 0)
        return from - (uint8_t)((uint16_t)(uint8_t)-way * part / PASS);
    return from + (uint8_t)((uint16_t)(uint8_t)way * part / PASS);
}

void sprites_frame(uint8_t part)
{
    uint8_t n, y, at, turned, heads = head_count[mission_number - 1];
    uint16_t x;
    const thing_t *t = things;
    was_t *w = was;

    z80_outp(0x303B, 4);
    for (n = 0; n != 6; ++n, ++t, ++w) {
        at = n << 2;
        turned = t->picture & TURNED;
        if ((t->picture & 0x7F) == NOTHING) {
            put_none();
            put_none();
            put_none();
            put_none();
        } else {
            x = between(w->x, t->x, part);
            y = between(w->y, t->y, part) + ROOM_TOP - 24;
            colours = t->owner << 6;
            if (t->small) {
                /* An item has its own colours. */
                if ((t->picture & 0x7F) > heads)
                    colours = 0;
                put(at, x, y, turned);
                put_none();
                put_none();
                put_none();
            } else {
                put(at, turned ? x + 8 : x, y, turned);
                put(at + 1, turned ? x - 8 : x + 16, y, turned);
                put(at + 2, turned ? x + 8 : x, y + 16, turned);
                put(at + 3, turned ? x - 8 : x + 16, y + 16, turned);
            }
        }
        if (part >= PASS) {
            w->x = t->x;
            w->y = t->y;
            w->picture = t->picture;
            w->small = t->small;
        }
    }
}

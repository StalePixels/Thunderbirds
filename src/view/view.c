/* Layer 2, the room and the time of a pass. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "copper/copper.h"
#include "dma/dma.h"
#include "mem/mem.h"
#include "sprite/sprite.h"
#include "spooge.h"
#include "beep/speaker.h"
#include "view/view.h"

static place_t tiles[2][2];
static uint8_t shown_room, shown_mission;
static uint8_t pass_from, line_from;

/* --- places -----------------------------------------------------------------*/

uint8_t *screen_line(uint8_t y)
{
    ZXN_WRITE_MMU1(PAGE_L2 + (y >> 5));
    return SP_PTR(0x2000 | (uint16_t)(y & 31) << 8);
}

uint8_t *room_line(uint8_t y)
{
    ZXN_WRITE_MMU1(PAGE_ROOM + (y >> 5));
    return SP_PTR(0x2000 | (uint16_t)(y & 31) << 8);
}

static const uint8_t *art(const place_t *p, uint16_t off)
{
    off += p->off;
    ZXN_WRITE_MMU0(p->page + (uint8_t)(off >> 13));
    return SP_PTR(off & 0x1FFF);
}

const uint8_t *tile_art(uint8_t set, uint8_t n)
{
    return art(&tiles[set][n >> 7], 64 * (uint16_t)(n & 127));
}

static const uint8_t *nth(uint16_t n)
{
    pic_t p;

    pic_get(n, &p);
    ZXN_WRITE_MMU0(p.page);
    return SP_PTR(p.off);
}

static uint16_t body_pic, head_pic, item_pic;

const uint8_t *body_at(uint8_t n)
{
    return nth(body_pic + n);
}

const uint8_t *head_at(uint8_t n)
{
    return nth(head_pic + n);
}

const uint8_t *item_at(uint8_t n)
{
    return nth(item_pic + n - 1);
}

const uint8_t *letter(uint8_t c)
{
    ZXN_WRITE_MMU0(PAGE_MORE);
    return SP_PTR(AT_FONT) + 8 * (uint16_t)(uint8_t)(c - 32);
}

/* --- the start --------------------------------------------------------------*/

void *view_start(void)
{
    shown_mission = 0;
    ZXN_NEXTREG(0x68, 0x80);            /* no ULA */
    ZXN_WRITE_MMU0(PAGE_MORE);          /* the ROM's letters are at 0x3D00 now */
    memcpy(SP_PTR(AT_FONT), SP_PTR(0x3D00), 768);
    sp_spr_transparency_set(CLEAR);
    sp_spr_layers_set(0x01);            /* sprites on, over Layer 2 */
    sp_spr_clip_set(0, 255, ROOM_TOP, (uint8_t)(ROOM_TOP + ROOM_LINES - 1));
    sprites_start();
    return 0;
}

static const uint16_t first_tiles[4] = { PIC_TILES1_SET0_0, PIC_TILES2_SET0_0, PIC_TILES3_SET0_0, PIC_TILES4_SET0_0 };
static const uint16_t first_bodies[4] = { PIC_BODIES1_00, PIC_BODIES2_00, PIC_BODIES3_00, PIC_BODIES4_00 };
static const uint16_t first_heads[4] = { PIC_HEADS1_00, PIC_HEADS2_00, PIC_HEADS3_00, PIC_HEADS4_00 };
static const uint16_t first_items[4] = { PIC_ITEMS1_01, PIC_ITEMS2_01, PIC_ITEMS3_01, PIC_ITEMS4_01 };

static uint8_t dark_was;

/* The second half of the room's palette is the first one again, in front of
 * the sprites. The copper is off here. */
static void priority_colours(void)
{
    uint8_t n = 0, high, low;
    uint8_t *keep = SP_PTR(AT_COLOURS);

    ZXN_WRITE_MMU0(PAGE_MORE);
    do {
        ZXN_NEXTREG(0x43, 0x14);        /* writes palette 0, and 1 shows */
        ZXN_NEXTREGA(0x40, n);
        *keep++ = high = ZXN_READ_REG(0x41);
        *keep++ = low = ZXN_READ_REG(0x44) & 1;
        ZXN_NEXTREGA(0x40, n | 0x80);
        ZXN_NEXTREGA(0x44, high);
        ZXN_NEXTREGA(0x44, low | 0x80);
    } while (++n != 128);
}

void *view_mission(void)
{
    uint8_t n, m = mission_number - 1;
    pic_t p;

    for (n = 0; n != 4; ++n) {
        pic_get(first_tiles[m] + n, &p);
        tiles[n >> 1][n & 1].page = p.page;
        tiles[n >> 1][n & 1].off = p.off;
    }
    body_pic = first_bodies[m];
    head_pic = first_heads[m];
    item_pic = first_items[m];
    priority_colours();
    patterns_make();
    dark_was = 0;
    return 0;
}

/* The copper changes the palette at the room and plays the effects
 * (src/beep/speaker.c), or it is off. */
static void split_on(void)
{
    sp_copper_mode(SP_COPPER_FRAME);
}

static void screen_copy(uint8_t from, uint8_t to)
{
    uint8_t y, n;

    for (y = from; y != to; y += n) {
        n = 32 - (y & 31);
        if (n > to - y)
            n = to - y;
        ZXN_WRITE_MMU0(PAGE_SCREEN + (y >> 5));
        sp_dma_copy(SP_PTR((uint16_t)(y & 31) << 8), screen_line(y), (uint16_t)n << 8);
    }
}

void *view_dark(void)
{
    uint8_t y;

    sprites_off();
    sp_copper_mode(SP_COPPER_STOP);
    for (y = 0; y != 192; ++y)
        sp_dma_fill(screen_line(y), 256, 1);    /* black in all palettes */
    return 0;
}

void *view_screen(void)
{
    sprites_off();
    sp_copper_mode(SP_COPPER_STOP);
    ZXN_NEXTREG(0x43, 0x04);
    screen_copy(0, 192);
    return 0;
}

void *view_panel(void)
{
    screen_copy(0, ROOM_TOP);
    shown_room = 0xFF;
    panel_fresh();
    line_moved = 1;
    return 0;
}

void *view_leave(void)
{
    sprites_off();
    sp_copper_mode(SP_COPPER_STOP);
    return 0;
}

/* --- the room ---------------------------------------------------------------*/

void box(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t c)
{
    for (; h; --h, ++y)
        sp_dma_fill(screen_line(y) + x, w, c);
}

/* A line under water: the same picture with bit 6 of each colour set. n is 1 to
 * 256.
 *
 * for (; n; --n)
 *     *to++ = *from++ | 0x40; */
static void wet_copy(const uint8_t *from, uint8_t *to, uint16_t n) __preserves_regs(iyh, iyl) __z88dk_callee __naked
{
    (void)from;
    (void)to;
    (void)n;
    __asm
    pop af                      ; the return address
    pop hl                      ; from
    pop de                      ; to
    pop bc                      ; n
    push af
    ld b,c                      ; 0 is 256
wet_next:
    ld a,(hl)
    or 0x40
    ld (de),a
    inc hl
    inc de
    djnz wet_next
    ret
    __endasm;
}

/* How many lines of the room are over the water. */
static uint8_t dry_lines(void)
{
    uint8_t deep = mission_number == 1 ? m1.depth : mission_number == 2 ? m2.depth : 0;

    return deep < 2 ? ALL_LINES : ALL_LINES - deep;
}

static uint8_t dry;

void room_show(uint8_t x, uint8_t y, uint16_t w, uint8_t h)
{
    uint8_t to;

    for (; h; --h, ++y) {
        to = y + ROOM_TOP;
        ZXN_WRITE_MMU0(PAGE_ROOM + (y >> 5));
        if (y >= dry)
            wet_copy(SP_PTR((uint16_t)(y & 31) << 8 | x), screen_line(to) + x, w);
        else
            sp_dma_copy(SP_PTR((uint16_t)(y & 31) << 8 | x), screen_line(to) + x, w);
    }
}

/* The lines that got wet or dry since the last pass. */
static void water_pass(void)
{
    uint8_t now = dry_lines(), was = dry;

    if (now == was)
        return;
    dry = now;
    if (now < was)
        room_show(0, now, 256, was - now);
    else
        room_show(0, was, 256, now - was);
}

/* In the dark the room has only blue. The colours are kept to come back. */
static void dark_pass(void)
{
    uint8_t dark = mission_number == 1 && !m1.lit_shown, n, c, high, low;
    const uint8_t *keep = SP_PTR(AT_COLOURS);

    if (dark == dark_was)
        return;
    dark_was = dark;
    ZXN_WRITE_MMU0(PAGE_MORE);
    sp_copper_mode(SP_COPPER_STOP);
    ZXN_NEXTREG(0x43, 0x10);
    for (n = 0; n != 128; ++n) {
        high = *keep++;
        low = *keep++;
        if (dark) {
            c = (high >> 5) + (high >> 2 & 7) * 2 + ((high & 3) << 1 | low);
            c >>= 2;                    /* 0 to 7 */
            high = c >> 1;
            low = c & 1;
            if (c > 5)
                high |= 1 << 2;
        }
        ZXN_NEXTREGA(0x40, n);
        ZXN_NEXTREGA(0x44, high);
        ZXN_NEXTREGA(0x44, low);
        ZXN_NEXTREGA(0x40, n | 0x80);
        ZXN_NEXTREGA(0x44, high);
        ZXN_NEXTREGA(0x44, low | 0x80);
    }
    split_on();
}

void room_draw(void)
{
    dry = dry_lines();
    room_paint(mission_number, room);
    dress_room();
    frame_wait();
    sprites_off();              /* the old room showed until now */
    split_on();
    room_show(0, 0, 256, ALL_LINES);
}

/* --- time -------------------------------------------------------------------*/

static void line_time(void)
{
    while ((uint8_t)(ticks - line_from) >= STEP) {
        line_from += STEP;
        line_step();
    }
    if (line_moved) {
        line_moved = 0;
        line_show();
    }
}

void *view_wait(void)
{
    frame_wait();
    if ((uint8_t)(ticks - line_from) > 60)
        line_from = ticks;
    line_time();
    panel_pass();
    return 0;
}

/* A pass has 18 parts of time. Things go to their new places in it. */
void *view_pass(void)
{
    uint8_t gone, n;

    if (want_quiet) {
        want_quiet = 0;
        line_clear();
    }
    if (want_message) {
        line_clear();
        line_say(want_message - 1);
        want_message = 0;
    }
    if (want_room) {
        want_room = 0;
        /* The original draws the same room again and again when only the other
         * character has a light. Once is enough. */
        if (room != shown_room) {
            shown_room = room;
            room_draw();
            pass_from = line_from = ticks;
        }
    }
    if (want_sound) {
        n = (uint8_t)(want_sound - 1) >> 1;
        want_sound = 0;
        if (n != 12 || m2.door_step == 6)   /* 12 is a door that starts to move */
            speaker_wants = n + 1;
    }
    dress_pass();
    water_pass();
    dark_pass();
    sprites_pass();
    panel_pass();
    if ((uint8_t)(ticks - pass_from) > 60)
        pass_from = line_from = ticks;
    for (;;) {
        frame_wait();
        gone = ticks - pass_from;
        sprites_frame(gone >= PASS ? PASS : gone);
        line_time();
        if (gone >= PASS)
            break;
    }
    pass_from += PASS;
    return 0;
}

/* The pages before a mission: title, controls, password and equipment. They use
 * the palette of the panel, so the copper is off. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "copper/copper.h"
#include "dma/dma.h"
#include "mem/mem.h"
#include "sprite/sprite.h"
#include "view/view.h"

#define TITLE_TOP   88          /* the line of missions in the title */
#define TITLE_ROWS  26

/* What the original has for its pages. */
typedef struct {
    uint16_t controls[3];       /* the menu, for each choice */
    uint16_t owners, name;
    uint16_t picture, colours;  /* behind the wheel. 0: none */
    uint16_t wheel;             /* 36 places */
    uint8_t wheel_from;         /* a place's y is counted up from here */
    uint8_t item[6];
} pages_t;

static const pages_t pages[4] = {
    { { 0xE498, 0xE579, 0xE65A }, 0xE73B, 0xE77E, 0, 0, 0xC772, 0x98, { 1, 2, 4, 5, 6, 7 } },
    { { 0xE49D, 0xE57E, 0xE65F }, 0xE740, 0xE783, 0xB8AA, 0xC5AA, 0xC74A, 0x98, { 3, 3, 4, 6, 5, 7 } },
    { { 0xE49D, 0xE57E, 0xE65F }, 0xE740, 0xE783, 0xAFC9, 0xBCC9, 0xAF81, 0x97, { 2, 3, 5, 6, 7, 4 } },
    { { 0xE49D, 0xE57E, 0xE65F }, 0xE740, 0xE783, 0xB31B, 0xC01B, 0xC434, 0x98, { 1, 1, 3, 2, 4, 5 } }
};

#define TEXT_WRONG      0xE1C8
#define TEXT_RIGHT      0xE1F0
#define TEXT_PASSWORD   0xE20D
#define PASSWORD        0xE7A9

static void keys_up(void)
{
    do
        frame_wait();
    while (any_key());
}

static void page_clear(void)
{
    sprites_off();
    sp_copper_mode(SP_COPPER_STOP);
    ZXN_NEXTREG(0x43, 0x04);
    box(0, ROOM_TOP, 256, 192 - ROOM_TOP, D_BLACK);
}

/* --- title ------------------------------------------------------------------*/

/* The two lines of missions take turns. The picture of side B has only its own
 * line drawn here, over the picture of side A, which the start-up shows. */
void *page_title(void)
{
    uint8_t k, n = 0, y, second = 0;

    keys_up();
    for (;;) {
        frame_wait();
        k = row(3) & 0x0F;
        if (k)
            return (void *)(uint16_t)(k & 1 ? 1 : k & 2 ? 2 : k & 4 ? 3 : 4);
        if (++n < 120)
            continue;
        n = 0;
        second = !second;
        /* The first line is kept in the pages of the room. */
        for (y = 0; y != TITLE_ROWS; ++y) {
            if (second) {
                ZXN_WRITE_MMU0(PAGE_SCREEN + ((TITLE_TOP + y) >> 5));
                sp_dma_copy(SP_PTR((uint16_t)((TITLE_TOP + y) & 31) << 8 | 16), screen_line(TITLE_TOP + y) + 16, 216);
            } else {
                ZXN_WRITE_MMU0(PAGE_ROOM);
                sp_dma_copy(SP_PTR((uint16_t)y << 8 | 16), screen_line(TITLE_TOP + y) + 16, 216);
            }
        }
    }
}

/* Keeps the line of the first picture. */
void *page_title_keep(void)
{
    uint8_t y;

    for (y = 0; y != TITLE_ROWS; ++y) {
        ZXN_WRITE_MMU0(PAGE_L2 + ((TITLE_TOP + y) >> 5));
        ZXN_WRITE_MMU1(PAGE_ROOM);
        sp_dma_copy(SP_PTR((uint16_t)((TITLE_TOP + y) & 31) << 8), SP_PTR(0x2000 | (uint16_t)y << 8), 256);
    }
    return 0;
}

/* --- controls ---------------------------------------------------------------*/

void *page_controls(void)
{
    const pages_t *p = &pages[mission_number - 1];
    uint8_t k, was = 0xFF;

    page_clear();
    orig_text(p->name);
    orig_text(p->owners);
    keys_up();
    for (;;) {
        if (was != control) {
            was = control;
            orig_text(p->controls[control]);
        }
        frame_wait();
        keys_read();
        k = row(3);
        if (k & 1)
            control = CONTROL_KEYS;
        else if (k & 2)
            control = CONTROL_INTERFACE2;
        else if (k & 4)
            control = CONTROL_KEMPSTON;
        if (key_leave)
            return (void *)1;
        if ((keys_now & FIRE) || (row(4) & 1) || ((row(7) & 1) && !(row(0) & 1)))
            break;
    }
    keys_up();
    return 0;
}

/* --- password ---------------------------------------------------------------*/

void *page_password(void)
{
    char word[9];
    uint8_t n = 0, k, right;

    page_clear();
    orig_text(pages[mission_number - 1].name);
    orig_text(TEXT_PASSWORD);
    memset(word, ' ', 8);
    word[8] = 0;
    keys_up();
    while (n != 8) {
        frame_wait();
        letter_at(16 + 8 * n, 19 * 8, frames & 16 ? '_' : ' ', D_YELLOW, D_BLACK);
        k = letter_down();
        if (k == ' ' && (row(0) & 1))
            return (void *)2;
        if (k == 8) {
            if (n) {
                letter_at(16 + 8 * n, 19 * 8, ' ', D_YELLOW, D_BLACK);
                word[--n] = ' ';
            }
        } else if (k >= 'A') {
            word[n] = k;
            letter_at(16 + 8 * n, 19 * 8, k, D_YELLOW, D_BLACK);
            ++n;
        } else
            continue;
        keys_up();
    }
    right = 1;
    for (n = 0; n != 8; ++n)
        if (og(PASSWORD + n) != (uint8_t)word[n])
            right = 0;
    box(0, 17 * 8, 256, 24, D_BLACK);
    orig_text(right ? TEXT_RIGHT : TEXT_WRONG);
    for (n = 60; n; --n)
        frame_wait();
    if (!right) {
        while (!any_key())
            ;
        keys_up();
    }
    return (void *)(uint16_t)right;
}

/* --- equipment --------------------------------------------------------------*/

static const uint8_t hues[8] = { D_DARK, D_BLUE_LOW, D_RED, D_ROSE, D_GREEN, D_BLUE, D_YELLOW, D_WHITE };

/* The picture behind the wheel, in its own colours. */
static void wheel_picture(void)
{
    const pages_t *p = &pages[mission_number - 1];
    uint8_t y, x, n, bits, c, ink, paper;
    uint8_t *to;

    if (!p->picture)
        return;
    for (y = 0; y != 104; ++y)
        for (x = 0; x != 32; ++x) {
            c = og(p->colours + ((uint16_t)(y >> 3) << 5) + x);
            ink = hues[c & 7];
            paper = c & 0x38 ? hues[c >> 3 & 7] : D_BLACK;
            bits = og(p->picture + ((uint16_t)y << 5) + x);
            to = screen_line(ROOM_TOP + y) + 8 * (uint16_t)x;
            for (n = 8; n; --n, bits <<= 1)
                *to++ = bits & 0x80 ? ink : paper;
        }
}

/* Six items go round. The one at the front is taken with fire. The wheel
 * needs all six things, so nobody else is in this picture. */
static uint8_t wheel_place[6], wheel_item[6];

static void wheel_show(void)
{
    const pages_t *p = &pages[mission_number - 1];
    uint8_t n;
    uint16_t at;

    for (n = 0; n != 6; ++n) {
        at = p->wheel + 2 * (uint16_t)wheel_place[n];
        things[n].x = og(at);
        things[n].y = p->wheel_from - og(at + 1);
        things[n].picture = wheel_item[n] ? head_count[mission_number - 1] + wheel_item[n] : NOTHING;
        things[n].small = 0xFF;
        things[n].owner = 0;
    }
}

static uint8_t wheel_take(uint8_t *item)
{
    uint8_t n, way = RIGHT, k;

    for (;;) {
        wheel_show();
        sprites_pass();
        for (n = 2; n; --n) {
            view_wait();
            sprites_frame(PASS);
        }
        keys_read();
        if (key_leave)
            return 0;
        if (wheel_place[0] % 6 == 3) {
            if ((row(6) & 1) || (keys_now & FIRE)) {
                for (n = 0; n != 6; ++n)
                    if (things[n].y >= 0x67)
                        break;
                if (n != 6 && wheel_item[n]) {
                    *item = wheel_item[n];
                    wheel_item[n] = 0;
                    want_panel = 1;
                    do {
                        view_wait();
                        keys_read();
                    } while ((row(6) & 1) || (keys_now & FIRE));
                    return 1;
                }
                continue;
            }
            k = keys() & (LEFT | RIGHT);
            if (!k)
                continue;
            way = k;
        }
        for (n = 0; n != 6; ++n)
            if (way == LEFT)
                wheel_place[n] = wheel_place[n] == 35 ? 0 : wheel_place[n] + 1;
            else
                wheel_place[n] = wheel_place[n] ? wheel_place[n] - 1 : 35;
    }
}

void *page_wheel(void)
{
    const pages_t *p = &pages[mission_number - 1];
    uint8_t n;

    page_clear();
    wheel_picture();
    items_fresh();
    want_panel = 1;
    sp_spr_clip_set(0, 255, ROOM_TOP, (uint8_t)191);
    who[0].item[0] = who[0].item[1] = who[1].item[0] = who[1].item[1] = 0;
    for (n = 0; n != 6; ++n) {
        wheel_place[n] = 6 * n;
        wheel_item[n] = p->item[n];
    }
    for (n = 0; n != 4; ++n) {
        hot = &who[n >> 1];
        who[n >> 1].chosen = n & 1;
        if (!(n & 1)) {
            line_clear();
            line_say(5 + (n >> 1));
        }
        if (!wheel_take(&who[n >> 1].item[n & 1]))
            return (void *)1;
    }
    hot = &who[0];
    who[0].chosen = who[1].chosen = 0;
    sprites_off();
    sp_spr_clip_set(0, 255, ROOM_TOP, (uint8_t)(ROOM_TOP + ROOM_LINES - 1));
    line_clear();
    return 0;
}

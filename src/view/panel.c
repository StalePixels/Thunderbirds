/* The panel: faces, items, health, clock, and the message line. */
#include <stdint.h>
#include <string.h>

#include "dma/dma.h"
#include "mem/mem.h"
#include "view/view.h"

#define ROLLS   24

/* What the original has for its panel. */
typedef struct {
    uint16_t face[2];           /* 24 x 24 */
    uint16_t hand;              /* 16 pictures of 16 x 16 */
    uint16_t digits;            /* 8 bytes each */
} panel_t;

static const panel_t panels[4] = {
    { { 0xA46B, 0xA473 }, 0xA670, 0xA5E1 },
    { { 0x96AD, 0x96B5 }, 0x9886, 0x9823 },
    { { 0x8ECB, 0x8ED3 }, 0x90D0, 0x9041 },
    { { 0x91DD, 0x91E5 }, 0x93E2, 0x9353 }
};

static const uint8_t face_x[2] = { 16, 96 };
static uint8_t health_was[2], state_was[2], hand_was, time_was, hot_was;
static uint8_t items_was[4], fresh;

static void byte_draw(uint8_t *to, uint8_t bits, uint8_t ink, uint8_t paper)
{
    uint8_t n;

    for (n = 8; n; --n, bits <<= 1)
        *to++ = bits & 0x80 ? ink : paper;
}

/* --- faces ------------------------------------------------------------------*/

static uint16_t noise = 0x5A21;

static uint8_t noise_next(void)
{
    noise = noise << 1 ^ (noise & 0x8000 ? 0x1021 : 0);
    return (uint8_t)noise;
}

static void face_draw(uint8_t n)
{
    uint16_t at = panels[mission_number - 1].face[n], from;
    uint8_t y, k, line, bits, ink, w = 0, bar = 0;
    const monitor_t *m = &monitors[n];
    uint8_t *to;

    from = og(at + 2) | (uint16_t)og(at + 3) << 8;
    ink = hot == &who[n] ? D_WHITE : D_GREY;
    if (m->state == MON_CLOSES)
        bar = 12 - m->step;
    for (y = 0; y != 24; ++y) {
        to = screen_line(16 + y) + face_x[n];
        if (m->state < MON_COMES || m->state > MON_STATIC && m->state != MON_FACE) {
            memset(to, D_BLACK, 24);
            if (bar && (y == 11 || y == 12)) {
                w = bar << 1;
                memset(to + 12 - bar, D_WHITE, w);
            }
            continue;
        }
        line = y;
        if (m->state == MON_COMES) {
            line += m->step;
            if (line >= ROLLS)
                line -= ROLLS;
        }
        for (k = 0; k != 3; ++k, to += 8) {
            bits = og(from + 3 * (uint16_t)line + k);
            if (m->state == MON_STATIC)
                bits |= noise_next();
            byte_draw(to, bits, ink, D_BLACK);
        }
    }
}

/* --- items ------------------------------------------------------------------*/

static void item_draw(uint8_t x, uint8_t y, uint8_t item, uint8_t back)
{
    uint8_t c, r, k, p;
    const uint8_t *from = 0;
    uint8_t *to;

    if (item)
        from = item_at(item);
    for (r = 0; r != 16; ++r) {
        to = screen_line(y + r) + x;
        for (c = 0; c != 2; ++c)
            for (k = 0; k != 8; ++k) {
                p = from ? from[(uint16_t)((uint16_t)c << 7 | r << 3) + k] : CLEAR;
                *to++ = p == CLEAR ? back : p;
            }
    }
}

/* Those that changed. */
static void items_draw(void)
{
    uint8_t n, k, now, chosen;
    uint8_t *was = items_was;

    for (n = 0; n != 2; ++n)
        for (k = 0; k != 2; ++k, ++was) {
            chosen = hot == &who[n] && !who[n].chosen == !k;
            now = who[n].item[k] | (chosen ? 0x80 : 0);
            if (fresh || *was != now) {
                *was = now;
                item_draw(n ? 128 : 48, k ? 32 : 8, who[n].item[k], chosen ? D_BLUE_LOW : D_BLACK);
            }
        }
}

/* --- health and time --------------------------------------------------------*/

static void health_draw(uint8_t n)
{
    uint8_t h = who[n].health >> 3, y, c;
    uint8_t *to;

    for (y = 0; y != 29; ++y) {
        to = screen_line(19 + y) + (n ? 152 : 72);
        c = D_DARK;
        if (y >= 29 - h)
            c = h > 12 ? D_GREEN : h > 6 ? D_YELLOW : D_RED;
        memset(to, c, 8);
        if (c != D_DARK) {
            to[0] = c + 1;
            to[7] = c + 1;
        }
    }
}

static void clock_draw(void)
{
    const panel_t *p = &panels[mission_number - 1];
    uint16_t from = p->hand + 32 * (uint16_t)(15 - time_hand);
    uint8_t y, a, b;
    uint8_t *to;

    for (y = 0; y != 16; ++y) {
        to = screen_line(24 + y) + 232;
        byte_draw(to, og(from), D_YELLOW, D_BLACK);
        byte_draw(to + 8, og(from + 1), D_YELLOW, D_BLACK);
        from += 2;
    }
    if (time_was == time_shown && !time_roll)
        return;
    time_was = time_shown;
    /* The digits roll down to the next number. */
    a = time_shown ? time_shown - 1 : 0;
    b = time_left ? time_left - 1 : 0;
    for (y = 0; y != 8; ++y) {
        to = screen_line(48 + y) + 232;
        from = p->digits + 8 * (uint16_t)(a / 10) + y;
        if (a / 10 != b / 10)
            from -= time_roll;
        byte_draw(to, og(from), D_BLACK, D_WHITE);
        from = p->digits + 8 * (uint16_t)(a % 10) + y;
        if (a != b)
            from -= time_roll;
        byte_draw(to + 8, og(from), D_BLACK, D_WHITE);
    }
}

/* --- all --------------------------------------------------------------------*/

void line_show(void)
{
    uint8_t y, x;
    const uint8_t *p;
    uint8_t *to;

    for (y = 0; y != 8; ++y) {
        p = line_bits[y];
        to = screen_line(56 + y) + 16;
        for (x = 18; x; --x, to += 8)
            byte_draw(to, *p++, D_YELLOW, D_BLACK);
    }
}

void items_fresh(void)
{
    memset(items_was, 0x7F, sizeof items_was);
}

void panel_fresh(void)
{
    fresh = 1;
    time_was = 0xFF;
}

void panel_pass(void)
{
    uint8_t n, all = fresh, changed = hot_was != (hot == &who[1]);

    if (all || want_panel || changed) {
        want_panel = 0;
        items_draw();
        fresh = 0;
    }
    hot_was = hot == &who[1];
    for (n = 0; n != 2; ++n) {
        if (all || health_was[n] != who[n].health) {
            health_was[n] = who[n].health;
            health_draw(n);
        }
        if (all || changed || state_was[n] != monitors[n].state
            || (monitors[n].state != MON_FACE && monitors[n].state != MON_OFF)) {
            state_was[n] = monitors[n].state;
            face_draw(n);
        }
    }
    if (all || hand_was != time_hand) {
        hand_was = time_hand;
        clock_draw();
    }
}

/* --- letters ----------------------------------------------------------------*/

void letter_at(uint8_t x, uint8_t y, uint8_t c, uint8_t ink, uint8_t paper)
{
    const uint8_t *f = letter(c);
    uint8_t n, bits;

    for (n = 0; n != 8; ++n) {
        bits = *f++;
        if (n > 3)
            bits |= (uint8_t)(bits << 1) | bits >> 7;
        byte_draw(screen_line(y + n) + x, bits, ink, paper);
    }
}

void text_at(uint8_t x, uint8_t y, const char *s, uint8_t ink, uint8_t paper)
{
    for (; *s; ++s, x += 8)
        letter_at(x, y, *s, ink, paper);
}

/* A text of the original's menus: a byte below 32 is a column and a row comes
 * after it, and one with bit 7 ends it. */
void orig_text(uint16_t from)
{
    uint8_t c, x = 0, y = 0, hue = D_GREEN;

    for (;;) {
        c = og(from++);
        if (c & 0x80)
            return;
        if (c < 32) {
            x = c;
            y = og(from++);
            continue;
        }
        if (c == '*') {
            letter_at(x << 3, y << 3, c, hue, D_BLACK);
            if (++hue > D_BLUE)
                hue = D_GREEN;
        } else
            letter_at(x << 3, y << 3, c, D_WHITE, D_BLACK);
        if (++x == 32) {
            x = 0;
            ++y;
        }
    }
}

void columns_draw(uint8_t x, uint8_t y, uint8_t cols, uint8_t rows, uint16_t from, uint8_t ink, uint8_t paper)
{
    uint8_t k;

    for (; cols; --cols, x += 8)
        for (k = 0; k != rows; ++k)
            bits_draw(x, y + k, 1, 1, from++, ink, paper);
}

void bits_draw(uint8_t x, uint8_t y, uint8_t w, uint8_t rows, uint16_t from, uint8_t ink, uint8_t paper)
{
    uint8_t k, n, bits;
    uint8_t *to;

    for (; rows; --rows, ++y) {
        to = room_line(y) + x;
        for (k = w; k; --k) {
            bits = og(from++);
            for (n = 8; n; --n, ++to, bits <<= 1)
                if (bits & 0x80)
                    *to = ink;
                else if (paper != KEEP)
                    *to = paper;
        }
    }
}

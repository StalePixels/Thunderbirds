/* The message line. */
#include <stdint.h>
#include <string.h>

#include "view/view.h"

uint8_t line_bits[8][19], line_moved;

static uint16_t line_at;            /* the text that comes */
static uint8_t line_pixel;
static const uint16_t line_texts[4] = { 0xA870, 0x9AB2, 0x92D0, 0x95E2 };

void line_clear(void)
{
    memset(line_bits, 0, sizeof line_bits);
    line_at = 0;
    line_pixel = 0;
    line_moved = 1;
    message_on = 0;
    message_rest = 0xC8;
}

void line_say(uint8_t n)
{
    uint16_t a = line_texts[mission_number - 1] + 2 * (uint16_t)n;

    line_at = og(a) | (uint16_t)og(a + 1) << 8;
    message_on = 1;
    message_rest = 0;
}

/* One pixel to the left, 50 times a second. The last byte of a row is the
 * character that comes in. */
void line_step(void)
{
    uint8_t y, x, c, in, bits;
    uint8_t *p;
    const uint8_t *f;

    if (!line_at) {
        if (message_rest >= 0xA0)
            return;
        ++message_rest;
    }
    for (y = 0; y != 8; ++y) {
        p = &line_bits[y][18];
        in = 0;
        for (x = 19; x; --x, --p) {
            bits = *p;
            *p = bits << 1 | in;
            in = bits >> 7;
        }
    }
    line_moved = 1;
    if (++line_pixel & 7)
        return;
    if (!line_at)
        return;
    c = og(line_at++);
    if (!c) {
        line_at = 0;
        message_on = 0;
        return;
    }
    f = letter(c);
    for (y = 0; y != 8; ++y) {
        bits = *f++;
        line_bits[y][18] = y < 4 ? bits : bits | (uint8_t)(bits << 1) | bits >> 7;
    }
}

void *line_empty(void)
{
    line_clear();
    return 0;
}

void *line_tell(void)
{
    line_clear();
    line_say(line_number);
    return 0;
}

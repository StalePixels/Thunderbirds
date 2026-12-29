/* Time, keys, the original's bytes and the message line. In main memory. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "game/game.h"
#include "mem/mem.h"
#include "paint/paint.h"
#include "late/effects.h"
#include "beep/tune.h"
#include "beep/speaker.h"

volatile uint8_t ticks, frames;
uint8_t control, key_pause, key_again, key_leave;
uint8_t mission_number, room_number;

static uint8_t tune_held;
static uint8_t orig_page;           /* in MMU2, or 0 */

/* --- the original's bytes ---------------------------------------------------*/

const uint8_t *og_at(uint16_t a)
{
    uint8_t page = PAGE_MISSION - 3 + (uint8_t)(a >> 13);

    if (page != orig_page) {
        orig_page = page;
        ZXN_WRITE_MMU2(page);
    }
    return (const uint8_t *)(0x4000 | (a & 0x1FFF));
}

uint8_t og(uint16_t a)
{
    return *og_at(a);
}

void card_begin(void)
{
    ZXN_WRITE_MMU0(255);
    ZXN_WRITE_MMU1(255);
    ZXN_WRITE_MMU2(10);
    orig_page = 0;
}

void card_end(void)
{
    orig_page = 0;
}

/* --- time -------------------------------------------------------------------*/

static uint8_t part;
uint8_t tune_ready, tune_due, tune_on = 1;
uint16_t effect_at[EFFECTS + 1];
volatile uint8_t speaker_wants;

/* The tune keeps the 50 steps a second of the original. */
static void frame(uint8_t n)
{
    ++frames;
    ticks += n;
    if (!tune_ready)
        return;
    part += n;
    tune_due = part >= STEP;
    if (tune_due)
        part -= STEP;
    sp_far8(sound_frame, PAGE_BEEP);
}

void frame_50(void)
{
    frame(6);
}

void frame_60(void)
{
    frame(5);
}

void frame_wait(void)
{
    uint8_t n = frames;

    while (frames == n)
        ;
}

/* A number for the rules that nothing gives: it depends on the player's time. */
uint8_t luck(void)
{
    return frames | 1;
}

/* --- keys -------------------------------------------------------------------*/

uint8_t row(uint8_t n)
{
    return ~z80_inp((uint16_t)(uint8_t)~(1 << n) << 8 | 0xFE) & 0x1F;
}

uint8_t any_key(void)
{
    uint8_t n;

    for (n = 0; n != 8; ++n)
        if (row(n))
            return 1;
    return 0;
}

static const char letters[41] = "\1ZXCVASDFGQWERT1234509876POIUY\15LKJH \1MNB";

uint8_t letter_down(void)
{
    uint8_t n, bit, keys;
    const char *p = letters;

    if ((row(0) & 1) && (row(4) & 1))
        return 8;
    for (n = 0; n != 8; ++n) {
        keys = row(n);
        for (bit = 0; bit != 5; ++bit, ++p, keys >>= 1)
            if ((keys & 1) && *p != 1)
                return *p;
    }
    return 0;
}

void keys_read(void)
{
    uint8_t k = 0, r, shift = row(0) & 1;

    if (control == CONTROL_KEYS) {
        r = row(0);
        if (r & 2)
            k |= LEFT;
        if (r & 4)
            k |= RIGHT;
        if (row(5) & 2)
            k |= UP;
        r = row(6);
        if (r & 1)
            k |= FIRE;
        if (r & 4)
            k |= DOWN;
    } else if (control == CONTROL_INTERFACE2) {
        r = row(4);
        if (r & 1)
            k |= FIRE;
        if (r & 2)
            k |= UP;
        if (r & 4)
            k |= DOWN;
        if (r & 8)
            k |= RIGHT;
        if (r & 16)
            k |= LEFT;
    } else
        k = z80_inp(0x1F) & 0x1F;
    keys_now = k;
    key_change = row(7) & 1;
    r = row(3);
    key_first = r & 1;
    key_second = r & 2;
    key_say = row(6) & 0x10;
    key_pause = shift && (row(5) & 1);
    key_again = shift && (row(2) & 1);
    key_leave = shift && key_change;
    if (shift && (row(7) & 4)) {
        if (!tune_held)
            tune_on = !tune_on;
        tune_held = 1;
    } else
        tune_held = 0;
}

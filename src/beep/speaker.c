/* The interrupt's sound: samples in the copper's list, and the tune. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "copper/copper.h"
#include "game/game.h"
#include "beep/speaker.h"
#include "late/effects.h"
#include "beep/tune.h"

#define QUIET       128
#define FIRST       130         /* the sample after the beam at the interrupt */
#define PANEL_LINE  200

static uint16_t play_at, play_end;
static uint8_t busy, dirty;

/* The instruction that writes sample n. */
static uint16_t slot(uint8_t n)
{
    uint16_t at = 2 + 2 * (uint16_t)n;

    if (2 * (uint16_t)n > PALETTE_LINE)
        at += 2;
    if (2 * (uint16_t)n > PANEL_LINE)
        ++at;
    return at;
}

static void put(uint16_t *at, uint16_t instruction)
{
    sp_copper_load((*at)++, &instruction, 1);
}

void *sound_start(void)
{
    uint16_t at = 0;
    uint8_t n;

    busy = dirty = 0;
    put(&at, SP_COPPER_MOVE(0x43, 0x04));
    for (n = 0; n != SAMPLES; ++n) {
        put(&at, SP_COPPER_WAIT(2 * (uint16_t)n, 0));
        put(&at, SP_COPPER_MOVE(0x2D, QUIET));
        if (2 * (uint16_t)n <= PALETTE_LINE && 2 * (uint16_t)n + 2 > PALETTE_LINE) {
            put(&at, SP_COPPER_WAIT(PALETTE_LINE, 40));
            put(&at, SP_COPPER_MOVE(0x43, 0x00));
        }
        if (2 * (uint16_t)n == PANEL_LINE)
            put(&at, SP_COPPER_MOVE(0x43, 0x04));
    }
    put(&at, SP_COPPER_HALT);
    ZXN_NEXTREGA(0x08, ZXN_READ_REG(0x08) | 0x08);      /* the DACs on */
    return 0;
}

/* The samples of the next frame, from the beam's place on. */
static void speaker_frame(void)
{
    uint8_t n = speaker_wants, k, v, mode;
    uint16_t at;

    if (n) {
        speaker_wants = 0;
        play_at = effect_at[n - 1];
        play_end = effect_at[n];
        busy = play_at != play_end;
    }
    n = FIRST;
    if (!busy && !dirty)
        return;
    mode = ZXN_READ_REG(0x62) & 0xC0;
    dirty = busy;
    for (k = SAMPLES; k; --k) {
        v = QUIET;
        if (busy) {
            if (play_at == play_end)
                busy = 0;
            else {
                ZXN_WRITE_MMU3(PAGE_EFFECTS + (uint8_t)(play_at >> 13));
                v = *(const uint8_t *)(0x6000 | (play_at & 0x1FFF));
                ++play_at;
            }
        }
        at = 2 * slot(n) + 1;
        ZXN_NEXTREGA(0x61, (uint8_t)at);
        ZXN_NEXTREGA(0x62, mode | (uint8_t)(at >> 8));
        ZXN_NEXTREGA(0x60, v);
        if (++n == SAMPLES)
            n = 0;
    }
}

/* --- the interrupt ----------------------------------------------------------*/

uint8_t tune_byte(uint16_t a)
{
    return *(const uint8_t *)(0x6000 | (a & 0x1FFF));
}

void ay(uint8_t reg, uint8_t value)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, value);
}

/* A load has other pages in MMU3, so they come back at the end. */
void *sound_frame(void)
{
    uint8_t old = ZXN_READ_MMU3();

    if (tune_due) {
        ZXN_WRITE_MMU3(PAGE_MUSIC);
        z80_outp(0xFFFD, 0xFF);         /* the first AY, on both sides */
        tune_step();
    }
    speaker_frame();
    ZXN_WRITE_MMU3(old);
    return 0;
}

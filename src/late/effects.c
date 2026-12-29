/* Makes the sound effects of a mission. The original switches the speaker on
 * and off for exact times, and stands still for it. Here the same times make
 * samples, before the mission: the share of each sample in which the speaker is
 * on. docs/map.md, "The effects", has the patterns. */
#include <stdint.h>
#include <arch/zxn.h>

#include "game/game.h"
#include "late/effects.h"

#define SAMPLE      448         /* T-states at 3.5 MHz: 7812 samples a second */
#define LOUD        96

static uint16_t at, filled, on;
static uint8_t level;

static void put(uint8_t v)
{
    if (at >= 0x4000)
        return;
    ZXN_WRITE_MMU1(PAGE_EFFECTS + (uint8_t)(at >> 13));
    *(uint8_t *)(0x2000 | (at & 0x1FFF)) = v;
    ++at;
}

/* The speaker stays as it is for t T-states. */
static void hold(uint16_t t)
{
    uint16_t n;

    while (t) {
        n = SAMPLE - filled;
        if (n > t)
            n = t;
        filled += n;
        if (level)
            on += n;
        t -= n;
        if (filled == SAMPLE) {
            put((uint8_t)(on / 5) + 128 - 45);
            filled = on = 0;
        }
    }
}

static void pulse(uint8_t b)
{
    level = !level;
    hold(21 * (uint16_t)b + 40);
    level = !level;
    hold(21 * (uint16_t)b + 60);
}

static void pulses(uint8_t from, uint8_t to, int8_t step)
{
    for (; from != to; from += step)
        pulse(from);
}

/* A byte of the ROM, or of the mission from 0x6000 on. */
static uint8_t byte_at(uint16_t a)
{
    if (a >= 0x4000)
        return og(a);
    if (a >= 0x2000)
        ZXN_WRITE_MMU1(255);
    return *(const uint8_t *)a;
}

/* Noise: bit 4 of bytes that follow each other. */
static void bytes(uint16_t from, uint16_t n, uint16_t t, int8_t step)
{
    for (; n; --n, from += step) {
        level = byte_at(from) & 0x10;
        hold(t);
    }
}

static void crackle(uint16_t from)
{
    uint8_t e = 0x10, d = 0xAA, a = 0, b, n, carry;

    for (b = 0x40; b; ++b) {
        a ^= 0x18;
        carry = e & 1;
        n = d & 1;
        d = d >> 1 | (carry ? 0x80 : 0);
        e = e >> 1 | (n ? 0x80 : 0);
        level = a & 0x10;
        for (n = b; n; --n) {
            hold(carry ? 34 : 51);
            if (!carry) {
                a = (a ^ byte_at(from++)) & 0x18;
                level = a & 0x10;
            }
        }
        hold(90);
    }
}

/* Mission 4 lets the noise get slower after it. */
static void slower(uint16_t from)
{
    uint8_t b;

    for (b = 0x40; b; ++b) {
        level = byte_at(from++) & 0x10;
        hold(89 * (uint16_t)b + 70);
    }
}

static uint8_t left(uint8_t v) { return v << 1 | v >> 7; }
static uint8_t right(uint8_t v) { return v >> 1 | v << 7; }

static void warble(uint16_t t)
{
    uint8_t e = 0x82, d = 0x33, l = 0xEE, h = 0xF0, c = 0x10, b, a = 0;

    for (b = 0x64; b; --b) {
        a = (a ^ e ^ l ^ d ^ h ^ c ^ b) & 0x18;
        level = a & 0x10;
        hold(t);
        c = left(c);
        e = left(e);
        d = left(d);
        l = right(l);
        h = right(h);
    }
}

/* Eight pulses for each note of a list of the original. */
static void notes(uint16_t from)
{
    uint8_t b, n;

    while ((b = og(from++)) != 0)
        for (n = 8; n; --n)
            pulse(b);
}

static const uint16_t rom_noise[4] = { 1000, 1000, 4000, 2000 };
static const uint8_t ticks_to[4] = { 32, 8, 32, 16 };
static const uint16_t tunes[4] = { 0xD869, 0xDA8B, 0xD29A, 0xD555 };

static void effect(uint8_t n)
{
    uint8_t m = mission_number, k;

    switch (n) {
    case 0:
        bytes(0, rom_noise[m - 1], 57, 1);
        break;
    case 1:
        pulses(0x80, 0x3E, -2);
        break;
    case 2:
        pulses(1, 0, 1);
        break;
    case 3:
        for (k = 25; k; --k)
            pulse(100);
        for (k = 50; k; --k)
            pulse(50);
        break;
    case 4:
        pulses(0x30, 0, -1);
        pulses(1, 0x40, 1);
        break;
    case 5:
        if (m == 4) {
            bytes(0x9C4C, 3000, 57, 1);
            pulses(1, 0x40, 1);
        } else
            pulses(0x2E, 0, -1);
        break;
    case 6:
        pulses(1, ticks_to[m - 1], 1);
        break;
    case 7:
        notes(tunes[m - 1]);
        break;
    case 8:
        if (m == 4) {
            crackle(0x9C4C);
            slower(0x9C4C);
        } else if (m != 3)
            crackle(0x22D0);
        break;
    case 9:
        if (m == 4)
            bytes(0, 500, 57, 1);
        else if (m != 3)
            warble((m == 1 ? 0x1E * 24 : 0x0F * 24) + 110);
        break;
    case 10:
        if (m == 4)
            bytes(0, 255, 57, 1);
        else if (m != 3)
            bytes(0x80, 128, 433, -1);
        break;
    case 11:
        if (m < 3)
            bytes(m == 1 ? 0xD880 : 0xDB80, 128, 110, -1);
        break;
    case 12:
        if (m == 2)
            for (k = 7; k; --k) {
                pulse(16 * k + 4);
                pulse(8 * k + 2);
            }
    }
}

void *effects_make(void)
{
    uint8_t n;

    at = 0;
    ZXN_WRITE_MMU0(255);
    for (n = 0; n != EFFECTS; ++n) {
        effect_at[n] = at;
        level = 0;
        filled = on = 0;
        effect(n);
        if (filled)
            hold(SAMPLE - filled);
    }
    effect_at[EFFECTS] = at;
    return 0;
}

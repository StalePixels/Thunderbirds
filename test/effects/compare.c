/* The samples of src/late/effects.c beside the speaker of the original's own
 * routines, which run in a small Z80. compare MISSION FILE ROM
 *
 * It compares the length of each effect and how often the speaker changes, in
 * 20 parts of the effect. Some effects start from a random number. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game/game.h"
#include "late/effects.h"
#include "../rules/z80.h"

uint8_t mission_number;
uint16_t effect_at[EFFECTS + 1];
uint8_t out_samples[0x4000];
static uint8_t rom[0x4000];

uint8_t og(uint16_t a) { return z.m[a]; }

#define SAMPLE 448
static double sum[0x8000], filled;
static long long since;
static int level, changes;
static double its[0x8000];

static void out(uint16_t port, uint8_t v)
{
    long long t;

    if (port & 1)
        return;
    for (t = since; t < z.t; ++t)
        if (level && t / SAMPLE < 0x8000)
            its[t / SAMPLE] += 1.0 / SAMPLE;
    since = z.t;
    changes += (v >> 4 & 1) != level;
    level = v >> 4 & 1;
}

static uint8_t in(uint16_t port) { return 0xFF; }

int main(int argc, char **argv)
{
    static const uint16_t tables[5] = { 0, 0xD7AE, 0xD9CD, 0xD1E8, 0xD481 };
    static const int counts[5] = { 0, 12, 13, 8, 11 };
    int m = atoi(argv[1]), n, k, bad = 0;
    FILE *f = fopen(argv[2], "rb");

    if (!f || fread(z.m + 0x6000, 1, 40960, f) != 40960)
        return 2;
    f = fopen(argv[3], "rb");
    if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom)
        return 3;
    memcpy(z.m, rom, sizeof rom);
    mission_number = m;
    effects_make();
    z80_out = out;
    z80_in = in;
    for (n = 0; n != counts[m]; ++n) {
        uint16_t at = z.m[tables[m] + 2 * n] | z.m[tables[m] + 2 * n + 1] << 8;
        int len = effect_at[n + 1] - effect_at[n], mine, off = 0;
        double a, b, worst = 0;

        memset(its, 0, sizeof its);
        z.t = since = 0;
        level = changes = 0;
        z.sp = 0x5FF0;
        z.a = 0;
        z.iff = 0;
        z.m[0x5B43] = 5;
        if (!z80_call(at, 3000000)) {
            printf("effect %d does not end\n", n);
            continue;
        }
        out(0xFE, 0);
        mine = z.t / SAMPLE + 1;
        for (k = 0; k != 20; ++k) {         /* the share of time that the speaker is on */
            int i, w = (len < mine ? len : mine) / 20 + 1;

            a = b = 0;
            for (i = 0; i != w; ++i) {
                a += its[off + i];
                b += (out_samples[effect_at[n] + off + i] - 83) * 5.0 / SAMPLE;
            }
            off += w;
            if (off >= len || off >= mine)
                break;
            a = a > b ? (a - b) / w : (b - a) / w;
            if (a > worst)
                worst = a;
        }
        printf("effect %2d: %5d samples, the original %5d; %5d changes; the level differs by %2.0f%%\n", 2 * n, len, mine, changes, worst * 100);
        if (n == 12 || (n == 5 && m != 4))
            continue;                       /* by a random number, or by the door */
        if (len * 10 < mine * 8 || len * 8 > mine * 10)
            ++bad;
    }
    printf("mission %d: %d effects have another length\n", m, bad);
    return bad != 0;
}

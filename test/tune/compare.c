/* Runs the player of the original beside src/beep/tune.c and compares the
 * registers of the AY after each interrupt. compare FILE INTERRUPTS */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "beep/tune.h"
#include "../rules/z80.h"

uint8_t tune_on = 1;
static uint8_t file[3200], ours[16], its[16], chosen;

uint8_t tune_byte(uint16_t a) { return a >= 0xC000 && a < 0xC000 + sizeof file ? file[a - 0xC000] : 0; }
void ay(uint8_t reg, uint8_t value) { ours[reg] = value; }

static void out(uint16_t port, uint8_t v)
{
    if ((port & 0xC002) == 0xC000)
        chosen = v & 15;
    else if ((port & 0xC002) == 0x8000)
        its[chosen] = v;
}

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb");
    int n, r, bad = 0, tunes = 0, m;
    const uint8_t mask[14] = { 255, 15, 255, 15, 255, 15, 31, 63, 31, 31, 31, 255, 255, 15 };

    if (!f || fread(file, 1, sizeof file, f) != sizeof file)
        return 2;
    memcpy(z.m + 0xC000, file, sizeof file);
    z80_out = out;
    z.sp = 0xBF00;
    z.m[0x5B04] = 0xFF;
    z.a = 0;
    z80_call(0xC421, 1000000);
    tune_start();
    for (n = 0; n != atoi(argv[2]) && bad < 5; ++n) {
        z.a = 0;
        if (!z80_call(0xC00C, 1000000))
            return 3;
        tune_step();
        for (r = 0; r != 14; ++r) {
            m = mask[r];
            if (r == 6 && (its[7] & 0x38) == 0x38)
                continue;               /* no noise: the original writes anything */
            if ((ours[r] & m) != (its[r] & m)) {
                printf("interrupt %d register %d: ours %02X, the original %02X\n", n, r, ours[r] & m, its[r] & m);
                ++bad;
            }
        }
        tunes += its[8] || its[9] || its[10];
    }
    printf("%d interrupts, %d with sound, %d differences\n", n, tunes, bad);
    return bad != 0;
}

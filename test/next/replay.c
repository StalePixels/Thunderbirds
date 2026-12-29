/* Plays the keys of a record again with the rules on this computer, and prints
 * the state after each pass in the form of record.lua. */
#include <stdio.h>
#include <string.h>

#include "rules/rules.h"

static const mission_t *const missions[4] = { &mission_1, &mission_2, &mission_3, &mission_4 };

static u8 mem[65536];

u8 og(u16 a) { return mem[a]; }
u8 luck(void) { return 1; }

static void state(void)
{
    int n;

    for (n = 0; n != 2; ++n) {
        const who_t *w = &who[n];

        printf("%02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x ", w->control, w->dead, w->state,
               w->frame, w->x, w->y, w->step, w->room, w->act, w->climbing, w->chosen, w->item[0], w->item[1], w->health);
    }
    printf("%02x %02x %02x %02x %02x", hot == &who[1], room, kind, time_left, time_hand);
    for (n = 0; n != 4; ++n)
        printf(" %02x", (u8)(seed >> 8 * n));
    for (n = 0; n != 6; ++n) {
        printf(" %02x", things[n].picture);
        if ((things[n].picture & 127) != 127)
            printf(" %02x %02x", things[n].x, things[n].y);
    }
    printf("\n");
}

int main(int argc, char **argv)
{
    static char line[2000];
    int a[9], n, t;
    float when;
    FILE *f = fopen(argv[1], "rb"), *in = fopen(argv[2], "r");

    if (argc < 3 || !f || !in || fread(mem + 0x6000, 1, 40960, f) != 40960)
        return 2;
    while (fgets(line, sizeof line, in)) {
        if (sscanf(line, "%f START %d %d %d %d %d", &when, a, a + 1, a + 2, a + 3, a + 4) == 6) {
            who[0].item[0] = a[1], who[0].item[1] = a[2], who[1].item[0] = a[3], who[1].item[1] = a[4];
            rules_first(missions[a[0] - 1], a[0]);
        } else if (sscanf(line, "%f SKIP %d", &when, &n) == 2)
            for (t = 0; t != n; ++t)
                rules_pass();
        else if (sscanf(line, "%f MOVE %d %d %d", &when, a, a + 1, a + 2) == 4) {
            who_t *w = &who[a[0]];

            w->room = a[1], w->x = a[2], w->y = 0x60, w->state = 1, w->climbing = 0, w->health = 0xBF;
        } else if (sscanf(line, "%f PASS %d %d %d %d %d %d %d", &when, a, a + 1, a + 2, a + 3, a + 4, a + 5, a + 6) == 8) {
            keys_now = a[0], key_change = a[1], key_first = a[2], key_second = a[3], key_say = a[4];
            message_on = a[5], message_rest = a[6];
            rules_pass();
            state();
        }
    }
    return 0;
}

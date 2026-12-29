/* The start of a mission, and one pass of it. */
#include "rules.h"

void rules_first(const mission_t *m, u8 number)
{
    mission = m;
    rules_number = number;
    tab = mission->tables;
    who_first();
    mission->first();
    room = who[0].room;
    room_enter();
    message(4);
}

/* The characters in the picture. The one in control comes first. */
void bodies_show(void)
{
    u8 at = 0, n;
    const who_t *w = hot;

    for (n = 0; n != 4; ++n)
        things[n].picture = NOTHING;
    for (n = 0; n != 2; ++n, w = cold)
        if (w->room == room) {
            body_show(at, w->frame, w->x, w->y);
            things[at].owner = things[at + 1].owner = w == &who[1];
            if (rules_number == 4 && (w->item[0] == 1 || w->item[1] == 1))
                things[at + 1].picture += 7;    /* with the shades on */
            at += 2;
        }
}

void items_choose(void)
{
    me = hot;
    if (key_first || key_second) {
        me->chosen = !key_first;
        want_panel = 1;
    }
}

u8 rules_pass(void)
{
    ++passes;
    me = hot;
    mission->pass();
    return mission->end();
}

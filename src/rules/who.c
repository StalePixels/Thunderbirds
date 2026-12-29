/* The rules that all missions have: the two characters, ladders, items, health,
 * the clock and what the player asks for. */
#include "rules.h"

#define WAY_UP      0
#define WAY_DOWN    1
#define WAY_LEFT    2
#define WAY_RIGHT   3
#define NO_EXIT     0x80

#define NO_LADDER   4

static u8 change_held;
static who_t *say_who;

/* --- small things ---------------------------------------------------------*/

u8 chance(void)
{
    u8 out = (u8)(seed >> 24) & 0x80;

    seed <<= 1;
    if (!out)
        seed ^= 0x1D872B41UL;
    return (u8)seed;
}

/* The keys, with two opposite ones as no key at all. */
u8 keys(void)
{
    if ((keys_now & (LEFT | RIGHT)) == (LEFT | RIGHT)
        || (keys_now & (UP | DOWN)) == (UP | DOWN))
        return 0;
    return keys_now;
}

void message(u8 n)
{
    if (n < mission->say_first)
        say_state = 0;
    want_message = n + 1;
    message_on = 1;
    message_rest = 0;
}

void sound(u8 n)
{
    want_sound = n + 1;
    if (n == 22)                /* the rumble starts at a random place */
        rumble = chance() & 3;
}

/* Two things overlap: |a - b + (c - d)| < c + d, in bytes as the original. */
u8 near(u8 a, u8 b, u8 c, u8 d)
{
    u8 apart = a - b - d + c;

    if (apart & 0x80)
        apart = -apart;
    return apart < (u8)(c + d);
}

/* Takes health. The result is 0 when none is left. */
u8 hurt(u8 high, u8 low)
{
    if (high || me->health <= low) {
        me->health = 0;
        return 0;
    }
    me->health -= low;
    return 1;
}

u8 has(u8 item)
{
    return me->item[0] == item || me->item[1] == item;
}

/* The chosen item is this one. */
u8 holds(u8 item)
{
    return me->item[me->chosen ? 1 : 0] == item;
}

/* The player uses this item: fire, with it chosen. */
u8 uses(u8 item)
{
    return (keys() & FIRE) && holds(item);
}

void drop_used(u8 item)
{
    if (me->item[0] == item)
        me->item[0] = 0;
    else if (me->item[1] == item)
        me->item[1] = 0;
    else
        return;
    want_panel = 1;
}

/* A frame of the character's own set, turned as it is now. */
void frame_set(u8 f)
{
    me->frame = (me->frame & TURNED) | (u8)(f + me->base);
}

void stand(void)
{
    me->step = 0;
    frame_set(10);
}

void hide_5(void)
{
    things[5].picture = NOTHING;
}

void hide(void)
{
    things[4].picture = NOTHING;
    hide_5();
}

void show_4(u8 picture, u8 x, u8 y, u8 small)
{
    things[4].picture = picture;
    things[4].x = x;
    things[4].y = y;
    things[4].small = small;
    things[4].owner = 2;
}

/* The character falls and does nothing more. */
void struck(u8 frame)
{
    me->state = ST_DOWN;
    frame_set(frame);
}

void act_start(u8 state)
{
    me->state = state;
    me->act = 0;
}

/* --- from room to room ----------------------------------------------------*/

u8 exit_of(u8 r, u8 way)
{
    return og(tab->exits + 4 * r + way);
}

/* The ladders of the room, and what is random in it. */
void room_enter(void)
{
    u8 at = og(tab->ladder_index + room), end = og(tab->ladder_index + room + 1);
    u8 n = 0, size;
    u16 from = tab->ladders + at;
    who_t *was;

    kind = kinds[room];
    seed = room + 1;
    seed |= seed << 8;
    seed |= seed << 16;
    for (; at != end; at += 3, ++n, from += 3) {
        ladders[n].col = og(from) | 0x80;
        size = og(from + 1);
        ladders[n].top = ((size & 0xF0) >> 1) + 0x17;
        ladders[n].bottom = (u8)(size << 3) + 0x17;
        ladders[n].flags = og(from + 2) & 0x0F;
    }
    ladders[n].col = 0;
    /* The picture takes these numbers for its noise and its ground. It starts
     * from the same seed. */
    for (from = room == mission->no_noise ? 0x0BFF : 0; from != 0x0BFF; ++from) {
        if (!(from & 0x60))
            chance();
        if (!(from & 0x7F))
            chance();
    }
    for (n = 0; n != 32; ++n)
        chance();
    want_room = 1;
    objects_count();
    if (mission->entered)
        mission->entered();
    was = me;
    me = hot;
    if (!no_rules)
        mission->here();
    if (mission->drawn)
        mission->drawn();
    me = was;
}

/* Moves the picture to the next room. The character takes its room after it. */
u8 go(u8 way)
{
    u8 next = exit_of(room, way);

    if (next & NO_EXIT)
        return 0;
    room = next;
    room_enter();
    return 1;
}

/* A character that something carries. The picture goes with it when the
 * player has it. */
void move_to(u8 way)
{
    u8 next = exit_of(me->room, way);

    if (next & NO_EXIT)
        return;
    me->room = next;
    if (me->control) {
        room = next;
        room_enter();
    }
}

static void go_with(u8 way)
{
    go(way);
    me->room = room;
}

/* --- walking --------------------------------------------------------------*/

static void walk_right(void)
{
    if ((exit_of(room, WAY_RIGHT) & NO_EXIT) && me->x >= 0xD8)
        return;
    me->x += og(tab->walk + (me->frame & 0x7F));
    if (me->x >= 0xE8) {
        me->x = 0x06;
        go_with(WAY_RIGHT);
    }
}

static void walk_left(void)
{
    if ((exit_of(room, WAY_LEFT) & NO_EXIT) && me->x < 0x10)
        return;
    me->x -= og(tab->walk + (me->frame & 0x7F));
    if (me->x < 0x04) {
        me->x = 0xE6;
        go_with(WAY_LEFT);
    }
}

/* --- ladders --------------------------------------------------------------*/

/* The next ladder at the character's place, from number n on. */
static u8 ladder_find(u8 n)
{
    u8 x = me->x + 0x10, left;

    for (; ladders[n].col & 0x80; ++n) {
        left = ladders[n].col << 3;
        if (left < x && (u8)(left + 0x10) >= x)
            return n;
    }
    me->climbing = 0;
    return NO_LADDER;
}

static void ladder_hold(u8 n)
{
    me->x = (u8)(ladders[n].col << 3) - 0x0C;
}

static u8 climb_up(void)
{
    u8 n = ladder_find(0), high, low, y;

    for (;; n = ladder_find(n + 1)) {
        if (n == NO_LADDER)
            return 0;
        low = ladders[n].flags & 1 ? 0xFF : ladders[n].bottom;
        high = (ladders[n].flags & 2 ? 0 : ladders[n].top) + 1;
        y = me->y - 1;
        if (y >= high && y < low)
            break;
    }
    if ((exit_of(room, WAY_UP) & NO_EXIT) && me->y < 0x04) {
        me->climbing = 0;
        return 0;
    }
    ladder_hold(n);
    if (++me->step >= 4)
        me->step = 0;
    me->y -= og(tab->climb + me->step);
    me->frame = ((me->frame & TURNED) | og(tab->climb - 4 + me->step)) + me->base;
    if (me->y < 0x04) {
        me->y = 0x7C;
        go_with(WAY_UP);
    }
    return 1;
}

static u8 climb_down(void)
{
    u8 n = ladder_find(0), high, low;

    for (;; n = ladder_find(n + 1)) {
        if (n == NO_LADDER)
            return 0;
        low = (ladders[n].flags & 1 ? 0xFF : ladders[n].bottom) - 0x19;
        high = (ladders[n].flags & 2 ? 0x18 : ladders[n].top) - 0x18;
        if (me->y >= high && me->y < low)
            break;
    }
    if ((exit_of(room, WAY_DOWN) & NO_EXIT) && me->y >= 0x7C) {
        me->climbing = 0;
        return 0;
    }
    ladder_hold(n);
    me->step &= 3;
    me->y += og(tab->climb + me->step);
    me->step = me->step ? me->step - 1 : 3;
    me->frame = ((me->frame & TURNED) | og(tab->climb - 4 + me->step)) + me->base;
    if (me->y >= 0x7C) {
        me->y = 0x04;
        go_with(WAY_DOWN);
    }
    return 1;
}

/* --- the states that all missions have -----------------------------------*/

static void st_ladder(void)
{
    u8 k, moved;

    if (!me->control)
        return;
    me->old_y = me->y;
    k = keys();
    if (k & DOWN)
        moved = climb_down();
    else if (k & UP)
        moved = climb_up();
    else
        return;
    if (moved) {
        me->climbing = 0xFF;
        me->act = 0;
        return;
    }
    me->state = ST_WALK;
    if (!(k & DOWN) || ladder_find(0) != NO_LADDER)
        return;
    me->state = ST_PICK;
    me->act = 0;
}

static void st_walk(void)
{
    u8 k;

    if (me->control) {
        k = keys();
        if (!me->climbing) {
            me->old_x = me->x;
            me->y = (me->y + 7) & 0xF8;
            me->old_y = me->y;
            me->turned = 0;
            if (k & RIGHT) {
                me->turned = 0xFF;
                walk_right();
            } else if (k & LEFT)
                walk_left();
            if (me->old_x != me->x) {
                if (++me->step >= 6)
                    me->step = 0;
                me->frame = (me->turned ? me->step ^ TURNED : me->step) + me->base;
                me->act = 0;
                return;
            }
        }
        if (k & (UP | DOWN)) {
            me->state = ST_LADDER;
            st_ladder();
            return;
        }
    }
    frame_set(10);
    if (chance() < 7) {
        me->state = ST_LOOK;
        me->act = 0;
    }
}

void st_down(void)
{
    hurt(1, 0);
    me->state = ST_DOWN;
    me->dead = 0xFF;
}

static void st_look(void)
{
    u8 f = og(tab->look + me->act);

    if (!(f & 0x80)) {
        frame_set(f);
        ++me->act;
        if (!keys())
            return;
    }
    me->state = ST_WALK;
    me->act = 0;
}

/* --- items ----------------------------------------------------------------*/

void objects_count(void)
{
    u8 *o;

    objects_here = 0;
    for (o = objects; *o != 0xFF; o += 2)
        if ((*o & 0xF0) && o[1] == room && objects_here < 4)
            ++objects_here;
    want_objects = 1;
}

/* What was hidden in this room can be taken now. */
void reveal(void)
{
    u8 *o;

    for (o = objects; *o != 0xFF; o += 2)
        if ((o[1] & 0x7F) == room) {
            o[1] &= 0x7F;
            want_objects = 1;
            objects_count();
            return;
        }
}

/* Changes the chosen item for one that lies at the hand, or puts it down. */
static void pick_up(void)
{
    u8 *o, *mine = &me->item[me->chosen ? 1 : 0];
    u8 x, old, taken = 0;

    for (o = objects; o[0] != 0xFF; o += 2) {
        if (o[1] != room || !(*o & 0xF0))
            continue;
        x = *o << 4;
        if (me->frame & TURNED)
            x -= 0x14;
        if ((u8)(me->x - x) >= 8)
            continue;
        old = *o;
        *o = (old & 0x0F) | (u8)(*mine << 4);
        *mine = old >> 4;
        objects_count();
        taken = 1;
        sound(tab->sound_pick);
        want_panel = 1;
    }
    if (taken || objects_here >= 4 || me->x < 0x14)
        return;
    x = me->x;
    if (me->frame & TURNED) {
        x += 0x18;
        if (x >= 0xEC)
            return;
    }
    for (o = objects; *o != 0xFF; o += 2)
        if (!(*o & 0xF0)) {
            *o = (u8)(*mine << 4) | (x >> 4);
            o[1] = room;
            *mine = 0;
            objects_count();
            want_panel = 1;
            return;
        }
}

static void st_pick(void)
{
    u8 f;

    if (rules_number == 4 && me == m4.glued) {
        act_start(ST_WALK);
        return;
    }
    if (who[0].room != who[1].room && !me->control)
        return;
    f = og(tab->pick + me->act);
    if (f == 0xFF) {
        me->act = 0;
        me->state = ST_WALK;
        return;
    }
    ++me->act;
    frame_set(f & 0x7F);
    if (f & 0x80)
        pick_up();
}

/* --- a pass ---------------------------------------------------------------*/

static void state_run(void)
{
    switch (me->state) {
    case ST_DOWN:
        mission->state();
        st_down();
        break;
    case ST_WALK:
        st_walk();
        break;
    case ST_LADDER:
        st_ladder();
        break;
    case ST_LOOK:
        st_look();
        break;
    case ST_PICK:
        st_pick();
        break;
    default:
        mission->state();
    }
}

void who_pass(void)
{
    who_t *other;

    me = hot;
    me->control = 0xFF;
    state_run();
    me = cold;
    me->control = 0;
    state_run();
    if (!key_change || cold->dead) {
        change_held = 0;
        return;
    }
    if (!change_held) {
        other = hot;
        hot = cold;
        cold = other;
        want_panel = 1;
        if (hot->room != room) {
            room = hot->room;
            room_enter();
        }
    }
    change_held = 0xFF;
}

/* The clock: 16 passes for a turn of its hand, 20 turns for a unit. */
void clock_pass(void)
{
    if (time_hand-- == 0) {
        time_hand = 15;
        if (--time_turns == 0) {
            time_turns = 20;
            if (time_left)
                --time_left;
        }
    }
    if (time_shown == time_left || ++time_roll == 8) {
        time_shown = time_left;
        time_roll = 0;
    }
}

/* "You are carrying": four messages, one after the other. */
void say_pass(void)
{
    u8 first = mission->say_first;

    if (rules_number == 2)  /* a change of character changes the answer */
        say_who = hot;

    switch (say_state) {
    case 0:
        if (key_say) {
            say_who = hot;
            say_state = 1;
            want_quiet = 1;
            message_on = 0;
            message_rest = 0xC8;
        }
        return;
    case 1:
        message(first);
        say_state = 2;
        return;
    case 2:
        if (message_on)
            return;
        if (!(say_who->item[0] | say_who->item[1])) {
            message(first + 2);
            say_state = 0;
            return;
        }
        message(first + 2 + (say_who->item[0] ? say_who->item[0] : say_who->item[1]));
        say_state = 3;
        return;
    case 3:
        if (message_on)
            return;
        if (!say_who->item[0] || !say_who->item[1]) {
            say_state = 0;
            return;
        }
        message(first + 1);
        say_state = 4;
        return;
    default:
        if (message_on)
            return;
        message(first + 2 + say_who->item[1]);
        say_state = 0;
    }
}

void who_first(void)
{
    u8 n;

    for (n = 0; n != 2; ++n) {
        me = &who[n];
        me->control = me->dead = 0;
        me->state = ST_WALK;
        me->frame = me->turned = me->step = me->act = me->climbing = 0;
        me->chosen = me->depth = me->flag = 0;
        me->lit = 0;
        me->height = 0;
        me->health = 0xBF;
        me->x = n ? 0x14 : 0x2C;
        me->y = 0x60;
        me->base = n ? 0 : 0x2C;
        me->room = 0;
        monitors[n].state = 1;
        monitors[n].step = 0;
    }
    for (n = 0; n != 6; ++n)
        things[n].picture = NOTHING;
    hot = &who[0];
    cold = &who[1];
    say_state = change_held = passes = no_rules = 0;
    say_who = hot;
    want_flash = 0;
    message_on = 0;
    time_hand = 15;
    time_turns = 20;
    time_left = time_shown = tab->clock;
    time_roll = 0;
    for (n = 0; n != 70 && (kinds[n] = og(tab->kinds + n)) != 0xFF; ++n)
        ;
    for (n = 0; (objects[n] = og(tab->items + n)) != 0xFF; ++n)
        ;
}

/* The faces in the panel show how the characters are. */
void monitors_pass(void)
{
    u8 n, k;
    monitor_t *m = monitors;

    for (n = 0; n != 2; ++n, ++m)
        switch (m->state) {
        case 1:
        case 2:
            ++m->state;
            m->step = 0;
            break;
        case MON_COMES:
            if (++m->step == 24) {
                m->state = MON_FACE;
                m->step = 0;
            }
            break;
        case MON_STATIC:
            if (!who[n].health) {
                m->step = 0x10;
                m->state = 5;
                break;
            }
            for (k = 72; k; --k)
                chance();
            break;
        case 5:
            m->state = MON_CLOSES;
            m->step = 0;
            /* fall through */
        case MON_CLOSES:
            if (++m->step == 12) {
                m->state = 7;
                m->step = 0;
            }
            break;
        case 7:
            if (++m->step == 50)
                m->state = MON_OFF;
            break;
        case MON_FACE:
            if (who[n].health < 50)
                m->state = MON_STATIC;
        }
}

/* A head and a body, for things [at] and [at + 1]. */
void body_show(u8 at, u8 frame, u8 x, u8 y)
{
    thing_t *body = &things[at], *head = body + 1;
    u16 from = 0x6098 + 4 * (u16)(frame & 0x7F);
    u8 right;

    body->x = x;
    body->y = y;
    if ((frame & 0x7F) == NOTHING) {
        body->picture = head->picture = NOTHING;
        return;
    }
    head->picture = og(from) | (frame & TURNED);
    body->picture = og(from + 1) | (frame & TURNED);
    right = og(from + 2);
    if (frame & TURNED)
        right = 8 - right;
    head->x = x + right;
    head->y = y + og(from + 3);
    body->small = 0;
    head->small = 0xFF;
    body->owner = head->owner = 2;
}

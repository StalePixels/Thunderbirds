/* Mission 2: the submarine. Its rooms, by their kind, and its states.
 * docs/map.md has the rules. */
#include "rules.h"

#define CARD_BLUE   1       /* the items */
#define CARD_YELLOW 2
#define AQUA_LUNG   3
#define PILLS       4
#define SHARK_OFF   5
#define CARD_CREDIT 6
#define CARD_RED    8

#define ST_SWIM     10
#define ST_WAIT     0x16
#define ST_IN_LIFT  0x12
#define ST_KEY      0x19

#define DROWN_FRAMES    0x8E8E
#define GIVE_FRAMES     0xCC40
#define VALVE_PLACES    0xCD79
#define DOORS_START     0xD910

#define ROOMS       47
#define FULL        0x68
#define DRAINED     1       /* a pump leaves this much */

#define DOOR        0x01    /* there is one on the left of this room */
#define DOOR_OPEN   0x02
#define DOOR_OPENS  0x04
#define DOOR_CLOSES 0x08

static const tables_t tables = {
    0x92C5, 0xC7A4, 0xB60B, 0xB5E1, 0xC794, 0x8C40, 0x8D2C, 0x8E93, 0x8B8E, 0xC74A, 50, 2
};

/* --- water ----------------------------------------------------------------*/

/* Moves the water of one room. The result is 1 while it is still on its way. */
static u8 level_step(u8 r, u8 to)
{
    if (m2.level[r] == to)
        return 0;
    if (to == FULL)
        ++m2.level[r];
    else
        --m2.level[r];
    return m2.level[r] != to;
}

/* The rooms that open doors join have one water. Their valves decide together. */
static void section(u8 *moves, const u8 *valve, u8 from, u8 count)
{
    u8 r, moving = 0, to;
    int8_t open;

    if (!*moves || (u8)(room - from) >= count)
        return;
    valve -= from;
    open = valve[room] & 1 ? 1 : -1;
    for (r = room; m2.door[r] & DOOR_OPEN; ) {
        --r;
        open += valve[r] & 1 ? 1 : -1;
    }
    for (r = room + 1; m2.door[r] & DOOR_OPEN; ++r)
        open += valve[r] & 1 ? 1 : -1;
    to = open < 0 ? FULL : DRAINED;
    moving = level_step(room, to);
    for (r = room; m2.door[r] & DOOR_OPEN; )
        moving |= level_step(--r, to);
    for (r = room + 1; m2.door[r] & DOOR_OPEN; ++r)
        moving |= level_step(r, to);
    if (!moving)
        *moves = 0;
}

static void water(void)
{
    m2.depth = m2.level[room];
    section(&m2.moves_low, m2.valve_low, 0x0E, 5);
    section(&m2.moves_high, m2.valve_high, 0x1C, 6);
}

/* The noise of water that moves. */
static void water_sound(void)
{
    if (m2.new_room) {
        --m2.new_room;
        m2.depth_heard = m2.depth;
    } else if (m2.depth_heard != m2.depth) {
        m2.depth_heard = m2.depth;
        sound(10);
    }
}

static u16 water_all(void)
{
    u8 r;
    u16 sum = 0;

    for (r = 0; r != 46; ++r)
        sum += m2.level[r];
    return sum;
}

/* --- doors ----------------------------------------------------------------*/

static void door_stops(u8 right)
{
    if (right ? me->x < 0xE0 : me->x >= 0x08)
        return;
    frame_set(10);
    if (m2.pressure && (keys() & FIRE) && message_rest >= 0xA0)
        message(right && (room == 0x12 || room == 0x21) ? 17 : 18);
    me->x = right ? 0xE0 : 0x08;
}

/* Fire at a door opens or closes it, when no other door moves. */
static u8 door_works(u8 right)
{
    u8 *d = &m2.door[room + right];

    m2.pressure = 0;
    if (!(keys() & FIRE) || !(m2.door_side & 0x80))
        return 0;
    if (*d & DOOR_OPEN)
        *d = (*d | DOOR_CLOSES) & ~DOOR_OPENS;
    else
        *d = (*d | DOOR_OPENS) & ~DOOR_CLOSES;
    m2.door_step = 7;
    m2.door_room = room;
    m2.door_side = right;
    return 1;
}

/* A door in a section where water moves cannot be used. */
static u8 door_locked(void)
{
    return (m2.moves_low && room >= 0x0E && room < 0x13)
        || (m2.moves_high && room >= 0x1C && room < 0x22);
}

static void door(u8 right)
{
    u8 *d = &m2.door[room + right], was = *d;

    if (!(was & DOOR))
        return;
    if (was & (DOOR_OPENS | DOOR_CLOSES))
        door_stops(right);
    else if (m2.level[room] != m2.level[room + (right ? 1 : -1)]) {
        m2.pressure = 0xFF;
        door_stops(right);
    } else {
        m2.pressure = 0;
        if ((!door_locked() && (u8)(right ? me->x + 0x24 : me->x - 4) < 8
             && door_works(right)) || !(was & DOOR_OPEN))
            door_stops(right);
    }
    m2.pressure = 0;
    if (!m2.door_step || --m2.door_step)
        return;
    d = &m2.door[(u8)(m2.door_room + m2.door_side)];
    if (*d & DOOR_CLOSES)
        *d &= ~(DOOR_OPEN | DOOR_CLOSES);
    else
        *d = (*d | DOOR_OPEN) & ~DOOR_OPENS;
    m2.door_side = m2.door_room = 0xFF;
}

/* --- what goes on in every room -------------------------------------------*/

/* Without the pills the radiation takes health from both, wherever they are. */
static void radiation(who_t *w)
{
    who_t *was = me;

    if (w->flag || (passes & 0x1F))
        return;
    me = w;
    if (!hurt(0, 1))
        struck(0x16);
    me = was;
}

/* The hatch over a ladder in the floor. It is the only thing beside the
 * characters then. */
static u8 hatch(void)
{
    const ladder_t *l;
    u8 left, near_it;

    if (!room)
        return 0;
    for (l = ladders; l->col; ++l)
        if (l->top >= 0x38) {
            left = l->col << 3;
            near_it = near(left - 8, me->x, 6, 8);
            show_4(near_it ? 0x27 : 0x26, left - 0x0C, 0x60, 0);
            hide_5();
            if (m2.hatch != near_it) {
                m2.hatch = near_it;
                sound(18);
            }
            return 1;
        }
    return 0;
}

static void in_water(void)
{
    u8 deep = m2.level[room], f;

    if (deep < 2)
        return;
    if (room == 0x12 && me->y >= 0x60 && me->state == ST_LADDER) {
        me->state = ST_WALK;
        me->climbing = 0;
        me->y = 0x60;
        bodies_show();
    }
    if (deep < 0x20)
        return;
    if (!has(AQUA_LUNG)) {
        if (deep < 0x30)
            return;
        if (me->state != ST_SWIM) {
            act_start(ST_SWIM);
            me->depth = 0x30;
        }
        if (room == 0x2B)
            me->depth += 2;
        else
            me->depth = m2.depth;
        return;
    }
    /* The frames of a diver. */
    f = 0x1A;
    if (me->state == ST_PICK)
        me->state = ST_WALK;
    else {
        f = (me->frame & 0x7F) - me->base;
        if (f >= 0x0F || (f >= 6 && f < 10))
            return;
        f = f < 6 ? f + 0x17 : 0x1A;
    }
    me->frame = (me->frame & TURNED) | f;
    bodies_show();
}

static void common(u8 clear)
{
    u8 r = room;

    sound(24);
    radiation(&who[0]);
    radiation(&who[1]);
    if (uses(PILLS)) {
        me->flag = 0xFF;
        me->item[me->chosen ? 1 : 0] = 0;
        want_panel = 1;
    }
    if (r != m2.room_was)
        m2.room_was = r;
    else {
        door(0);
        door(1);
    }
    if (hatch())
        clear = 0;
    in_water();
    if (clear)
        hide();
}

/* --- the shark that wants spray -------------------------------------------*/

static void shark_show(void)
{
    things[4] = things[0];
    things[0].x = m2.shark_x;
    things[0].y = m2.shark_y;
    things[0].picture = m2.shark_picture;
    things[0].small = 0;
    things[0].owner = 2;
    hide_5();
}

static void shark_turns(void)
{
    m2.shark_time = (chance() & 0x7F) | 0x32;
    m2.shark_right = ~m2.shark_right;
}

static u8 shark_opens(void)
{
    m2.shark_picture = ++m2.shark_time + 0x1F;
    shark_show();
    return m2.shark_picture == 0x24;
}

static void shark(void)
{
    u8 turn = 1;

    common(0);
    switch (m2.shark) {
    case 0:
        m2.shark_x = 0x88;
        m2.shark_y = 0x50;
        m2.shark = 1;
        m2.shark_right = 0;
        m2.shark_time = 0x32;
        m2.shark_picture = 0;
        shark_show();
        break;
    case 1:
        sound(12);
        if (m2.shark_right) {
            m2.shark_picture = 0x28;
            if (++m2.shark_x < 0xD8)
                turn = 0;
            else
                shark_turns();
        }
        if (turn) {
            m2.shark_picture = 0x28 | TURNED;
            if (--m2.shark_x < 0x30)
                shark_turns();
        }
        while (!--m2.shark_time)
            shark_turns();
        shark_show();
        if (!near(me->x, m2.shark_x, 2, 2))
            break;
        m2.shark_time = 0;
        m2.shark = has(SHARK_OFF) ? 2 : 3;
        break;
    case 2:
        if (!shark_opens())
            break;
        m2.shark_picture = 0x25;
        m2.shark = 4;
        m2.shark_y = 0x64;
        drop_used(SHARK_OFF);
        break;
    case 3:
        if (!shark_opens())
            break;
        m2.shark = 4;
        drop_used(AQUA_LUNG);
        break;
    default:
        shark_show();
    }
}

/* --- the bosun of the submarine, who has something to give ----------------*/

static void sailor_show(void)
{
    if (room == m2.sailor_room)
        body_show(4, m2.sailor_frame, m2.sailor_x, 0x60);
}

static void sailor(void)
{
    u8 f;

    m2.door[1] = m2.sailor_gone ? 1 : 3;
    switch (m2.sailor) {
    case 0:
        m2.sailor_room = 0;
        m2.sailor_x = 0xBE;
        m2.sailor_frame = 0x24;
        sailor_show();
        m2.sailor = 1;
        break;
    case 1:
        sailor_show();
        if (near(me->x, m2.sailor_x, 12, 12)) {
            m2.sailor = 2;
            m2.sailor_step = 0;
            return;
        }
        break;
    case 2:
        if (me->item[0] && me->item[1] && !m2.sailor_step) {
            if (!m2.take_said) {
                m2.take_said = 1;
                message(16);
            }
            m2.sailor = 1;
        } else {
            f = og(GIVE_FRAMES + m2.sailor_step++);
            if (f == 0xFF) {
                m2.sailor = 3;
                m2.sailor_step = 0;
                break;
            }
            if (f & 0x80) {
                me->item[me->item[0] ? 1 : 0] = CARD_BLUE;
                want_panel = 1;
            }
            m2.sailor_frame = f & 0x7F;
        }
        sailor_show();
        break;
    case 3:
        if (++m2.sailor_step >= 12)
            m2.sailor_step = 0;
        m2.sailor_frame = ((m2.sailor_step >> 1) + 0x1E) | TURNED;
        sailor_show();
        m2.sailor_x += 2;
        if (m2.sailor_x >= 0xE6) {
            m2.sailor_gone = 0xFF;
            m2.level[1] = FULL;
            m2.sailor = 4;
        }
        break;
    default:
        common(1);
        return;
    }
    common(0);
}

/* --- the reactor ----------------------------------------------------------*/

static void reactor_room(void)
{
    if (!me->flag) {
        if (!m2.radiation_said) {
            m2.radiation_said = 1;
            message(19);
        }
        if (!hurt(0, 1))
            struck(0x16);
    }
    common(1);
}

/* Two keys at the same time shut the reactor down. The red card is a trap. */
static u8 key_turn(who_t *w, u8 *time)
{
    u8 left = near(w->x, 0x14, 4, 4), right = near(w->x, 0xB0, 4, 4);

    if (*time) {
        if (!--*time && w->state == ST_KEY)
            w->state = ST_WALK;
        return 0;
    }
    if (uses(CARD_RED)) {
        if (!left && !right)
            return 0;
        w->state = ST_KEY;
        m2.launched = 0xFF;
        return 1;
    }
    if (uses(CARD_BLUE) || uses(CARD_CREDIT)) {
        if (!left)
            return 0;
    } else if (!uses(CARD_YELLOW) || !right)
        return 0;
    w->state = ST_KEY;
    return 1;
}

static void reactor(void)
{
    if (key_turn(&who[0], &m2.key_time[0]))
        m2.key_time[0] = 0x32;
    if (key_turn(&who[1], &m2.key_time[1]))
        m2.key_time[1] = 0x32;
    if (m2.key_time[0] && m2.key_time[1]) {
        if (!m2.reactor_off)
            message(21);
        m2.reactor_off = 0xFF;
    } else if ((m2.key_time[0] || m2.key_time[1]) && room != cold->room
               && message_rest >= 0xA0)
        message(20);
    common(1);
}

static void way_out(void)
{
    if (m2.reactor_off && water_all() < 0x270 && near(me->x, 0x90, 16, 16))
        m2.won = 0xFF;
    common(1);
}

/* --- valves and torpedoes -------------------------------------------------*/

static void wheel(void)
{
    u8 low = room < 0x1C, place;
    u8 *valve = low ? &m2.valve_low[room - 0x0E] : &m2.valve_high[room - 0x1C];

    if (m2.wheel_wait)
        --m2.wheel_wait;
    else {
        place = me->x - (u8)(og(VALVE_PLACES + room) << 3);
        if (place >= 0x78 && place < 0x82 && (keys() & FIRE)
            && !*(low ? &m2.moves_low : &m2.moves_high)) {
            sound(6);
            *valve ^= 1;
            *(low ? &m2.moves_low : &m2.moves_high) = *valve & 1 ? 1 : 0x81;
            m2.wheel_wait = 0x31;
        }
    }
    common(1);
}

static void torpedo(u8 *fired, u8 x, u8 y)
{
    hide_5();
    show_4(*fired ? 0x2E : 0x2D, x, y, 0xFF);
    if ((u8)(me->x + 10 - x) < 8 && (keys() & FIRE) && !*fired) {
        *fired = 0xFF;
        want_quiet = 1;
        say_state = 0;
        message(12);
        sound(16);
    }
    common(0);
}

/* --- the diver's fish, outside --------------------------------------------*/

static void fish_show(void)
{
    show_4(0x26, m2.fish_x, m2.fish_y, 0xFF);
    things[5].picture = 0xFF;
}

static void fish_turns(void)
{
    m2.fish_time = (chance() & 0x7F) | 0x32;
    m2.fish_right = ~m2.fish_right;
}

static void fish(void)
{
    u8 to, turn = 1;

    if (!m2.fish) {
        m2.fish_x = 0x78;
        m2.fish_y = 0x60;
        m2.fish = 1;
        m2.fish_right = 0;
        m2.fish_time = 0x32;
        fish_show();
        common(1);
        return;
    }
    if (m2.fish & 0x80) {
        common(1);
        return;
    }
    if (m2.fish_right) {
        if (++m2.fish_x < 0xEF)
            turn = 0;
        else
            fish_turns();
    }
    if (turn && --m2.fish_x < 0x28)
        fish_turns();
    while (!--m2.fish_time)
        fish_turns();
    to = (chance() & 7) + 0x60;
    if (to > m2.fish_y)
        ++m2.fish_y;
    else if (to < m2.fish_y)
        --m2.fish_y;
    fish_show();
    if (near(me->x, m2.fish_x, 16, 8)) {
        m2.fish = 0xFF;
        me->item[me->item[0] ? 1 : 0] = CARD_YELLOW;
        want_panel = 1;
        sound(2);
    }
    common(0);
}

/* --- the shaft that a diver swims through ---------------------------------*/

static void swim_out(void)
{
    m2.swim = 0;
    me->y = 0x60;
    me->state = ST_WALK;
}

static void shaft(void)
{
    common(1);
    switch (m2.swim) {
    case 0:
        if (!has(AQUA_LUNG) || me->x >= 0x90 || me->x < 0x8C)
            return;
        m2.swim = me->room == 0x2A ? 1 : 2;
        me->state = ST_WAIT;
        return;
    case 1:
        if (!me->control)
            return;
        me->y -= 2;
        if (me->y < 0x18) {
            swim_out();
            me->x = m2.swum ? 0x96 : 0x88;
            m2.swum = ~m2.swum;
            go(0);
            me->room = room;
            return;
        }
        break;
    default:
        if (!me->control)
            return;
        me->y += 2;
        if (me->room != 0x1E) {
            if (me->y >= 0x60) {
                swim_out();
                me->x = 0x96;
                return;
            }
        } else if (me->y >= 0x80) {
            go(1);
            me->room = room;
            me->x = 0x96;
            me->y = 0x18;
        }
    }
    me->frame &= TURNED;
}

/* --- the states -----------------------------------------------------------*/

static void state(void)
{
    u8 deep, f;

    switch (me->state) {
    case ST_SWIM:
        deep = me->depth < FULL ? me->depth : FULL;
        me->y = 0x92 - deep;
        if (deep == FULL) {
            f = og(DROWN_FRAMES + (++me->act >> 1));
            if (f & 0x80)
                st_down();
            else
                frame_set(f);
            break;
        }
        frame_set(0x10);
        if (!hurt(0, 2))
            me->health = 1;
        break;
    case ST_IN_LIFT:
        frame_set(10);
        break;
    case ST_KEY:
        me->frame = (u8)(0x1D + me->base) | TURNED;
    }
}

/* --- the mission ----------------------------------------------------------*/

static void here(void)
{
    switch (kind) {
    case 0x24: shark(); break;
    case 0x26: sailor(); break;
    case 0x28: reactor_room(); break;
    case 0x2A:
        wheel();
        if (room == 0x1E && m2.level[0x1E] == FULL)
            shaft();
        break;
    case 0x2C: reactor(); break;
    case 0x2E: way_out(); break;
    case 0x30: torpedo(&m2.fired[0], 0xA8, 0x50); break;
    case 0x32: torpedo(&m2.fired[1], 0x20, 0x58); break;
    case 0x34: common(1); break;
    case 0x36: fish(); break;
    case 0x38: shaft(); break;
    default: hide();
    }
}

static void entered(void)
{
    u8 n;

    m2.new_room = 6;
    m2.hatch = 0;
    m2.key_time[0] = m2.key_time[1] = 0;
    for (n = 0; n != 2; ++n)
        if (who[n].state == ST_KEY)
            who[n].state = ST_WALK;
}

static void first(void)
{
    u8 n, *p = (u8 *)&m2;

    for (n = sizeof m2; n; --n)
        *p++ = 0;
    for (n = 0; n != ROOMS; ++n) {
        m2.door[n] = og(DOORS_START + n);
        m2.level[n] = og(DOORS_START + ROOMS + n);
    }
    m2.door_side = m2.door_room = 0xFF;
    who[0].room = who[1].room = 3;
}

static void pass(void)
{
    water();
    water_sound();
    who_pass();
    say_pass();
    items_choose();
    bodies_show();
    me = hot;
    here();
    monitors_pass();
    clock_pass();
    if (!m2.dry_said && water_all() < 0x270) {
        m2.dry_said = 0xFF;
        message(22);
    }
}

static u8 end(void)
{
    if (m2.launched)
        return 4;
    if (!time_left)
        return 3;
    if (who[1].dead)
        return 1;
    if (m2.reactor_off)
        return m2.won ? 2 : 0;
    return who[0].dead ? 1 : 0;
}

const mission_t mission_2 = {
    &tables, first, entered, 0, state, here, pass, end, 23, 0xFF
};

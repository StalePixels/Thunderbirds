/* Mission 1: the mine. Its rooms, by their kind, and its states.
 * docs/map.md has the rules. */
#include "rules.h"

#define TORCH       1       /* the items */
#define LAMP        2
#define DRILL       3
#define GREASE      6
#define LADDER      8
#define CABLE       9
#define PLUNGER     10
#define FUSE        11
#define HAMMER      12
#define SPANNER     13

#define ST_FALLEN       6
#define ST_GREASE       7
#define ST_LAY          8
#define ST_DRILL        9
#define ST_SWIM         10
#define ST_CALL         11
#define ST_PUMP         12
#define ST_BLAST        14
#define ST_HAMMER       17
#define ST_IN_LIFT      18
#define ST_PUSH         19
#define ST_FALL         20
#define ST_FLOOR        21
#define ST_WAIT         22
#define ST_TO_CLAW      23
#define ST_ROLL         24
#define ST_RIDE         25

#define HAMMER_FRAMES   0x9409
#define DROWN_FRAMES    0x97B0
#define PUSH_STEPS      0x9C61
#define PUSH_FRAMES     0x9C65
#define FALLEN_FRAMES   0x9D84
#define GREASE_FRAMES   0x9DB3
#define PUMP_FRAMES     0x9E82
#define BLAST_FRAMES    0x9F46
#define CLAW_PICTURES   0xD33E
#define HEIGHTS         0xDC3E

#define CART_ROOM_END   0x16
#define RIDE_ROOM       0x1E

static const tables_t tables = {
    0xA027, 0xC7D6, 0xC4AC, 0xC425, 0xC7BC, 0x9562, 0x964E, 0x97B5, 0x94B0, 0xC772, 99, 2
};

static void turned_frame(u8 f)
{
    me->frame = (me->frame & TURNED) | f;
}

static void frame_only(void)
{
    frame_set(10);
}

/* Away from x, on the side where the character can stand. */
static void fall_start(u8 state)
{
    act_start(state);
    me->flag = 0;
}

/* --- the water ------------------------------------------------------------*/

static void water_at(who_t *w)
{
    int16_t deep = 0x68 + (int16_t)(w->height - m1.water);

    if ((int16_t)(w->height - m1.water) >= 0)
        deep = 0x68;
    if (deep < 0)
        deep = 0;
    if (w->control)
        m1.depth = (u8)deep;
    if (w->state != ST_SWIM && !w->dead && (u8)(0x68 - deep + 0x26) < w->y) {
        w->act = 0;
        w->state = ST_SWIM;
    }
    w->depth = (u8)deep;
}

static void water(void)
{
    if (!(passes & 3)) {
        ++m1.water;
        if (m1.water & 0x8000)
            --m1.water;
        if (!m1.pumped)
            m1.water -= 2;
    }
    water_at(hot);
    water_at(cold);
}

static u16 height_of(u8 r)
{
    return og(HEIGHTS + r) * 104;
}

/* --- the dark -------------------------------------------------------------*/

static void dark(void)
{
    if (has(TORCH) || has(LAMP))
        return;
    me->lit = 0;
    if (!hurt(0, 1))
        struck(0x1B);
}

static void dark_pass(void)
{
    u8 lit = hot->lit;

    if (hot->room == cold->room)
        lit |= cold->lit;
    if (!lit)
        m1.lit_shown = 0;
    else if (!m1.lit_shown)
        room_enter();
}

/* --- the cart -------------------------------------------------------------*/

static void cart_show(void)
{
    hide_5();
    if (m1.cart_room == me->room)
        show_4(0x30, m1.cart_x, m1.cart_y, 0);
    else
        things[4].picture = NOTHING;
}

static void cart(void)
{
    dark();
    if (m1.cart)
        return;
    m1.cart_x = 0x80;
    m1.cart_y = 0x60;
    m1.cart_room = 0x19;
    m1.cart_time = m1.cart_wait = 0x14;
    cart_show();
    if ((me->frame & TURNED) || (u8)(me->x - 0x0E) < m1.cart_x
        || (u8)(me->x - 0x0E - m1.cart_x) >= 6)
        return;
    if (uses(GREASE)) {
        m1.cart_loose = 0xFF;
        me->x = 0x96;
        me->state = ST_GREASE;
        return;
    }
    if (!m1.stiff_said) {
        m1.stiff_said = 1;
        message(17);
    }
    if (me->state != ST_WALK || !(keys() & FIRE))
        return;
    m1.cart = m1.cart_loose ? 1 : 2;
    me->state = ST_PUSH;
}

/* The room with the cart is dark and its stones do not fall. */
static void cart_here(void)
{
    if (me->room != CART_ROOM_END)
        kinds[me->room] = 0x02;
}

static void cart_next_room(void)
{
    if (me->room != CART_ROOM_END + 1)
        kinds[me->room - 1] = 0x02;
    kinds[me->room] = 0x1A;
    move_to(2);
}

static void cart_arrives(void)
{
    m1.cart_room = me->room;
    m1.cart_x = 0xD0;
    me->x = 0xE8;
}

static void cart_end(void)
{
    if (me->room == CART_ROOM_END && m1.cart_x <= 0x70) {
        act_start(ST_WALK);
        me->y = 0x60;
        m1.cart_y = 0x70;
        m1.cart_there = 0xFF;
    }
    if (room == me->room)
        cart_show();
}

static void st_push(void)
{
    u8 apart, least;

    cart_here();
    if (--m1.cart_wait == 0) {
        --m1.cart_time;
        least = m1.cart_loose ? 1 : 20;
        if (least >= m1.cart_time)
            m1.cart_time = least;
        m1.cart_wait = m1.cart_time;
        if (++me->act >= 4)
            me->act = 0;
        turned_frame(og(PUSH_FRAMES + me->act));
        apart = og(PUSH_STEPS + me->act);
        if (m1.cart_x >= apart) {
            m1.cart_x -= apart;
            me->x = m1.cart_x + 0x1A;
        } else {
            m1.cart_x -= apart;
            cart_next_room();
            if (m1.cart_time == 1)
                me->state = ST_ROLL;
            cart_arrives();
        }
    }
    cart_end();
}

static void st_roll(void)
{
    cart_here();
    me->frame = me->y = 0x48;
    m1.cart_x -= 6;
    me->x = m1.cart_x + 0x1A;
    if (me->x < 0x18) {
        cart_next_room();
        cart_arrives();
    }
    cart_end();
}

/* --- the ride between two shafts ------------------------------------------*/

static void ride_start(u8 to)
{
    hide();
    if (me->x >= 0x70)
        return;
    me->state = ST_RIDE;
    m1.ride_to = to;
    room = me->room = RIDE_ROOM;
    me->act = 0x64;
    room_enter();
}

static void ride(void)
{
    hide();
    if (--me->act) {
        sound(22);
        return;
    }
    room = me->room = m1.ride_to;
    me->x += 6;
    me->state = ST_WALK;
    room_enter();
}

/* --- the lift -------------------------------------------------------------*/

static void lift_show(void)
{
    hide_5();
    if (m1.lift_room == me->room)
        show_4(0x2F, 0x80, m1.lift_y, 0);
    else
        things[4].picture = NOTHING;
}

static void lift_leave(void)
{
    if (me->state == ST_IN_LIFT) {
        me->y = 0x60;
        me->state = ST_WALK;
    }
}

/* It goes up in state 1 and down in state 2, and waits at each end. */
static void lift(void)
{
    if (!m1.lift) {
        m1.lift_room = 0x38;
        m1.lift_y = 0x60;
        m1.lift_wait = 0x64;
        lift_show();
        if ((u8)(me->x - 0x68) >= 8)
            return;
        if (!uses(HAMMER)) {
            if (!m1.jammed_said) {
                m1.jammed_said = 1;
                message(14);
            }
            return;
        }
        if (me->state == ST_WALK && (me->frame & TURNED))
            act_start(ST_HAMMER);
        return;
    }
    do {
        if (m1.lift_wait) {
            --m1.lift_wait;
            lift_leave();
            break;
        }
        if ((me->state == ST_IN_LIFT || (m1.lift_y == 0x60 && me->room == m1.lift_room))
            && me->x >= 0x78 && me->x < 0x8C) {
            me->y = m1.lift_y - 6;
            act_start(ST_IN_LIFT);
        } else
            lift_leave();
        if (m1.lift == 1) {
            if (--m1.lift_y < 9) {
                if (--m1.lift_room == 0x37)
                    --m1.lift_room;
                m1.lift_y = 0x7A;
                if (me->state == ST_IN_LIFT) {
                    go(0);
                    me->room = room;
                }
                break;
            }
            if (m1.lift_y != 0x60)
                break;
            m1.lift_wait = 0x64;
            if (m1.lift_room != 0x32)
                break;
            m1.lift = 2;
        } else {
            if (++m1.lift_y == 0x7A) {
                if (++m1.lift_room == 0x37)
                    ++m1.lift_room;
                m1.lift_y = 9;
                if (me->state == ST_IN_LIFT) {
                    go(1);
                    me->room = room;
                }
                break;
            }
            if (m1.lift_y != 0x60)
                break;
            m1.lift_wait = 0x64;
            if (m1.lift_room != 0x38)
                break;
            m1.lift = 1;
        }
    } while (1);
    lift_show();
}

/* --- the rescue: one calls the claw, the other goes up with it ------------*/

static void claw_show(void)
{
    if (me->room != 0x24) {
        hide();
        return;
    }
    m1.claw_turn = (m1.claw_turn + 1) & 0x3F;
    show_4(og(CLAW_PICTURES + (m1.claw_turn >> 1)), m1.claw_x, m1.claw_y - 0x18, 0);
    things[5].picture = 0x2E;
    things[5].x = m1.claw_x;
    things[5].y = m1.claw_y;
    things[5].small = 0;
    things[5].owner = 2;
}

static void stop_at(who_t *w, u8 x)
{
    me = w;
    frame_only();
    w->x = x;
}

static void hole(void)
{
    if (me->x >= 0x6C && me->x < 0x84 && me->state != ST_FALL)
        fall_start(ST_FALL);
}

static void rescue(void)
{
    switch (m1.rescue) {
    case 0:
        m1.claw_x = 0x78;
        m1.claw_y = 0x68;
        m1.claw_calls = 0;
        claw_show();
        if (who[0].room == room && who[0].x >= 0x60) {
            stop_at(&who[0], 0x60);
            if (who[1].room != room || who[1].x >= 0x98)
                return;
            me = &who[1];
            act_start(ST_CALL);
            me = &who[0];
            act_start(ST_TO_CLAW);
            m1.claw_calls = 0xFF;
            message(2);
            m1.rescue = 1;
        } else if (who[1].room == room && who[1].x < 0x88)
            stop_at(&who[1], 0x88);
        return;
    case 1:
        claw_show();
        if (message_on)
            return;
        m1.claw_calls = 0;
        message(3);
        m1.rescue = 2;
        m1.claw_up = m1.rope = 0;
        /* fall through */
    case 2:
        if (!message_on) {
            if (!m1.claw_up) {
                m1.rope += 2;
                if (m1.rope == 0x46)
                    m1.claw_up = 2;
            } else {
                --m1.claw_y;
                --who[0].y;
                if (!--m1.rope) {
                    m1.rescue = 3;
                    who[0].frame = NOTHING;
                    who[0].dead = 0xFF;
                    m1.saved = 0xFF;
                    hot = &who[1];
                    cold = &who[0];
                    who[1].state = ST_WALK;
                    want_panel = 1;
                    return;
                }
            }
        }
        claw_show();
        return;
    default:
        hole();
    }
}

/* --- holes in the floor ---------------------------------------------------*/

static void hole_ladder(void)
{
    if (me->x >= 0x56 && me->x < 0x8C && uses(LADDER)) {
        if (me->item[0] == LADDER)
            me->item[0] = 0;
        if (me->item[1] == LADDER)
            me->item[1] = 0;
        want_panel = 1;
        act_start(ST_LAY);
    }
    if (me->x >= 0x64 && me->x < 0x84) {
        if (m1.ladder_on)
            return;
        if (!m1.ladder_laid)
            fall_start(ST_FALL);
        m1.ladder_on = 0xFF;
    } else if (m1.ladder_on) {
        m1.ladder_on = 0;
        if (!--m1.ladder_uses)
            m1.ladder_laid = 0;
    }
}

static void holes(void)
{
    hide_5();
    if (m1.cart_room != room)
        hide();
    m1.hole_room = room;
    if (room == 6)
        hole_ladder();
    else if (room == CART_ROOM_END) {
        if (m1.cart_there) {
            hide();
            things[4].picture = 0x30;
            things[4].owner = 2;
            things[4].x = things[4].y = 0x70;
        } else
            hole();
    } else
        rescue();
}

static void weak_floor(void)
{
    hide();
    if (me->x < 0xA8)
        return;
    if (me->state != ST_FLOOR) {
        fall_start(ST_FLOOR);
        m1.floor_step = 0;
        if (!message_on)
            message(1);
    }
    if (m1.floor_step != 5)
        ++m1.floor_step;
}

/* --- falling stones -------------------------------------------------------*/

static void stone_show(void)
{
    hide_5();
    if (m1.stone_room == me->room)
        show_4(0x31, m1.stone_x, m1.stone_y, 0);
    else
        things[4].picture = NOTHING;
}

static void stones(void)
{
    if (m1.stone_room != room) {
        m1.stone = 0;
        m1.stone_room = room;
    }
    if (m1.stone == 2) {
        ++m1.stone_time;
        m1.stone_y += m1.stone_time >> 1;
        if (m1.stone_y < 0x80) {
            if ((u8)(m1.stone_x - me->x + 10) < 20 && (u8)(m1.stone_y - me->y + 10) < 20
                && !hurt(0, 10))
                struck(0x1B);
            stone_show();
            return;
        }
        sound(20);
        m1.stone = 0;
    }
    if (!m1.stone) {
        m1.stone = 1;
        m1.stone_time = (chance() & 0x1F) | 4;
        m1.stone_x = chance();
        if (m1.stone_x >= 0xE8)
            m1.stone_x -= 0x18;
        m1.stone_y = 0;
    }
    if (!--m1.stone_time) {
        m1.stone_y = 0;
        m1.stone = 2;
    }
    stone_show();
}

/* --- dynamite, the pump and the laser drill -------------------------------*/

static void dynamite(void)
{
    hide();
    if (m1.rocks || room != 0x28 || me->x >= 0x70)
        return;
    frame_only();
    if (!m1.rocks_said) {
        m1.rocks_said = 1;
        message(16);
    }
    me->x = 0x70;
    if (me->item[0] == PLUNGER ? me->item[1] != FUSE
                               : me->item[1] != PLUNGER || me->item[0] != FUSE)
        return;
    m1.rocks = 1;
    act_start(ST_BLAST);
}

static void pump(void)
{
    hide();
    if (me->x < 0x74 || me->x >= 0x84)
        return;
    if (!uses(SPANNER)) {
        if (!m1.pump_said) {
            m1.pump_said = 1;
            message(15);
        }
        return;
    }
    m1.pump_said = 1;
    if (me->state != ST_PUMP && !m1.pumped)
        act_start(ST_PUMP);
}

static void drill(void)
{
    hide();
    if (m1.drill != 3)
        ++m1.melt;
    if (!m1.drill) {
        if (m1.drill_free) {
            m1.drill = 3;
            return;
        }
        if (me->x >= 0xC8) {
            me->x = 0xC6;
            frame_only();
        }
        if (me->x < 0xC6 || !uses(DRILL))
            return;
        if (has(CABLE)) {
            m1.drill = 1;
            me->state = ST_DRILL;
            m1.drill_step = 0;
        } else if (!message_on)
            message(18);
    } else if (m1.drill == 1 && ++m1.drill_step >= 0x64) {
        m1.drill = 3;
        who[0].state = ST_WALK;
    }
}

static void way_out(void)
{
    hide();
    if (m1.saved && me->x < 0x40)
        m1.won = 0xFF;
}

/* --- the states -----------------------------------------------------------*/

/* The falling body, before the fall itself. */
static void st_fallen(void)
{
    u8 f = og(FALLEN_FRAMES + me->act);

    if (f & 0x80) {
        me->state = ST_DOWN;
        me->act = 0;
        return;
    }
    frame_set(f);
    ++me->act;
}

/* 0 while the character still loses its feet. */
static u8 fall_go(void)
{
    if (me->flag)
        return 1;
    st_fallen();
    ++me->y;
    if (me->state)
        return 0;
    me->flag = 0xFF;
    return 1;
}

static void st_fall(void)
{
    if (!fall_go())
        return;
    me->state = ST_FALL;
    if (++me->y != 0x78)
        return;
    me->state = ST_WALK;
    sound(4);
    if (!hurt(0, 40)) {
        me->state = ST_DOWN;
        me->x += 0x10;
        me->y = 0x60;
        return;
    }
    me->x += me->frame & TURNED ? -8 : 8;
    me->y = 0x60;
    turned_frame(me->base);
}

static void st_floor(void)
{
    if (!fall_go())
        return;
    if (room != 0x1D) {
        me->state = ST_FLOOR;
        if (++me->y != 0x7E)
            return;
        move_to(1);
        me->y = 0;
        me->x = 0xA8;
        me->act = 0;
        return;
    }
    me->y += ++me->act;
    if (me->y < 0x60)
        return;
    if (++me->x == 0xAA)
        me->y = 0x58;
    else {
        if (me->x == 0xAB)
            --me->x;
        me->y = 0x60;
    }
    if (me->act == 0x11)
        sound(4);
    if (me->act != 0x46)
        return;
    me->state = ST_WALK;
    if (!hurt(0, 20)) {
        struck(0x1B);
        me->y = 0x60;
        return;
    }
    go(0);
    me->room = room;
    me->state = ST_WALK;        /* the weak floor above has set another one */
    me->x = 0x64;
    turned_frame(me->base);
    me->y = 0x60;
}

static void walk_on(void)
{
    me->x += og(tables.walk + (me->frame & 0x7F));
    if (++me->step >= 6)
        me->step = 0;
}

static void st_blast(void)
{
    u8 f;

    if (me->room == 0x29 && me->x >= 0x64) {
        f = og(BLAST_FRAMES + (++me->act >> 1));
        if (f & 0x80) {
            m1.rocks = 2;
            sound(16);
            act_start(ST_WALK);
        } else
            turned_frame(f);
        return;
    }
    walk_on();
    me->frame = (me->frame & TURNED) | (u8)((me->step ^ TURNED) + me->base);
    if (me->x < 0xE8)
        return;
    move_to(3);
    me->x = 0x04;
}

static void st_swim(void)
{
    u8 deep = me->depth < 0x68 ? me->depth : 0x68, f;

    me->y = 0x92 - deep;
    if (deep == 0x68) {
        f = og(DROWN_FRAMES + (++me->act >> 1));
        if (f & 0x80)
            st_down();
        else
            frame_set(f);
        return;
    }
    frame_set(0x10);
    if (!hurt(0, 2))
        me->health = 1;
}

static void state(void)
{
    u8 f;

    switch (me->state) {
    case ST_FALLEN:
        st_fallen();
        break;
    case ST_GREASE:
        if (passes & 3)
            break;
        f = og(GREASE_FRAMES + ++me->act);
        if (f & 0x80) {
            act_start(ST_PUSH);
            m1.cart = 1;
        } else
            turned_frame(f);
        break;
    case ST_LAY:
        me->y = 0x60;
        f = og(tables.pick + me->act);
        if (f == 0xFF) {
            m1.ladder_laid = 0xFF;
            m1.ladder_uses = 3;
            m1.ladder_on = 0;
            me->state = ST_WALK;
        } else {
            ++me->act;
            frame_set(f & 0x7F);
        }
        break;
    case ST_DRILL:
        f = passes >> 1 & 1;
        if (f)
            sound(0);
        turned_frame(0x2A + f);
        break;
    case ST_SWIM:
        st_swim();
        break;
    case ST_CALL:
        while ((f = og(tables.look + me->act)) & 0x80)
            me->act = 0;
        turned_frame(f);
        if (!(passes & 3))
            ++me->act;
        if (!m1.claw_calls)
            act_start(ST_WAIT);
        break;
    case ST_PUMP:
        if (passes & 7)
            break;
        f = og(PUMP_FRAMES + (me->act >> 1));
        if (f & 0x80) {
            m1.pumped = 0xFF;
            act_start(ST_WALK);
        } else {
            turned_frame(f);
            me->x = 0x74;
            ++me->act;
        }
        break;
    case ST_BLAST:
        st_blast();
        break;
    case ST_HAMMER:
        f = og(HAMMER_FRAMES + me->act);
        if (f == 0xFF) {
            m1.lift = 1;
            act_start(ST_WALK);
            break;
        }
        if ((f & 0x80) && !(passes & 3))
            sound(18);
        turned_frame(f & 0x7F);
        if (!(passes & 3))
            ++me->act;
        break;
    case ST_IN_LIFT:
    case ST_WAIT:
        frame_only();
        break;
    case ST_PUSH:
        st_push();
        break;
    case ST_FALL:
        st_fall();
        break;
    case ST_FLOOR:
        st_floor();
        break;
    case ST_TO_CLAW:
        walk_on();
        me->frame = (me->step ^ TURNED) + me->base;
        if (me->x >= 0x7E)
            act_start(ST_RIDE);
        break;
    case ST_ROLL:
        st_roll();
    }
}

/* --- the mission ----------------------------------------------------------*/

static void here(void)
{
    me = hot;
    me->lit = 0xFF;
    switch (kind) {
    case 0x02: cart(); break;
    case 0x04: ride_start(0x1F); break;
    case 0x06: ride(); break;
    case 0x08: ride_start(0x12); break;
    case 0x0A: rescue(); break;
    case 0x0C: dynamite(); break;
    case 0x0E: pump(); break;
    case 0x10:
    case 0x12:
    case 0x14:
    case 0x16: stones(); break;
    case 0x18: weak_floor(); break;
    case 0x1A: hide(); dark(); break;
    case 0x1C: lift(); break;
    case 0x1E: holes(); break;
    case 0x20: drill(); break;
    case 0x22: way_out(); break;
    default: hide();
    }
    me = hot;
}

static void entered(void)
{
    cold->height = height_of(cold->room);
    hot->height = height_of(room);
    m1.hole_room = m1.stone_room = 0xFF;
}

static void drawn(void)
{
    m1.lit_shown = hot->lit ? 1 : 0;
}

static void first(void)
{
    u8 n, *p = (u8 *)&m1;

    for (n = sizeof m1; n; --n)
        *p++ = 0;
    m1.water = 0x10D6;
    who[0].x = 0x14;
    who[1].room = 0x43;
}

static void pass(void)
{
    water();
    who_pass();
    items_choose();
    here();
    bodies_show();
    dark_pass();
    say_pass();
    monitors_pass();
    clock_pass();
}

static u8 end(void)
{
    if (!time_left)
        return 3;
    if (who[1].dead)
        return 1;
    if (m1.saved)
        return m1.won ? 2 : 0;
    return who[0].dead ? 1 : 0;
}

const mission_t mission_1 = {
    &tables, first, entered, drawn, state, here, pass, end, 19, RIDE_ROOM
};

/* Mission 4: the Hood. Its rooms, by their kind, and its states.
 * docs/map.md has the rules. */
#include "rules.h"

#define SHADES      1       /* the items */
#define GLUE        2
#define YOYO        3
#define PISTOL      4
#define MINE        6
#define PIANO_KEY   7
#define MUSIC       8
#define FILM        9

#define ST_STUCK    18
#define ST_SHOOT    29
#define ST_YOYO     30

#define SHOOT_FRAMES    0x8C79
#define YOYO_FRAMES     0x8CB7
#define GLUED_FRAMES    0xCA6E

#define WAY_UP      0
#define WAY_DOWN    1
#define WAY_LEFT    2
#define WAY_RIGHT   3

static const tables_t tables = {
    0x8E1D, 0xC490, 0xB2EB, 0xB2B5, 0xC47E, 0x8779, 0x8865, 0x8977, 0x86B7, 0xC434, 25, 2
};

/* Fire at x, once for each press. */
static u8 lever_at(u8 x)
{
    return near(x, me->x, 4, 6) && (keys() & FIRE);
}

/* --- what the characters do with their items ------------------------------*/

static void tools(void)
{
    if (m4.disarmed && (who[0].item[0] == FILM || who[0].item[1] == FILM
                        || who[1].item[0] == FILM || who[1].item[1] == FILM))
        m4.won = 0xFF;
    if (uses(YOYO) && me->state == ST_WALK && me->y == 0x60)
        act_start(ST_YOYO);
    if (!m4.gun_done && uses(PISTOL) && !m4.shot_wait && me->y == 0x60) {
        m4.shot_wait = 0x32;
        act_start(ST_SHOOT);
        m4.shot = 0xFF;
    }
    if (m4.shot_wait && !--m4.shot_wait)
        m4.shot = 0;
    if (uses(GLUE) && me->y == 0x60 && me->x >= 0x10 && me->x < 0xD8) {
        drop_used(GLUE);
        m4.glue_x = me->x;
        m4.glue_room = me->room;
        if (me->room < 8 || me->room >= 13)
            m4.glued = me;
    }
}

/* --- the piano that goes down ---------------------------------------------*/

static u8 at_piano(void)
{
    return me->room == m4.crate_room && near(m4.crate_x, me->x, 6, 6);
}

static void ride(u8 n)
{
    who_t *was = me;

    me = &who[n];
    if (me->room == m4.crate_room && near(m4.crate_x, me->x, 12, 12)) {
        stand();
        me->y = m4.crate_y;
        me->x = m4.ride_x[n];
        me->state = ST_WALK;
        m4.rides[n] = 0xFF;
    }
    me = was;
}

static void piano(void)
{
    u8 n;

    hide();
    switch (m4.crate) {
    case 0:
        m4.crate_picture = 0x24;
        m4.crate_x = 0x64;
        m4.crate_y = 0x60;
        m4.crate_room = 4;
        if (at_piano() && uses(PIANO_KEY)) {
            drop_used(PIANO_KEY);
            m4.crate = 1;
        }
        break;
    case 1:
        m4.crate_picture = 0x25;
        if (at_piano() && uses(MUSIC)) {
            drop_used(MUSIC);
            m4.crate = 2;
            m4.crate_time = 0;
        }
        break;
    case 2:
        if (++m4.crate_time == 0x96) {
            m4.crate = 3;
            m4.ride_x[0] = who[0].x;
            m4.ride_x[1] = who[1].x;
        } else
            m4.crate_picture = 0x26 + ((m4.crate_time >> 1) & 3);
        break;
    case 3:
        ++m4.crate_y;
        ride(0);
        ride(1);
        bodies_show();
        if (m4.crate_y != 0x80)
            break;
        m4.crate = 4;
        m4.crate_room = 10;
        m4.crate_y = 0x60;
        for (n = 0; n != 2; ++n)
            if (m4.rides[n]) {
                who[n].room = 10;
                who[n].y = 0x60;
            }
        if (m4.rides[who[0].control ? 0 : 1]) {
            room = 10;
            no_rules = 1;
            room_enter();
            no_rules = 0;
        }
    }
    things[4].picture = NOTHING;
    if (room == m4.crate_room)
        show_4(m4.crate_picture, m4.crate_x, m4.crate_y, 0);
}

/* --- two drawers in a desk: one is a trap ---------------------------------*/

static void desk(void)
{
    who_t *was = me;

    hide();
    switch (m4.desk) {
    case 0:
        if (near(0x54, me->x, 2, 10) && (keys() & FIRE) && !m4.drawer[0]) {
            sound(6);
            m4.drawer[0] = 0xFF;
            m4.desk = 1;
        }
        if (near(0xA6, me->x, 2, 10) && (keys() & FIRE) && !m4.drawer[1]) {
            sound(6);
            m4.drawer[1] = 0xFF;
            m4.desk = 2;
        }
        break;
    case 1:
        if (++m4.desk_time == 0x10) {
            reveal();
            m4.desk = 0;
        }
        break;
    default:
        if (!m4.shocked)
            m4.shocked = me;
        if (++m4.desk_step < 6)
            break;
        stand();
        me = m4.shocked;
        frame_set(0x16);
        me->x = 0xB4;
        bodies_show();
        if (m4.desk_step == 0x0F) {
            me->state = ST_DOWN;
            sound(4);
        }
        me = was;
    }
}

/* --- the guard ------------------------------------------------------------*/

static void guard_show(void)
{
    hide();
    if (room != m4.guard_room)
        return;
    if ((m4.guard_frame & 0x7F) == 0x28)
        sound(0);
    body_show(4, m4.guard_frame, m4.guard_x, 0x60);
}

static void guard_falls(void)
{
    m4.guard_step = (m4.guard_step + 1) & 7;
    m4.guard_frame = (m4.guard_frame & TURNED) | ((m4.guard_step >> 1) + 0x0F);
    guard_show();
}

static void guard_stuck(void)
{
    m4.guard_step = (m4.guard_step + 1) & 0x0F;
    m4.guard_frame = (m4.guard_frame & TURNED) | og(GLUED_FRAMES + (m4.guard_step >> 1));
    guard_show();
}

static u8 guard_hits(who_t *w)
{
    if (w->room != m4.guard_room || !near(w->x, m4.guard_x + 2, 12, 10) || w->y < 0x40)
        return 0;
    w->state = ST_DOWN;
    m4.guard_wait = 4;
    sound(4);
    return 1;
}

static void guard_walks(void)
{
    u8 next;

    if (m4.guard_right) {
        m4.guard_frame |= TURNED;
        m4.guard_x += og(tables.walk + m4.guard_step);
        if (++m4.guard_step == 6)
            m4.guard_step = 0;
        next = exit_of(m4.guard_room, WAY_RIGHT);
        if (next & 0x80) {
            if (m4.guard_x >= 0xD8)
                m4.guard_right = 0;
        } else if (m4.guard_x >= 0xE8) {
            m4.guard_room = next;
            m4.guard_x = 0x03;
        }
    } else {
        m4.guard_frame &= ~TURNED;
        if (++m4.guard_step == 6)
            m4.guard_step = 0;
        m4.guard_x -= og(tables.walk + m4.guard_step);
        next = exit_of(m4.guard_room, WAY_LEFT);
        if (next & 0x80) {
            if (m4.guard_x < 0x08)
                m4.guard_right = 0xFF;
        } else if (m4.guard_x < 0x06) {
            m4.guard_room = next;
            m4.guard_x = 0xE8;
        }
    }
    m4.guard_frame = (m4.guard_frame & TURNED) | (m4.guard_step + 0x25);
    guard_show();
}

static void guard(void)
{
    u8 side;

    switch (m4.guard) {
    case 1:
        guard_stuck();
        return;
    case 2:
        guard_falls();
        return;
    }
    if (m4.shot && me->room == m4.guard_room) {
        m4.shot = 0;
        side = me->x < m4.guard_x ? TURNED : 0;
        if ((me->frame & TURNED) == side) {
            m4.gun_done = 0xFF;
            m4.guard = 2;
            guard_falls();
            return;
        }
    }
    if (m4.guard_room == m4.glue_room && near(m4.glue_x, m4.guard_x, 4, 6)) {
        m4.guard = 1;
        guard_stuck();
        return;
    }
    if (!m4.guard_ready) {
        m4.guard_ready = 0xFF;
        m4.guard_room = 0x0B;
        m4.guard_x = 0x90;
        m4.guard_right = 0xFF;
        m4.guard_step = 0;
    }
    if (m4.guard_wait)
        --m4.guard_wait;
    else if (guard_hits(&who[0]) || guard_hits(&who[1]))
        return;
    guard_walks();
}

/* --- a room with a laser and three sensors --------------------------------*/

static void laser_beam(void)
{
    u8 n;

    if (m4.laser_on && me->x > 0x44) {
        me->x = 0x44;
        if (!hurt(0, 20))
            struck(0x16);
    }
    if (m4.laser_on >= 5)
        sound(12);
    /* The beam takes three numbers for each of its lines. */
    n = m4.laser_on < 0x3F ? m4.laser_on : 0x3F;
    for (n *= 3; n; --n)
        chance();
}

static void sensors(void)
{
    u8 hit;

    if (!m4.laser)
        m4.laser_on = 0x40;
    laser_beam();
    if (m4.laser == 3) {
        if (m4.laser_on)
            --m4.laser_on;
    } else if (m4.shot) {
        hit = m4.shot;
        m4.shot = 0;
        if (me->frame & TURNED) {
            m4.sensor[m4.laser] = 0xFF;
            if (++m4.laser == 3)
                m4.gun_done = hit;
        }
    }
    hide();
}

/* --- the Hood's man, who walks and climbs. The shades hide you from him ---*/

static void spy_show(void)
{
    u8 f = m4.spy_frame & 0x7F;

    hide();
    if (room != m4.spy_room)
        return;
    if (f == 0x1F)
        sound(18);
    if (f == 0x23 || f == 0x24)
        sound(20);
    body_show(4, m4.spy_frame, m4.spy_x, m4.spy_y);
}

static u8 spy_sees(who_t *w)
{
    who_t *was = me;

    if (w->room != m4.spy_room || w->item[0] == SHADES || w->item[1] == SHADES)
        return 0;
    me = w;
    if (!hurt(0, 1))
        struck(0x16);
    me = was;
    if (++m4.spy_step == 6)
        m4.spy_step = 0;
    m4.spy_frame = (0x23 + ((m4.spy_step >> 2) & 1)) | (w->x < m4.spy_x ? 0 : TURNED);
    return 1;
}

#define SPY_LEFT    0
#define SPY_RIGHT   1
#define SPY_UP      2
#define SPY_DOWN    3

static void spy_step_on(void)
{
    if (++m4.spy_step == 6)
        m4.spy_step = 0;
}

static void spy_walk_show(void)
{
    m4.spy_frame = (m4.spy_frame & TURNED) | (m4.spy_step + 0x1D);
    spy_show();
}

static void spy_right(void);

/* 1 when he takes a ladder. */
static u8 spy_climbs(void);

static void spy_left(void)
{
    u8 next;

    m4.spy_frame &= ~TURNED;
    spy_step_on();
    m4.spy_x -= og(tables.walk + m4.spy_step);
    next = exit_of(m4.spy_room, WAY_LEFT);
    if ((next & 0x80) || next == 0x11) {
        if (m4.spy_x < 0x20 && !spy_climbs()) {
            m4.spy_way = SPY_RIGHT;
            spy_right();
            return;
        }
        if (m4.spy_way > SPY_RIGHT)
            return;
    } else if (m4.spy_x < 0x04) {
        m4.spy_room = next;
        m4.spy_x = 0xE8;
    }
    spy_walk_show();
}

static void spy_right(void)
{
    u8 next;

    m4.spy_frame |= TURNED;
    m4.spy_x += og(tables.walk + m4.spy_step);
    spy_step_on();
    next = exit_of(m4.spy_room, WAY_RIGHT);
    if ((next & 0x80) || next == 0x18 || next == 0x23) {
        if (m4.spy_x >= 0xB4 && !spy_climbs()) {
            m4.spy_way = SPY_LEFT;
            spy_left();
            return;
        }
        if (m4.spy_way > SPY_RIGHT)
            return;
    } else if (m4.spy_x >= 0xE8) {
        m4.spy_room = next;
        m4.spy_x = 0x04;
    }
    spy_walk_show();
}

static void spy_climb_show(void)
{
    m4.spy_frame = (m4.spy_frame & TURNED) | ((m4.spy_step >> 1) + 0x49);
    spy_show();
}

/* At the top or the bottom he walks on, away from the wall. */
static void spy_walks_on(u8 wall)
{
    u8 next = exit_of(m4.spy_room, WAY_LEFT);

    if ((next & 0x80) || (wall && next == 0x11)) {
        m4.spy_way = SPY_RIGHT;
        spy_right();
    } else {
        m4.spy_way = SPY_LEFT;
        spy_left();
    }
}

static void spy_up(void)
{
    u8 next;

    spy_step_on();
    m4.spy_y -= 2;
    next = exit_of(m4.spy_room, WAY_UP);
    if (!(next & 0x80)) {
        if (m4.spy_y < 0x08) {
            m4.spy_room = next;
            m4.spy_y = 0x80;
        }
    } else if (m4.spy_y < 0x61) {
        spy_walks_on(0);
        return;
    }
    spy_climb_show();
}

static void spy_down(void)
{
    u8 next;

    spy_step_on();
    m4.spy_y += 2;
    next = exit_of(m4.spy_room, WAY_DOWN);
    if (!(next & 0x80)) {
        if (m4.spy_y >= 0x80) {
            m4.spy_room = next;
            m4.spy_y = 0x04;
        }
    } else if (m4.spy_y >= 0x60) {
        spy_walks_on(1);
        return;
    }
    spy_climb_show();
}

static u8 spy_climbs(void)
{
    if (!(exit_of(m4.spy_room, WAY_UP) & 0x80)) {
        m4.spy_way = SPY_UP;
        spy_up();
        return 1;
    }
    if (!(exit_of(m4.spy_room, WAY_DOWN) & 0x80)) {
        m4.spy_way = SPY_DOWN;
        spy_down();
        return 1;
    }
    return 0;
}

static void spy(void)
{
    u8 seen;

    if (!m4.spy) {
        m4.spy = 1;
        hide();
        return;
    }
    if (!m4.spy_ready) {
        m4.spy_ready = 0xFF;
        m4.spy_room = 0x13;
        m4.spy_x = 0xE8;
        m4.spy_y = 0x60;
        m4.spy_way = SPY_LEFT;
        m4.spy_step = 0;
    }
    if (m4.spy_x >= 0x20 && m4.spy_x < 0xD8 && m4.spy_y == 0x60) {
        seen = spy_sees(&who[0]);
        seen |= spy_sees(&who[1]);
        if (seen) {
            spy_show();
            return;
        }
    }
    switch (m4.spy_way) {
    case SPY_LEFT: spy_left(); break;
    case SPY_RIGHT: spy_right(); break;
    case SPY_UP: spy_up(); break;
    default: spy_down();
    }
}

/* --- the bridge, the gate and the rocket ----------------------------------*/

static void bridge_and_spy(void)
{
    if ((room == 0x13 || room == 0x17) && !m4.gate && me->x >= 0xE0) {
        me->x = 0xE0;
        stand();
    }
    if (m4.bridge && room == 0x13 && near(0x20, me->x, 4, 6) && uses(MINE)) {
        m4.disarmed = 0xFF;
        drop_used(MINE);
    }
    spy();
}

static void gate_lever(void)
{
    hide();
    if (!lever_at(0x98)) {
        m4.held = 0;
        return;
    }
    if (m4.held)
        return;
    sound(6);
    m4.held = m4.lever = 0xFF;
    m4.gate = ~m4.gate;
}

static void bridge_lever(void)
{
    if (lever_at(0x20)) {
        if (!m4.bridge)
            sound(6);
        m4.bridge = 0xFF;
    } else
        m4.held = 0;
    bridge_and_spy();
}

static void launch_lever(void)
{
    hide();
    if (!lever_at(0xE0)) {
        m4.held = 0;
        return;
    }
    if (m4.disarmed)
        return;
    if (!m4.film)
        sound(6);
    m4.film = 0xFF;
    m4.fuse = 0x14;
}

/* --- the states -----------------------------------------------------------*/

static void state(void)
{
    u8 f;

    switch (me->state) {
    case ST_DOWN:
        frame_set(0x16);
        break;
    case ST_STUCK:
        frame_set(10);
        break;
    case ST_SHOOT:
        f = og(SHOOT_FRAMES + me->act);
        if (f == 0x9C) {
            sound(10);
            f = 0x1C;
        }
        if (f & 0x80)
            act_start(ST_WALK);
        else {
            frame_set(f);
            ++me->act;
        }
        break;
    case ST_YOYO:
        f = og(YOYO_FRAMES + (me->act >> 1));
        if (f & 0x80)
            act_start(ST_WALK);
        else {
            ++me->act;
            frame_set(f);
        }
    }
}

/* --- the mission ----------------------------------------------------------*/

static void here(void)
{
    switch (kind) {
    case 0x50: piano(); break;
    case 0x52: desk(); break;
    case 0x54: guard(); break;
    case 0x56: sensors(); break;
    case 0x58: gate_lever(); break;
    case 0x5A: bridge_lever(); break;
    case 0x5C:
    case 0x60: bridge_and_spy(); break;
    case 0x5E: launch_lever(); break;
    default: hide();
    }
}

static void entered(void)
{
    m4.shot = 0;
    m4.guard_wait = 6;
}

static void first(void)
{
    u8 n, *p = (u8 *)&m4;

    for (n = sizeof m4; n; --n)
        *p++ = 0;
    m4.glue_room = 0xFF;
    who[0].room = 2;
    who[1].room = 6;
}

static void pass(void)
{
    who_pass();
    items_choose();
    bodies_show();
    me = hot;
    tools();
    here();
    monitors_pass();
    clock_pass();
    say_pass();
}

static u8 end(void)
{
    if (m4.fuse) {
        if (m4.fuse == 2)
            sound(16);
        if (m4.fuse == 1)
            return 1;
        --m4.fuse;
    }
    if (!time_left)
        return 3;
    if (who[0].dead || who[1].dead)
        return 1;
    if (!m4.won)
        return 0;
    if (!m4.won_wait) {
        m4.won_wait = 3;
        return 0;
    }
    return --m4.won_wait ? 0 : 2;
}

const mission_t mission_4 = {
    &tables, first, entered, 0, state, here, pass, end, 18, 0xFF
};

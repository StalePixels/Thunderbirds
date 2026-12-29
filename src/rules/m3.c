/* Mission 3: the bank. Its rooms, by their kind, and its states.
 * docs/map.md has the rules. */
#include "rules.h"

#define KEY         1       /* the items */
#define STETHOSCOPE 2
#define EXPLOSIVE   4
#define SPRAY       5
#define MOUSE       6
#define PAPERS      8

#define SAFE_ROOM   0x14
#define LASER_ROOM  0x11

#define ST_WAIT     0x16    /* in a lift or a door: does nothing */
#define ST_SPRAY    0x1A
#define ST_PUSH     0x1B
#define ST_LISTEN   0x1C

#define SPRAY_FRAMES    0x88CF
#define PUSH_STEPS      0x894C
#define PUSH_FRAMES     0x8950
#define LISTEN_FRAMES   0x898C
#define FLASHES         39
#define MOUSE_ROOMS     0xCFBA
#define DRAWERS         0xD17E
#define SWITCHES_LEFT   0xC93F
#define SWITCHES_RIGHT  0xC957
#define WALL_LEFT       0xC96F
#define WALL_RIGHT      0xC976

static const tables_t tables = {
    0x8B03, 0xBE7D, 0xACD9, 0xAC91, 0xBE6B, 0x8380, 0x846C, 0x857E, 0x82BE, 0xAF81, 45, 2
};

/* --- pieces ---------------------------------------------------------------*/

/* --- the guard at the door ------------------------------------------------*/

static void guard(void)
{
    u8 picture = 0x2B;

    if (!m3.caught) {
        if (!m3.asleep) {
            if (near(me->x, 0x98, 0x0C, 0x0C)) {
                if (me == &who[0] && has(SPRAY)) {
                    if (me->state != ST_SPRAY)
                        act_start(ST_SPRAY);
                } else {
                    m3.caught = 0xFF;
                    act_start(ST_WAIT);
                }
            }
        } else
            picture = 0x2E;
    }
    hide();
    show_4(picture, 0xA0, 0x60, 0);
}

/* --- the filing cabinets: one holds a drawer, the other looks in it -------*/

static void drawer_roles(void)
{
    m3.holder = hot;
    m3.looker = hot == &who[0] ? &who[1] : &who[0];
}

static u8 at_drawer(const who_t *w)
{
    return (w->x + 6) & 0xF8;
}

static u8 drawer_held(void)
{
    u8 n, place, at = 0;

    m3.drawer_at = 0xFF;
    if (m3.holder->room != room)
        return 0xFF;
    place = at_drawer(m3.holder);
    for (n = 0; n != 9; ++n)
        if (og(DRAWERS + 2 * n) == place) {
            at = og(DRAWERS + 1 + 2 * n);
            break;
        }
    m3.drawer_at = at;
    /* The open drawer is in front of the character. */
    things[4] = things[0];
    things[5] = things[1];
    things[0].picture = things[1].picture = NOTHING;
    things[0].small = 0;
    if (at) {
        things[0].picture = 0x2D;
        things[0].x = at - 4;
        things[0].owner = 2;
    }
    if (at != m3.drawer_was) {
        m3.drawer_was = at;
        sound(10);
    }
    return n == 9 ? 0xFF : n;
}

static u8 drawer_seen(void)
{
    u8 n, place;

    if (m3.looker->room != room)
        return 0xFF;
    place = at_drawer(m3.looker);
    for (n = 0; n != 9; ++n)
        if (og(DRAWERS + 1 + 2 * n) == place && place == m3.drawer_at)
            return n;
    return 0xFF;
}

static void cabinets(void)
{
    u8 n;

    if (!m3.cabinets_ready) {
        drawer_roles();
        for (n = 0; n != 9; ++n)
            m3.cabinet[n] = 0;
        n = luck();
        do
            chance();
        while (--n);
        do
            n = chance() & 0x0F;
        while (n >= 9);
        m3.cabinet[n] = 1;
        m3.cabinets_ready = 0xFF;
    }
    hide_5();
    if (drawer_held() & 0x80) {
        drawer_roles();
        return;
    }
    n = drawer_seen();
    if ((n & 0x80) || (m3.cabinet[n] & 0x80))
        return;
    if (!m3.cabinet[n]) {
        m3.cabinet[n] = 0xFF;
        message(12);
        return;
    }
    if (hot->item[0] && hot->item[1]) {
        if (!message_on)
            message(13);
        return;
    }
    hot->item[hot->item[0] ? 1 : 0] = KEY;
    want_panel = 1;
    message(14);
    m3.cabinet[n] = 0xFF;
}

/* --- lifts, and the trolley of gold that must go in one -------------------*/

static void trolley(void)
{
    if (!m3.trolley) {
        m3.lift_room = 0x0A;
        m3.trolley_room = 0x0B;
        m3.trolley_x = 0x5F;
        m3.trolley = 1;
        m3.push_wait = m3.push_time = 0x14;
        return;
    }
    if (m3.trolley != 1 || me->room != m3.trolley_room || me != &who[1]
        || !(me->frame & TURNED) || !near(me->x, m3.trolley_x, 10, 10))
        return;
    if (!m3.heavy_said) {
        m3.heavy_said = 1;
        message(17);
    }
    if (keys() & FIRE) {
        act_start(ST_PUSH);
        m3.trolley = 2;
    }
}

static void lift_in(who_t *w)
{
    w->state = ST_WAIT;
    w->x = 0xC8;
    w->act = 0;
    w->flag = 0xFF;
}

static void lift_out(who_t *w)
{
    if (!w->flag)
        return;
    w->state = ST_WALK;
    w->act = 0;
    w->flag = 0;
    m3.lift_room = w->room;
}

static void lift_down(who_t *w)
{
    if (!w->flag || (!m3.trolley_in && w->room == 0x0B))
        return;
    m3.floor_said = 0xFF;
    me = w;
    move_to(1);
    m3.trolley_room = w->room;
}

static void lift(void)
{
    who_t *was = me;

    m3.door_x = 0xC8;
    trolley();
    hide_5();
    things[4].picture = NOTHING;
    if (room == m3.trolley_room)
        show_4(0x2C, m3.trolley_x, 0x60, 0);
    switch (m3.door) {
    case 0:
        m3.door_open = 11;
        if (!near(me->x, 0xC2, 7, 7) || !(keys() & UP))
            return;
        if (me->room != m3.lift_room) {
            if (!message_on)
                message(18);
            return;
        }
        m3.door_step = 0;
        m3.door = 3;
        lift_in(hot);
        if (near(0xC2, cold->x, 7, 7) && cold->room == m3.lift_room)
            lift_in(cold);
        return;
    case 3:
        if (++m3.door_step <= 12) {
            m3.door_open = 12 - m3.door_step;
            return;
        }
        ++m3.door;
        m3.door_step = 0;
        lift_down(&who[0]);
        lift_down(&who[1]);
        me = was;
        return;
    default:
        if (++m3.door_step != 12) {
            m3.door_open = m3.door_step;
            return;
        }
        m3.door = 0;
        lift_out(hot);
        lift_out(cold);
    }
}

/* --- the door between two floors ------------------------------------------*/

static void stairs(void)
{
    m3.door_x = 0x78;
    switch (m3.door) {
    case 0:
        m3.door_open = 11;
        if (near(0x78, me->x, 3, 3) && (keys() & UP)) {
            m3.door_step = 0;
            me->x = 0x78;
            m3.door = me->room == 4 ? 1 : 3;
            act_start(ST_WAIT);
        }
        break;
    case 1:
    case 3:
        if (++m3.door_step <= 12) {
            m3.door_open = 12 - m3.door_step;
            break;
        }
        m3.door_step = 0;
        move_to(m3.door++ == 1 ? 0 : 1);
        break;
    default:
        if (++m3.door_step != 12)
            m3.door_open = m3.door_step;
        else {
            m3.door = 0;
            act_start(ST_WALK);
        }
    }
    hide();
}

/* --- the laser: the mouse can switch it off --------------------------------*/

static void laser(void)
{
    if (m3.mouse_runs && m3.mouse_room == LASER_ROOM
        && near(m3.mouse_x, m3.laser_x, 6, 6) && near(0x60, m3.laser_y, 6, 6)) {
        m3.mouse_right = 0xFF;
        sound(8);
    }
    if (m3.mouse_x < 0x12 && !m3.laser_held && m3.mouse_room == LASER_ROOM) {
        m3.laser_held = 0xFF;
        m3.laser_off = ~m3.laser_off;
    }
    if (m3.mouse_x >= 0x40)
        m3.laser_held = 0;
    things[4].picture = NOTHING;
    if (!m3.laser_flies) {
        if (m3.laser_off) {
            hide_5();
            return;
        }
        m3.laser_x = 0xF0;
        m3.laser_y = 0x18;
        m3.laser_up = 0;
    }
    show_4(0x12 | (m3.laser_up & TURNED), m3.laser_x, m3.laser_y, 0xFF);
    m3.laser_x -= 10;
    m3.laser_y += m3.laser_up ? -10 : 10;
    m3.laser_flies = 0xFF;
    if (near(me->x, m3.laser_x, 12, 6) && near(me->y, m3.laser_y, 12, 6)) {
        me->act = 0;
        struck(0x28);
    }
    if (m3.laser_up ? m3.laser_y < 0x18 : m3.laser_y >= 0x88)
        m3.laser_up = ~m3.laser_up;
    if (m3.laser_x < 0x08)
        m3.laser_flies = 0;
    hide_5();
}

/* --- the guard who walks --------------------------------------------------*/

static u8 patrol_meets(const who_t *w)
{
    return w->room == m3.patrol_room && near(w->x, m3.patrol_x + 4, 12, 8)
        && w->y >= 0x40;
}

static void patrol(void)
{
    u8 next;

    if (!m3.patrol) {
        m3.patrol = 0xFF;
        m3.patrol_room = 0x16;
        m3.patrol_x = 0x82;
        m3.patrol_right = 0xFF;
        m3.patrol_step = 0;
    }
    if (patrol_meets(&who[0])) {
        who[0].state = ST_DOWN;
        return;
    }
    if (patrol_meets(&who[1])) {
        who[1].state = ST_DOWN;
        return;
    }
    if (m3.patrol_right) {
        m3.patrol_x += og(tables.walk + m3.patrol_step);
        if (++m3.patrol_step == 12)
            m3.patrol_step = 0;
        next = exit_of(m3.patrol_room, 3);
        if (next & 0x80) {
            if (m3.patrol_x >= 0xE0)
                m3.patrol_right = 0;
        } else if (m3.patrol_x >= 0xE6) {
            m3.patrol_room = next;
            m3.patrol_x = 0;
        }
    } else {
        if (++m3.patrol_step == 12)
            m3.patrol_step = 0;
        m3.patrol_x -= og(tables.walk + m3.patrol_step);
        next = exit_of(m3.patrol_room, 2);
        if (next & 0x80) {
            if (m3.patrol_x < 0x08)
                m3.patrol_right = 0xFF;
        } else if (m3.patrol_x < 0x04) {
            m3.patrol_room = next;
            m3.patrol_x = 0xE6;
        }
    }
    hide();
    if (room == m3.patrol_room)
        body_show(4, (m3.patrol_right & TURNED) | (0x43 + (m3.patrol_step >> 1)),
                  m3.patrol_x, 0x60);
}

/* --- the safe -------------------------------------------------------------*/

static void explode(void)
{
    u16 n;

    if (m3.fuse)
        return;
    m3.safe = 3;
    if (who[0].room != SAFE_ROOM && who[1].room != SAFE_ROOM)
        return;
    m3.blown_up = 0xFF;
    if (room != SAFE_ROOM) {
        hot->state = ST_DOWN;
        return;
    }
    /* The flash takes a random number for each cell of each of its colours. */
    want_flash = 1;
    for (n = 384 * FLASHES; n; --n)
        chance();
}

static void safe(void)
{
    switch (m3.safe) {
    case 0:
        if ((u8)(me->x - 0x6C) >= 8)
            break;
        if (uses(EXPLOSIVE)) {
            m3.safe = 1;
            m3.fuse = 0xC8;
            drop_used(EXPLOSIVE);
        } else if (me != &who[0] && uses(STETHOSCOPE)) {
            m3.safe = 2;
            drop_used(STETHOSCOPE);
            act_start(ST_LISTEN);
        }
        break;
    case 1:
        explode();
        break;
    case 3:
        if (m3.drawn) {
            m3.drawn = 0;
            if (room == SAFE_ROOM)
                m3.safe_open = 0x0D;
            reveal();
        }
        if (m3.blown_up)
            me->state = ST_DOWN;
    }
    hide();
}

/* --- the rat --------------------------------------------------------------*/

static void rat_bites(void)
{
    if (me->y < 0x50 || me->room != m3.rat_room || !near(me->x, m3.rat_x, 12, 6))
        return;
    if (!hurt(0, 10))
        struck(0x28);
}

static void rat(void)
{
    switch (m3.rat) {
    case 0:
        m3.rat_room = 0x24;
        m3.rat_x = 0x90;
        m3.rat_frame = 0;
        m3.rat = 1;
        break;
    case 1:
        if (room == m3.rat_room)
            m3.rat = 2;
        break;
    case 2:
        m3.rat_frame = (m3.rat_frame & TURNED) | ((m3.rat_frame + 1) & 3);
        m3.rat_x -= 6;
        if (m3.rat_room == 0x22) {
            if (m3.rat_x < 0x8F) {
                m3.rat_x = 0x90;
                m3.rat_frame |= TURNED;
                m3.rat = 3;
                break;
            }
        } else if (m3.rat_x < 0x04) {
            m3.rat_room = exit_of(m3.rat_room, 2);
            m3.rat_x = 0xE6;
            break;
        }
        rat_bites();
        break;
    default:
        rat_bites();
    }
    hide();
    if (room == m3.rat_room)
        show_4(m3.rat_frame + 0x0E, m3.rat_x, 0x68, 0xFF);
}

/* --- switches that move a wall --------------------------------------------*/

/* A switch for each 32 pixels. Fire turns the one at the character. */
static void switches(u8 *value, u16 table)
{
    u8 x = me->x - 0x1C + 0x0C, n;

    if (me->x >= 0x1C && x < 6 * 32 && (x & 0x1F) >= 8 && (keys() & FIRE)) {
        if (m3.switch_held)
            return;
        for (n = 0; n != 6; ++n)
            if (og(table + 2 * n) == x >> 5) {
                value[n] = ~value[n];
                m3.switch_held = 0xFF;
                sound(6);
                return;
            }
    }
    m3.switch_held = 0;
}

static u8 wall_at(const u8 *value, u16 table)
{
    u8 n;

    for (n = 0; n != 6 && value[n]; ++n)
        ;
    return og(table + n);
}

static void wall_left(void)
{
    if (room == 0x1C)
        switches(m3.switch_left, SWITCHES_LEFT);
    m3.left_wall = wall_at(m3.switch_left, WALL_LEFT);
    hide();
    if (room == 0x1F && m3.left_wall != 0xFF && (u8)(m3.left_wall + 0x10) >= me->x) {
        me->x = m3.left_wall + 0x10;
        stand();
    }
}

static void wall_right(void)
{
    if (room == 0x20)
        switches(m3.switch_right, SWITCHES_RIGHT);
    m3.right_wall = wall_at(m3.switch_right, WALL_RIGHT);
    hide();
    if (room == 0x1D && m3.right_wall != 0xFF && (u8)(m3.right_wall - 0x26) < me->x) {
        me->x = m3.right_wall - 0x26;
        stand();
    }
}

/* --- the vault with four locks --------------------------------------------*/

static const u8 lock_x[4] = { 0x3A, 0x52, 0xA0, 0xB8 };

static void vault(void)
{
    u8 n, open = 0;

    if (m3.left_wall != 0xFF && me->x >= 0xD8) {
        stand();
        me->x = 0xD8;
    }
    if (m3.right_wall != 0xFF && me->x < 0x0C) {
        stand();
        me->x = 0x0C;
    }
    for (n = 0; n != 4; ++n) {
        if (m3.lock[n])
            ++open;
        else if (near(lock_x[n], me->x, 2, 6) && uses(KEY)) {
            m3.lock[n] = 0xFF;
            drop_used(KEY);
            sound(14);
        }
    }
    if (open == 4 && (m3.drawn || !m3.vault_open)) {
        m3.vault_open = 0xFF;
        m3.drawn = 0;
        m3.safe_open = 0x0E;
        reveal();
    }
    hide();
}

/* --- the mouse, in every room ---------------------------------------------*/

static void mouse(who_t *w)
{
    u8 slot;

    me = w;
    if (me->control && uses(MOUSE) && og(MOUSE_ROOMS + me->room)) {
        drop_used(MOUSE);
        m3.mouse_room = me->room;
        m3.mouse_right = me->x >= 0x80 ? 0 : 0xFF;
        m3.mouse_x = me->x >= 0x80 ? me->x - 0x12 : me->x + 0x18;
        m3.mouse_runs = 0xFF;
    }
    if (me->room == m3.mouse_room && near(m3.mouse_x, me->x, 8, 16) && me->y >= 0x54) {
        slot = me->item[0] ? 1 : 0;
        if (!me->item[slot]) {
            m3.mouse_runs = 0;
            m3.mouse_room = 0xFF;
            me->item[slot] = MOUSE;
            want_panel = 1;
        }
    }
    if (m3.mouse_runs) {
        if (m3.mouse_right) {
            m3.mouse_x += 2;
            m3.mouse_frame |= TURNED;
            if (m3.mouse_x >= 0xE8)
                m3.mouse_right = 0;
        } else {
            m3.mouse_x -= 2;
            m3.mouse_frame &= ~TURNED;
            if (m3.mouse_x < 0x10)
                m3.mouse_right = 0xFF;
        }
    }
    if (room != m3.mouse_room)
        return;
    m3.mouse_frame = (m3.mouse_frame & TURNED) | ((m3.mouse_frame + 1) & 3);
    things[5].x = m3.mouse_x;
    things[5].y = 0x68;
    things[5].picture = m3.mouse_frame + 10;
    things[5].small = 0xFF;
    things[5].owner = 2;
}

/* --- the mission ----------------------------------------------------------*/

static void always(void)
{
    if (!room)
        return;
    if (m3.fuse)
        --m3.fuse;
    me = hot;
    if (m3.safe == 1)
        explode();
    mouse(&who[0]);
    mouse(&who[1]);
    me = hot;
}

static void here(void)
{
    switch (kind) {
    case 0x3A: guard(); break;
    case 0x3C: cabinets(); break;
    case 0x3E: lift(); break;
    case 0x40: laser(); break;
    case 0x42: patrol(); break;
    case 0x44: safe(); break;
    case 0x46: rat(); break;
    case 0x48: wall_left(); break;
    case 0x4A: wall_right(); break;
    case 0x4C: vault(); break;
    case 0x4E: stairs(); break;
    default: hide();
    }
}

static void entered(void)
{
    u8 n;

    m3.drawn = 0xFF;
    m3.safe_open = 0;
    for (n = 0; n != 2; ++n)
        if (who[n].state == 0x19)
            who[n].state = ST_WALK;
    if (kind == 0x3E && m3.floor_said) {
        m3.floor_said = 0;
        if (!message_on) {
            m3.floor = room - 10;
            message(16);
        }
    }
}

static void state(void)
{
    u8 f;

    switch (me->state) {
    case ST_DOWN:
        me->frame = (me->frame & TURNED) | (u8)(0x16 + me->base);
        break;
    case 0x12:
        frame_set(10);
        break;
    case ST_SPRAY:
        if (!me->act) {
            m3.stood_at = me->x;
            me->x += 8;
        }
        f = og(SPRAY_FRAMES + me->act);
        if (!(f & 0x80)) {
            me->frame = f | TURNED;
            ++me->act;
            sound(0);
        } else {
            act_start(ST_WALK);
            m3.asleep = 0xFF;
            me->x = m3.stood_at;
        }
        break;
    case ST_PUSH:
        if (--m3.push_wait && !(m3.push_wait & 0x80))
            break;
        if (--m3.push_time < 1)
            m3.push_time = 1;
        m3.push_wait = m3.push_time;
        if (++me->act >= 4)
            me->act = 0;
        me->frame = (me->frame & TURNED) | og(PUSH_FRAMES + me->act);
        me->x += og(PUSH_STEPS + me->act);
        m3.trolley_x = me->x + 0x1A;
        if (m3.trolley_x >= 0xC8) {
            m3.trolley_x = 0xC8;
            me->state = ST_WALK;
            m3.trolley_in = 0xFF;
        }
        break;
    case ST_LISTEN:
        f = og(LISTEN_FRAMES + (me->act >> 2));
        if (f & 0x80) {
            act_start(ST_WALK);
            m3.safe = 3;
        } else {
            me->frame = f;
            ++me->act;
        }
    }
}

static u8 end(void)
{
    if (m3.caught)
        return 4;
    if (!time_left)
        return 3;
    if (who[0].dead || who[1].dead)
        return 1;
    if (who[0].item[0] != PAPERS && who[0].item[1] != PAPERS
        && who[1].item[0] != PAPERS && who[1].item[1] != PAPERS)
        return 0;
    if (!m3.won_wait) {
        m3.won_wait = 3;
        return 0;
    }
    return --m3.won_wait ? 0 : 2;
}

static void first(void)
{
    u8 n, *p = (u8 *)&m3;

    for (n = sizeof m3; n; --n)
        *p++ = 0;
    for (n = 0; n != 6; ++n) {
        m3.switch_left[n] = og(SWITCHES_LEFT + 1 + 2 * n);
        m3.switch_right[n] = og(SWITCHES_RIGHT + 1 + 2 * n);
    }
}

static void pass(void)
{
    who_pass();
    items_choose();
    bodies_show();
    here();
    always();
    say_pass();
    monitors_pass();
    clock_pass();
}

const mission_t mission_3 = {
    &tables, first, entered, 0, state, here, pass, end, 19, 0xFF
};

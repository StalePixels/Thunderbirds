/* The rules of the four missions. They change the state and never the screen.
 * They also compile on a computer, with -DHOST, for the tests.
 *
 * docs/map.md describes the rules and the tables of the original. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;

/* A byte of the mission's program, at its address in the original. */
u8 og(u16 address);

/* --- where a mission has its tables ---------------------------------------*/

typedef struct {
    u16 exits;          /* 4 bytes for each room: up, down, left, right */
    u16 kinds;          /* 1 byte for each room, and 0xFF at the end */
    u16 ladder_index;   /* 1 byte for each room */
    u16 ladders;
    u16 items;          /* the list of items at the start, to 0xFF */
    u16 walk;           /* how far a step goes, by frame */
    u16 climb;          /* the same for a ladder. The frames are 4 bytes before */
    u16 look;           /* the frames of state 15 */
    u16 pick;           /* the frames of state 16 */
    u16 wheel;          /* 36 places of the wheel of items, x and y */
    u8 clock;           /* its start value */
    u8 sound_pick;
} tables_t;

/* --- the characters -------------------------------------------------------*/

#define RIGHT   0x01    /* the keys */
#define LEFT    0x02
#define DOWN    0x04
#define UP      0x08
#define FIRE    0x10

#define TURNED  0x80    /* a frame that is turned left to right */

#define ST_DOWN     0   /* the states that all missions have */
#define ST_WALK     1
#define ST_LADDER   3
#define ST_LOOK     15
#define ST_PICK     16

typedef struct {
    u8 control;         /* 0xFF: the player moves this one */
    u8 dead;            /* 0xFF */
    u8 state;
    u8 frame;
    u8 x, y;
    u8 old_x, old_y;    /* before the step */
    u8 turned;          /* 0xFF: went right in the last step */
    u8 step;            /* of the walk or the ladder */
    u8 room;
    u8 act;             /* the step of an action */
    u8 climbing;
    u8 chosen;          /* which of the two items */
    u8 base;            /* the first frame of this character */
    u8 item[2];
    u8 health;
    u8 depth;           /* of the water */
    u8 flag;            /* the mission's own */
    u8 lit;             /* sees in the dark */
    u16 height;         /* of the room, for the water */
} who_t;

extern who_t who[2];            /* [0] is the one that the player starts with */
extern who_t *hot, *cold;       /* in control, and the other one */
extern who_t *me;               /* the one that a rule works on */

/* --- the world ------------------------------------------------------------*/

#define OBJECTS 12      /* the most that a mission has: mission 1 */

typedef struct {
    u8 col, top, bottom, flags;
} ladder_t;

extern const tables_t *tab;
extern u8 passes;               /* counts passes */
extern u8 room;                 /* the room in the picture */
extern u8 kind;                 /* its kind */
extern u8 kinds[70];            /* the kind of each room */
extern u8 keys_now;             /* the raw keys of this pass, RIGHT to FIRE */
extern u8 key_change, key_first, key_second, key_say;
extern u8 objects[2 * OBJECTS + 1];     /* what lies in the rooms */
extern u8 objects_here;
extern u8 time_hand, time_turns, time_left, time_shown, time_roll;
extern uint32_t seed;

/* The two faces in the panel. */
#define MON_OFF     0       /* black */
#define MON_COMES   3       /* the face rolls in: step 1 to 23 */
#define MON_STATIC  4       /* the face behind static: health below 50 */
#define MON_CLOSES  6       /* a white bar gets shorter: step 1 to 11 */
#define MON_FACE    15

typedef struct {
    u8 state, step;
} monitor_t;

extern monitor_t monitors[2];
extern ladder_t ladders[4];

/* What the picture and the sound must do after the pass. The one that shows
 * them clears them. */
extern u8 want_room;            /* draw the room */
extern u8 want_panel;           /* the items of the panel */
extern u8 want_objects;         /* what lies in the room */
extern u8 want_sound;           /* a sound effect + 1 */
extern u8 rumble;               /* where effect 22 starts, 0 to 3 */
extern u8 want_message;         /* a message + 1 */
extern u8 want_quiet;           /* the message line stops first */
extern u8 say_state;            /* how far "you are carrying" is */
extern u8 message_on;           /* the line has text to come */
extern u8 message_rest;         /* how long ago it ended, to 0xA0 */

u8 chance(void);
u8 keys(void);
void message(u8 n);
void sound(u8 n);
u8 near(u8 a, u8 b, u8 c, u8 d);
u8 hurt(u8 high, u8 low);
u8 has(u8 item);
u8 holds(u8 item);
u8 uses(u8 item);
void drop_used(u8 item);
void stand(void);
void frame_set(u8 f);
u8 exit_of(u8 r, u8 way);
u8 go(u8 way);
void room_enter(void);
void hide(void);
void hide_5(void);
void show_4(u8 picture, u8 x, u8 y, u8 small);
void struck(u8 frame);
void act_start(u8 state);
void move_to(u8 way);
void items_choose(void);
void bodies_show(void);
void monitors_pass(void);
void who_first(void);
void who_pass(void);
void clock_pass(void);
void say_pass(void);
void st_down(void);

/* --- a mission ------------------------------------------------------------*/

typedef void (*rule_t)(void);

typedef struct {
    const tables_t *tables;
    rule_t first;               /* at the start */
    rule_t entered;             /* before a room is drawn */
    rule_t drawn;               /* after a room is drawn and its rules ran once */
    rule_t state;               /* the states that only this mission has */
    rule_t here;                /* the rules of the room */
    rule_t pass;                /* the steps of a pass, in the original's order */
    u8 (*end)(void);            /* 0 goes on, 1 lost, 2 won, 3 the time is over */
    u8 say_first;               /* the message "you are carrying" */
    u8 no_noise;                /* a room with no noise behind it, or 0xFF */
} mission_t;

extern const mission_t *mission;
extern u8 rules_number;        /* of the mission, 1 to 4 */

void rules_first(const mission_t *m, u8 number);
u8 rules_pass(void);

extern const mission_t mission_1, mission_2, mission_3, mission_4;

void objects_count(void);
void reveal(void);
extern u8 no_rules;             /* draw a room without its rules */
u8 luck(void);                  /* a number that no rule gives: 1 to 255 */
extern u8 want_flash;           /* the explosion */

/* What mission 1 keeps between passes. */
typedef struct {
    u16 water;                  /* how far down it is */
    u8 pumped, depth;           /* the pump runs. The depth in the picture */
    u8 lit_shown;               /* the room is shown with its colours */
    u8 lift, lift_y, lift_room, lift_wait, jammed_said;
    u8 cart, cart_x, cart_y, cart_room, cart_wait, cart_time, cart_loose, cart_there, stiff_said;
    u8 ride_to;
    u8 rescue, claw_x, claw_y, claw_calls, claw_turn, claw_up, rope;
    u8 saved, won;
    u8 rocks, rocks_said;
    u8 pump_said;
    u8 stone_room, stone, stone_time, stone_x, stone_y;
    u8 floor_step;
    u8 hole_room, ladder_laid, ladder_uses, ladder_on;
    u8 drill, drill_free, drill_step, melt;
} m1_t;

extern m1_t m1;

/* What mission 2 keeps between passes. */
typedef struct {
    u8 door[47], level[47];     /* door n is between rooms n - 1 and n */
    u8 depth, depth_heard, new_room;
    u8 moves_low, moves_high;   /* the water of a section moves */
    u8 valve_low[5], valve_high[6];
    u8 wheel_wait, door_side, door_room, door_step, pressure, room_was, hatch;
    u8 shark, shark_x, shark_y, shark_right, shark_time, shark_picture;
    u8 sailor, sailor_room, sailor_x, sailor_frame, sailor_step, sailor_gone, take_said;
    u8 radiation_said, key_time[2], launched, reactor_off, dry_said, won;
    u8 fired[2];
    u8 fish, fish_x, fish_y, fish_right, fish_time;
    u8 swim, swum;
} m2_t;

extern m2_t m2;

/* What mission 4 keeps between passes. */
typedef struct {
    u8 fuse, won_wait;          /* the film burns: 20 passes to go */
    u8 disarmed, won;
    u8 shot, shot_wait, gun_done;
    u8 glue, glue_room, glue_x;
    who_t *glued;
    u8 guard, guard_ready, guard_room, guard_x, guard_right, guard_step, guard_frame, guard_wait;
    u8 spy, spy_ready, spy_room, spy_x, spy_y, spy_way, spy_step, spy_frame;
    u8 crate, crate_time, crate_picture, crate_x, crate_y, crate_room;
    u8 rides[2], ride_x[2];
    u8 desk, drawer[2], desk_time, desk_step;
    who_t *shocked;
    u8 laser, laser_on, sensor[3];
    u8 lever, gate, held, bridge, film;
} m4_t;

extern m4_t m4;

/* What mission 3 keeps between passes. */
typedef struct {
    u8 drawn;                   /* the room is new in the picture */
    u8 caught, asleep, stood_at;
    who_t *holder, *looker;
    u8 cabinets_ready, cabinet[9], drawer_at, drawer_was;
    u8 trolley, trolley_room, trolley_x, trolley_in, push_wait, push_time, heavy_said;
    u8 lift_room, floor, floor_said, door, door_step, door_open, door_x;
    u8 laser_x, laser_y, laser_flies, laser_up, laser_off, laser_held;
    u8 patrol, patrol_room, patrol_x, patrol_right, patrol_step;
    u8 safe, fuse, blown_up, safe_open;
    u8 rat, rat_room, rat_x, rat_frame;
    u8 switch_left[6], switch_right[6], switch_held, left_wall, right_wall;
    u8 lock[4], vault_open, won_wait;
    u8 mouse_room, mouse_x, mouse_right, mouse_runs, mouse_frame;
} m3_t;

extern m3_t m3;

/* --- things that the missions show ----------------------------------------*/

/* Up to 6 sprites of 24 x 24 or 16 x 16. The first two pairs are the
 * characters: a head and a body each. */
typedef struct {
    u8 x, y;                    /* y from the top of the play area + 0 */
    u8 picture;                 /* 0x7F: none. TURNED as in a frame */
    u8 small;                   /* 16 x 16 */
    u8 owner;                   /* whose colours: 0 or 1 a character, 2 others */
} thing_t;

#define NOTHING 0x7F

extern thing_t things[6];

void body_show(u8 at, u8 frame, u8 x, u8 y);

#endif

/* The state of the rules. In main memory, because the view reads it too. */
#include "rules.h"

who_t who[2];
who_t *hot, *cold, *me;
const tables_t *tab;
const mission_t *mission;
u8 rules_number;

u8 passes, room, kind, keys_now, kinds[70];
u8 key_change, key_first, key_second, key_say;
u8 objects[2 * OBJECTS + 1], objects_here;
u8 time_hand, time_turns, time_left, time_shown, time_roll;
uint32_t seed;
ladder_t ladders[4];
thing_t things[6];
monitor_t monitors[2];

u8 rumble;
u8 want_room, want_panel, want_objects, want_sound, want_message, want_quiet;
u8 message_on, message_rest;

u8 say_state;
u8 no_rules, want_flash;
m1_t m1;
m2_t m2;
m3_t m3;
m4_t m4;

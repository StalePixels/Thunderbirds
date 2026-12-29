/* What the banks share: the pages of the RAM, the time, the keys and the calls
 * between the parts. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "rules/rules.h"

/* --- pages ------------------------------------------------------------------
 *
 * src/spooge.h has the pages of the start-up, gfx/pictures.json those of the
 * original and of the pictures.
 *
 * 18 to 23    Layer 2, what the player sees
 * 32, 33      code bank rules (banks.mk)
 * 34, 35      code bank view (banks.mk)
 * 36, 37      code bank late (banks.mk)
 * 43          code page beep (banks.mk)
 * 48 to 52    the mission's program from 0x6000, 53 its screen, 54 the music
 * 56 to 72    the pictures of the mission
 * 73 to 76    the room, 104 lines, with nothing that moves in it
 * 77, 78      the sound effects as samples
 * 79 to 85    the bodies as sprite patterns, 86 and 87 heads and items
 *
 * While the game runs, the CPU sees a page of pictures at 0x0000, a page of the
 * drawing at 0x2000 and a page of the mission at 0x4000. A read from the card
 * needs the ROM and page 10 there: card_begin and card_end. */
#define BANK_RULES      16
#define BANK_VIEW       17
#define BANK_LATE       18      /* the rules of missions 3 and 4 */
#define PAGE_MISSION    48
#define PAGE_SCREEN     67
#define PAGE_ROOM       73
#define PAGE_MUSIC      54
#define PAGE_BEEP       43      /* code page beep (banks.mk), for the interrupt */
#define PAGE_L2         18

#define PAGE_BODIES     79
#define PAGE_SMALL      86
#define PAGE_MORE       76      /* the rest of the room's last page: */
#define AT_FONT         0x1000  /* the ROM's letters, 768 bytes */
#define AT_COLOURS      0x1400  /* the room's 128 colours, 2 bytes each */

void card_begin(void);
void card_end(void);

/* --- time -------------------------------------------------------------------
 *
 * It goes in parts of 1/300 s, so a frame is a whole number of them at 50 Hz
 * and at 60 Hz. */
#define STEP    6           /* 1/50 s, an interrupt of the original */
#define PASS    (3 * STEP)

extern volatile uint8_t ticks;      /* parts of 1/300 s */
extern volatile uint8_t frames;
extern uint8_t tune_ready;          /* the music file is in its page */

void frame_50(void);
void frame_60(void);
void frame_wait(void);

/* --- keys -------------------------------------------------------------------*/

#define CONTROL_KEYS        0
#define CONTROL_INTERFACE2  1
#define CONTROL_KEMPSTON    2

extern uint8_t control;
extern uint8_t key_pause, key_again, key_leave;

void keys_read(void);           /* for the rules, and the three above */
uint8_t row(uint8_t n);         /* a half row: 1 is a key that is down */
uint8_t any_key(void);
uint8_t letter_down(void);      /* 'A' to 'Z', '0' to '9', 13, 32, 8 to delete, 0 */

/* --- the message line -------------------------------------------------------*/

/* It is in the view. These are for main.c: line_number, then sp_far16. */
extern uint8_t line_number;

/* --- the mission that runs --------------------------------------------------*/

extern uint8_t mission_number;      /* 1 to 4 */
extern uint8_t room_number;         /* what room_show draws */

/* A picture of a group: its page and offset. */
typedef struct {
    uint8_t page;
    uint16_t off;
} place_t;

#endif

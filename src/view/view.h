/* What the player sees. Bank view: call these with sp_far16. */
#ifndef VIEW_H
#define VIEW_H

#include "game/game.h"
#include "paint/paint.h"

void *view_start(void);         /* once */
void *view_mission(void);       /* after the pictures of a mission are loaded */
void *view_dark(void);          /* no picture */
void *view_screen(void);        /* the whole mission screen */
void *view_panel(void);         /* the panel, for a new game */
void *view_pass(void);          /* what a pass changed, then its time */
void *view_wait(void);          /* one frame with the message line and the panel */
void *view_leave(void);         /* the end of a mission: no sprites, no split */

/* pages.c */
void *page_controls(void);      /* returns 1 to leave for the title */
void *page_password(void);      /* 0 wrong, 1 right, 2 to the title */
void *page_wheel(void);         /* both characters take two items */
void *page_title_keep(void);    /* once, with the title in Layer 2 */
void *page_title(void);         /* returns the mission */

void *line_empty(void);         /* the message line without a text */
void *line_tell(void);          /* message line_number */

/* --- in the bank ------------------------------------------------------------*/

/* Line y of Layer 2 at 0x2000, 256 pixels. */
uint8_t *screen_line(uint8_t y);
/* The room's rectangle from the clean picture to the screen. */
void room_show(uint8_t x, uint8_t y, uint16_t w, uint8_t h);
void room_draw(void);
void sprites_off(void);
void sprites_frame(uint8_t part);
void sprites_pass(void);
void sprites_start(void);
void patterns_make(void);       /* for mission_number */
extern const uint8_t head_count[4];
void text_at(uint8_t x, uint8_t y, const char *s, uint8_t ink, uint8_t paper);
void letter_at(uint8_t x, uint8_t y, uint8_t c, uint8_t ink, uint8_t paper);
void orig_text(uint16_t from);
/* The original's bits at (x, y) of the room, w bytes wide. Bits that are 0 stay as
 * they are, or take the colour `paper`. */
#define KEEP    0xFF
void bits_draw(uint8_t x, uint8_t y, uint8_t w, uint8_t rows, uint16_t from, uint8_t ink, uint8_t paper);
/* The same, in columns of 8 pixels. */
void columns_draw(uint8_t x, uint8_t y, uint8_t cols, uint8_t rows, uint16_t from, uint8_t ink, uint8_t paper);
void panel_pass(void);
void items_fresh(void);         /* the items again, at the next want_panel */
void panel_fresh(void);         /* all of it again */
extern uint8_t line_bits[8][19], line_moved;
const uint8_t *letter(uint8_t c);       /* its 8 bytes, at 0x0000 */
void line_step(void);
void line_clear(void);
void line_say(uint8_t n);
void line_show(void);
void dress_room(void);          /* what a mission draws in its room */
void dress_pass(void);
void box(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t c);

/* The picture of a number, at 0x0000. An item has a number from 1. */
const uint8_t *body_at(uint8_t n);
const uint8_t *head_at(uint8_t n);
const uint8_t *item_at(uint8_t n);

#define ROOM_TOP    88

/* The colours that the program draws with, in the palette of the panel. */
#define D_WHITE     240
#define D_GREY      241
#define D_GREEN     242
#define D_GREEN_LOW 243
#define D_YELLOW    244
#define D_ORANGE    245
#define D_RED       246
#define D_RED_LOW   247
#define D_BLUE      248
#define D_BLUE_LOW  249
#define D_BLUE_DARK 250
#define D_DARK      251
#define D_ROSE      252
#define D_BLACK     253

#endif

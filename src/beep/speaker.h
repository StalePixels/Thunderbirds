/* The sound effects: the copper writes a sample to the DAC on every second line,
 * and the same list has the two palettes of Layer 2. */
#ifndef SPEAKER_H
#define SPEAKER_H

#include <stdint.h>

#define SAMPLES     156         /* in a frame of 312 lines */

/* Code page PAGE_BEEP: call these with sp_far8. */
void *sound_start(void);            /* once: the copper's list */
void *sound_frame(void);            /* the interrupt */

/* In main memory. */
extern volatile uint8_t speaker_wants;  /* an effect + 1: the next interrupt starts it */
extern uint8_t tune_due;                /* a step of the tune in this interrupt */

#define PALETTE_LINE    87              /* the last line with the panel's palette */

#endif

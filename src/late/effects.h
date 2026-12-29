/* The sound effects, as samples that the copper plays. */
#ifndef EFFECTS_H
#define EFFECTS_H

#include <stdint.h>

#define PAGE_EFFECTS    77      /* and 78 */
#define EFFECTS         13

/* Where an effect is in its pages, and how long. In main memory. */
extern uint16_t effect_at[EFFECTS + 1];

void *effects_make(void);       /* bank late: for mission_number, with the ROM at 0 */

#endif

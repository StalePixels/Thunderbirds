/* The original's tune, 50 times a second. */
#ifndef TUNE_H
#define TUNE_H

#include <stdint.h>

/* A byte of the original's music file, which is at 0xC000 there. */
uint8_t tune_byte(uint16_t a);
void ay(uint8_t reg, uint8_t value);

extern uint8_t tune_on;         /* CAPS SHIFT and M. In main memory */

void tune_start(void);
void tune_step(void);

#endif

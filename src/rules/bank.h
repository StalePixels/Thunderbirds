/* The rules' own calls. They and the shared rules are in main memory, and call
 * the mission in its bank: sp_far16 with BANK_RULES for missions 1 and 2, with
 * BANK_LATE for 3 and 4. */
#ifndef BANK_H
#define BANK_H

void *begin_early(void);        /* mission 1 or 2 from its start, with the items chosen */
void *begin_late(void);         /* mission 3 or 4 */
void *pass(void);               /* 0 goes on, 1 lost, 2 won, 3 no time, 4 the mission's own end */

#endif

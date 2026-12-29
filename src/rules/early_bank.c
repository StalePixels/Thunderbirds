#include "game/game.h"
#include "rules/bank.h"

void *begin_early(void)
{
    rules_first(mission_number == 1 ? &mission_1 : &mission_2, mission_number);
    return 0;
}

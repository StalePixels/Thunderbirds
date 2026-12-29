#include "game/game.h"
#include "rules/bank.h"

void *begin_late(void)
{
    rules_first(mission_number == 3 ? &mission_3 : &mission_4, mission_number);
    return 0;
}

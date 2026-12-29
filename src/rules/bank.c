#include "game/game.h"
#include "rules/bank.h"

void *pass(void)
{
    return (void *)(uint16_t)rules_pass();
}

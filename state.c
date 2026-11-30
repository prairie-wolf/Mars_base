#include "sim.h"

void update_state(BaseState *base, env environment)
{
    int oxygen_cost = 2;
    if (environment.lab_close) {oxygen_cost = 1;}
    if (base->OXYGEN > oxygen_cost)
        base->OXYGEN -= oxygen_cost;
    else
        base->OXYGEN = 0;

    if (base->WATER <= 0)
        base->WATER = 0;
    else if (!environment.lab_close)
        base->WATER--;

    if (base->POWER < 0)
        base->POWER = 0;
    if (base->HULL < 0)
        base->HULL = 0;
    else if (base->HULL > 100)
        base->HULL = 100;
    base->TIME++;
}

void game_judge(BaseState *base)
{
    base->RESULT = base->OXYGEN > 0 && base->HULL > 0 && base->TEMPERATURE >= 0;
}

int cal_score(BaseState *base)
{
    int score = base->TIME + 10 * base->REPAIRED - 5 * base->FAILED_ACTION
              + base->POWER / 10 + base->OXYGEN / 10 + base->WATER / 10 + base->HULL / 10;
    if (score < 0) {return 0;}
    return score;
}

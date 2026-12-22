#include "combat.h"

int combat_apply_damage(int *hp, int *shield, int amount, int piercing)
{
    int to_health = amount;

    if (amount < 0)
    {
        return 0;
    }

    if (!piercing && *shield > 0)
    {
        int absorbed = (*shield < amount) ? *shield : amount;
        *shield -= absorbed;
        to_health -= absorbed;
    }

    if (to_health > *hp)
    {
        to_health = *hp;
    }

    *hp -= to_health;
    return to_health;
}

#include "enemy_ai.h"

void enemy_brain_init(EnemyBrain *brain)
{
    brain->next = INTENT_SPECIAL;
}

Intent enemy_brain_next(EnemyBrain *brain)
{
    Intent current = brain->next;

    switch (current)
    {
        case INTENT_SPECIAL:
            brain->next = INTENT_ATTACK;
            break;
        case INTENT_ATTACK:
            brain->next = INTENT_DEFEND;
            break;
        case INTENT_DEFEND:
        default:
            brain->next = INTENT_SPECIAL;
            break;
    }

    return current;
}

const char *intent_name(Intent intent)
{
    switch (intent)
    {
        case INTENT_ATTACK:
            return "attack";
        case INTENT_DEFEND:
            return "defend";
        case INTENT_SPECIAL:
            return "special";
        default:
            return "unknown";
    }
}

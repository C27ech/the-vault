#ifndef ENEMY_AI_H
#define ENEMY_AI_H

/* What the enemy is about to do. The player can see this before acting. */
typedef enum
{
    INTENT_ATTACK = 0, /* heavy hit */
    INTENT_DEFEND,     /* gains shield */
    INTENT_SPECIAL     /* winds up and grows stronger */
} Intent;

typedef struct
{
    Intent next;
} EnemyBrain;

void enemy_brain_init(EnemyBrain *brain);

/* Returns the intent for this turn and advances the cycle:
 * SPECIAL -> ATTACK -> DEFEND -> SPECIAL ... */
Intent enemy_brain_next(EnemyBrain *brain);

const char *intent_name(Intent intent);

#endif

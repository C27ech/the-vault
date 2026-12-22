#ifndef ENEMIES_H
#define ENEMIES_H

#include <stddef.h>

#include "rng.h"
#include "status.h"

/* 4 weak + 10 single normal + 1 double entry (2 monsters) + 4 elites + 1 boss */
#define ENEMY_COUNT 21
#define ENCOUNTER_MAX 4

typedef enum
{
    TIER_WEAK = 0,
    TIER_NORMAL,
    TIER_ELITE,
    TIER_BOSS
} EnemyTier;

/* Everything a monster can do besides a plain attack. */
typedef enum
{
    EA_NONE = 0,
    EA_ATK_GROWTH,     /* +ability_value attack every turn it acts */
    EA_LOCK,           /* attacks lock ability_value of the player's skills */
    EA_REGEN,          /* heals ability_value at the start of its turn */
    EA_ARMOR,          /* takes ability_value less damage per hit */
    EA_RIPOSTE,        /* returns ability_value damage when hit */
    EA_DOUBLE_STRIKE,  /* its attacks hit twice */
    EA_VULN_AURA,      /* applies ability_value vulnerable to the player each turn */
    EA_ATTACK_DEBUFF,  /* its attacks also apply its themed debuff */
    EA_SPLIT,          /* splits into two bodies when it hits half health */
    EA_PURIFY,         /* removes ability_value debuff stacks from itself each turn */
    EA_FORTIFY,        /* +ability_value max HP and +ability_value2 attack, once */
    EA_PHASE,          /* becomes intangible until its next action */
    EA_RANDOM_BUFF,    /* boss: gains a random buff from random_buff_pool */
    EA_DEF_SCALE,      /* +ability_value attack every time it defends */
    EA_ALLY_SHIELD     /* gives ability_value shield to the other enemies, ability_value2 to itself */
} EnemyAbility;

typedef enum
{
    EB_ATK = 0,   /* +2 attack */
    EB_ARMOR,     /* +2 armor */
    EB_REGEN,     /* +2 regen */
    EB_RIPOSTE,   /* +3 riposte */
    EB_WHISPER    /* +20% chance to attach a debuff on attack/defend */
} EnemyBuff;

typedef enum
{
    ATTACK_FLAT = 0,
    ATTACK_RANGE
} AttackKind;

typedef struct
{
    AttackKind kind;
    int low;
    int high;
    int high_chance; /* percent for the high roll, only for ATTACK_RANGE */
} EnemyAttack;

typedef struct
{
    int ability;
    int debuff;
    int attack;
    int defend;
} IntentWeights;

typedef struct
{
    int id;
    const char *name;
    EnemyTier tier;

    int hp;
    int defend_shield;

    EnemyAbility ability;
    int ability_value;
    int ability_value2;

    EnemyAttack attack;
    int attach_debuff_chance;  /* percent: attack/defend also apply the debuff */
    PlayerDebuff debuff;       /* the themed debuff this monster applies */
    int debuff_stacks;

    int split_count;           /* how many times it can split at half health */

    int phase_count;           /* 1 for normal monsters, 3 for the boss */
    int phase_hp_pct[3];       /* thresholds in percent, e.g. {66, 33, 0} */

    /* [phase][ability active][player is carrying the monster's debuff] */
    IntentWeights weights[3][2][2];

    EnemyBuff random_buff_pool[5];
    int random_buff_count;
    PlayerDebuff random_debuff_pool[10];
    int random_debuff_count;
} Enemy;

/* One draw from a tier pool: a single monster or a designed pair. */
typedef struct
{
    int ids[ENCOUNTER_MAX];
    int count;
} Encounter;

const Enemy *enemy_get(int id);
int enemy_count(void);

/* Picks a random enemy of the tier (ignores encounter structure). */
int enemy_random_of_tier(Rng *rng, EnemyTier tier);

/* Encounter pools, each entry equally likely within its tier. */
int encounter_count(EnemyTier tier);
const Encounter *encounter_at(EnemyTier tier, int index);
const Encounter *encounter_random(Rng *rng, EnemyTier tier);

/* Bag helper: picks an unseen index, resetting only when all are seen.
 * The caller owns the bag (one byte per entry). */
int enemy_bag_pick(unsigned char bag[], int count, Rng *rng);

#endif

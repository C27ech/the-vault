#ifndef SKILLS_H
#define SKILLS_H

#include "status.h"

#define SKILL_SLOTS 6
#define SKILL_MAX_EFFECTS 4

typedef enum
{
    SKILL_KIND_ATTACK = 0,
    SKILL_KIND_DEFENSE,
    SKILL_KIND_ABILITY
} SkillKind;

typedef enum
{
    /* starting loadout */
    SKILL_STRIKE = 0,
    SKILL_GUARD,
    SKILL_RISING,
    SKILL_COUNTER,
    SKILL_PIERCE,
    SKILL_NULLIFY,

    /* vulnerable set */
    SKILL_OPENING_CUT,
    SKILL_EXPLOIT,
    SKILL_FINISHER,
    SKILL_BRACED_GUARD,
    SKILL_WOUND_STANCE,
    SKILL_SIPHON,
    SKILL_EXPOSE,

    /* mark set */
    SKILL_MARK_TARGET,
    SKILL_LOADED_STRIKE,
    SKILL_DETONATE,
    SKILL_COLD_READ,
    SKILL_SEIZE_OPENING,
    SKILL_MARK_WARD,

    /* group set */
    SKILL_WHIRLWIND,
    SKILL_CONTAGION,
    SKILL_CHAIN_MARK,
    SKILL_CRUSHING_SWEEP,
    SKILL_DREAD_ROAR,

    /* bulwark set */
    SKILL_SHIELD_BASH,
    SKILL_THORNS_STANCE,
    SKILL_BULWARK,
    SKILL_CRUSHING_WEIGHT,

    /* enfeeble set */
    SKILL_WEAKENING_BLOW,
    SKILL_DISARM,
    SKILL_MISDIRECT,

    /* mark support */
    SKILL_BRAND,
    SKILL_SEAL,

    /* tempo set */
    SKILL_OVERCHARGE,
    SKILL_ECHO,
    SKILL_MOMENTUM,

    /* event only */
    SKILL_BLOOD_BLADE,
    SKILL_BLOOD_WARD,

    SKILL_COUNT
} SkillId;

/* What one line of a skill does. The battle code walks the list in order, so a
 * skill is data instead of a branch in the resolver. */
typedef enum
{
    SE_DAMAGE = 0,          /* value damage; value2 when the condition holds */
    SE_AOE_DAMAGE,          /* value to every enemy, +value2 where condition holds */
    SE_RISING,              /* value + rising_bonus, then rising_bonus += value */
    SE_DAMAGE_PER_STACK,    /* value per stack of `debuff` */
    SE_CONSUME_STACKS,      /* value per stack of `debuff`, then consume them */
    SE_DAMAGE_FROM_SHIELD,  /* damage = current shield, shield drops to 0 */
    SE_BLOOD_DAMAGE,        /* damage = missing health */
    SE_REPEAT_LAST,         /* repeat the last skill's damage and shield */

    SE_SHIELD,              /* value shield */
    SE_SHIELD_FROM_DAMAGE,  /* shield = health this skill removed */
    SE_BLOOD_SHIELD,        /* shield = missing health */

    SE_APPLY_DEBUFF,        /* `debuff` +value stacks (value2 when condition holds) */
    SE_COST_DEBUFF,         /* refuse unless the target carries value stacks */
    SE_SPEND_DEBUFF,        /* spend value stacks when available */
    SE_MARK_IF_DEBUFFED,    /* value marks when the target has another debuff */

    SE_ARM_DOUBLE,          /* spend a mark to double the next use, or cash it in */
    SE_ARM_OVERCHARGE,      /* next skill is doubled */
    SE_ARM_COUNTER,         /* +10 on the next attack if the enemy intends to attack */
    SE_PIERCE,              /* the skill's damage ignores shield */
    SE_GUESS_INTENT,        /* arm a guess of the target's next intent */
    SE_GUARD_HALVE,         /* halve incoming damage this turn if the target is vulnerable */
    SE_NULLIFY,             /* the target loses its next action */
    SE_PASSIVE_VULN,        /* each turn while active: +1 vulnerable */
    SE_BLOCK_NEXT_HIT,      /* the next hit the player takes does nothing */
    SE_THORNS,              /* value damage back per hit taken this turn */
    SE_SHIELD_PERSIST,      /* the current shield survives the next action */
    SE_FORCE_DEFEND,        /* the target's next action becomes defend */
    SE_SEAL_ABILITY,        /* the target cannot use its ability for 2 turns */
    SE_NEXT_SKILL_BONUS,    /* value extra damage on the next skill */
    SE_COUNT
} SkillEffectKind;

typedef enum
{
    COND_NONE = 0,
    COND_TARGET_VULNERABLE,
    COND_TARGET_MARKED,
    COND_TARGET_ATTACKING,
    COND_PLAYER_SHIELD_10
} SkillCondition;

typedef enum
{
    TARGET_CURRENT = 0,
    TARGET_ALL
} SkillTarget;

typedef struct
{
    SkillEffectKind kind;
    SkillCondition condition;
    EnemyDebuff debuff;
    int value;
    int value2;
    SkillTarget target;
    int per_enemy_condition; /* TARGET_ALL: check the condition on each enemy */
} SkillEffect;

typedef struct
{
    const char *name;
    SkillKind kind;
    int once_per_battle;
    int event_only;
    SkillEffect effects[SKILL_MAX_EFFECTS];
    int effect_count;
} SkillDef;

const SkillDef *skill_def(SkillId id);
const char *skill_kind_name(SkillKind kind);

/* Fills a loadout with the six starting skills. */
void loadout_defaults(SkillId loadout[SKILL_SLOTS]);

int loadout_contains(const SkillId loadout[], int count, SkillId id);

/* Collects every skill that is not already carried. Returns how many. */
int skill_pool_excluding(const SkillId loadout[], int count, SkillId out[], int max);

#endif

#ifndef STATUS_H
#define STATUS_H

/* Debuffs are stored as plain stack counters. One set per side: the player
 * carries the debuffs monsters apply, enemies carry the debuffs the player's
 * skills apply. Rules that need behaviour (decay, "counts as a debuff") live
 * here; the battle code only asks for stacks. */

typedef enum
{
    PD_NONE = 0,
    PD_WEAK,      /* damage dealt x0.75, decays */
    PD_VULNERABLE,    /* damage taken x1.5, decays */
    PD_GNAW,          /* turn start: lose 2 hp per stack */
    PD_BLEED,         /* turn start: lose 2 hp per stack */
    PD_FROSTBITE,     /* turn start: lose 1 hp per stack, shield gain -1 per stack */
    PD_HAUNT,         /* turn start: lose 2 hp per stack, ignores shield */
    PD_SCREECH,       /* next attack skill -3 damage, consumed */
    PD_ADHESION,      /* next skill -4 damage, consumed */
    PD_MIRE,          /* skill damage -2 per stack, decays */
    PD_RETRIBUTION,   /* lose 2 hp per stack whenever you use a skill, decays */
    PD_BONE_SPUR,     /* same hook as retribution, different numbers */
    PD_SUNDER,        /* shield gained -3 per stack, decays */
    PD_PLAGUE,        /* damage taken +2 per stack, flat, decays */
    PD_LOCK,          /* stacks = carried skills locked for one turn */
    PD_COUNT
} PlayerDebuff;

typedef enum
{
    ED_VULNERABLE = 0, /* damage taken x1.5, decays */
    ED_MARK,           /* never decays, only spent */
    ED_WEAK,           /* damage dealt x0.75, decays */
    ED_COUNT
} EnemyDebuff;

typedef struct
{
    int stacks[PD_COUNT];
} PlayerDebuffs;

typedef struct
{
    int stacks[ED_COUNT];
} EnemyDebuffs;

void pd_clear(PlayerDebuffs *debuffs);
void pd_add(PlayerDebuffs *debuffs, PlayerDebuff id, int stacks);
void pd_set(PlayerDebuffs *debuffs, PlayerDebuff id, int stacks);
int pd_get(const PlayerDebuffs *debuffs, PlayerDebuff id);
void pd_decay(PlayerDebuffs *debuffs);   /* one stack off every timed debuff */
int pd_total(const PlayerDebuffs *debuffs);
const char *pd_name(PlayerDebuff id);
int pd_is_timed(PlayerDebuff id);

void ed_clear(EnemyDebuffs *debuffs);
void ed_add(EnemyDebuffs *debuffs, EnemyDebuff id, int stacks);
void ed_set(EnemyDebuffs *debuffs, EnemyDebuff id, int stacks);
int ed_get(const EnemyDebuffs *debuffs, EnemyDebuff id);
void ed_decay(EnemyDebuffs *debuffs);    /* marks never decay */
int ed_total(const EnemyDebuffs *debuffs);

/* "Another debuff" for Seize Opening and friends: vulnerable and weak count,
 * marks are the mark set's own currency and do not. */
int ed_has_debuff(const EnemyDebuffs *debuffs);
const char *ed_name(EnemyDebuff id);

#endif

#ifndef ITEMS_H
#define ITEMS_H

#include "rng.h"

#define POTION_CAPACITY 256

/* Every potion effect in the game. Normal and rare versions share the id and
 * differ in the value table; a few effects only exist in one tier. */
typedef enum
{
    PE_SHIELD = 0,
    PE_DAMAGE,
    PE_VULNERABLE,
    PE_WEAK,
    PE_MARK,
    PE_CLEANSE,
    PE_THORN,
    PE_FOCUS,
    PE_HEAL,
    PE_SMOKE,
    PE_EXTRA_ACTION,
    PE_DOUBLE_DEBUFFS,
    PE_REFRESH,
    PE_COUNT
} PotionEffect;

typedef enum
{
    POTION_NORMAL = 0,
    POTION_RARE
} PotionTier;

typedef struct
{
    PotionEffect effect;
    PotionTier tier;
} Potion;

const char *potion_effect_name(PotionEffect effect);
const char *potion_name(const Potion *potion);
int potion_amount(const Potion *potion);

/* How many effects each tier can drop, and the effect at a position. */
int potion_tier_count(PotionTier tier);
PotionEffect potion_tier_effect(PotionTier tier, int index);
Potion potion_make(PotionEffect effect, PotionTier tier);
Potion potion_random(Rng *rng, PotionTier tier);

typedef struct
{
    Potion items[POTION_CAPACITY];
    int count;
} Potions;

void potions_init(Potions *potions);
int potions_add(Potions *potions, Potion potion);
void potions_remove_at(Potions *potions, int index);

#endif

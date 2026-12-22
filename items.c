#include "items.h"

#include <stddef.h>

#define NORMAL_COUNT 10
#define RARE_COUNT 12

/* Full names, indexed by [tier][effect]. The normal row doubles as the base
 * name table: a rare potion is "Rare " + its normal base name. Slots for
 * effects that a tier cannot drop (e.g. a normal Extra Action Potion) are
 * filled in so the tables stay indexable by PotionEffect. */
static const char *const NAMES[2][PE_COUNT] = {
    {
        "Shield Potion",
        "Damage Potion",
        "Vulnerable Potion",
        "Weak Potion",
        "Mark Potion",
        "Cleanse Potion",
        "Thorn Potion",
        "Focus Potion",
        "Healing Potion",
        "Smoke Potion",
        "Extra Action Potion",
        "Doubling Potion",
        "Refresh Potion"
    },
    {
        "Rare Shield Potion",
        "Rare Damage Potion",
        "Rare Vulnerable Potion",
        "Rare Weak Potion",
        "Rare Mark Potion",
        "Rare Cleanse Potion",
        "Rare Thorn Potion",
        "Rare Focus Potion",
        "Rare Healing Potion",
        "Rare Smoke Potion",
        "Rare Extra Action Potion",
        "Rare Doubling Potion",
        "Rare Refresh Potion"
    }
};

/* Values, indexed by [tier][effect]. A 0 means the tier has no such potion
 * (the rare tier cannot drop Smoke; Extra Action, Doubling and Refresh are
 * rare-only). Cleanse's 99 is a sentinel: remove every stack. */
static const int AMOUNTS[2][PE_COUNT] = {
    {10, 15, 2, 2, 1, 2, 6, 6, 12, 1, 0, 0, 0},
    {20, 30, 4, 3, 2, 99, 10, 10, 25, 0, 1, 1, 1}
};

/* The effects each tier can drop. Order matters: the menus walk it and
 * potion_tier_effect() indexes it. */
static const PotionEffect NORMAL_POOL[NORMAL_COUNT] = {
    PE_SHIELD,
    PE_DAMAGE,
    PE_VULNERABLE,
    PE_WEAK,
    PE_MARK,
    PE_CLEANSE,
    PE_THORN,
    PE_FOCUS,
    PE_HEAL,
    PE_SMOKE
};

static const PotionEffect RARE_POOL[RARE_COUNT] = {
    PE_SHIELD,
    PE_DAMAGE,
    PE_VULNERABLE,
    PE_WEAK,
    PE_MARK,
    PE_CLEANSE,
    PE_THORN,
    PE_FOCUS,
    PE_HEAL,
    PE_EXTRA_ACTION,
    PE_DOUBLE_DEBUFFS,
    PE_REFRESH
};

static int effect_in_range(PotionEffect effect)
{
    return effect >= 0 && effect < PE_COUNT;
}

const char *potion_effect_name(PotionEffect effect)
{
    if (!effect_in_range(effect))
    {
        return "nothing";
    }

    return NAMES[POTION_NORMAL][effect];
}

const char *potion_name(const Potion *potion)
{
    int tier;

    if (potion == NULL || !effect_in_range(potion->effect))
    {
        return "nothing";
    }

    tier = (potion->tier == POTION_RARE) ? POTION_RARE : POTION_NORMAL;

    return NAMES[tier][potion->effect];
}

int potion_amount(const Potion *potion)
{
    int tier;

    if (potion == NULL || !effect_in_range(potion->effect))
    {
        return 0;
    }

    tier = (potion->tier == POTION_RARE) ? POTION_RARE : POTION_NORMAL;

    return AMOUNTS[tier][potion->effect];
}

int potion_tier_count(PotionTier tier)
{
    if (tier == POTION_NORMAL)
    {
        return NORMAL_COUNT;
    }
    if (tier == POTION_RARE)
    {
        return RARE_COUNT;
    }

    return 0;
}

PotionEffect potion_tier_effect(PotionTier tier, int index)
{
    if (tier == POTION_NORMAL)
    {
        if (index < 0 || index >= NORMAL_COUNT)
        {
            return PE_SHIELD;
        }
        return NORMAL_POOL[index];
    }

    if (tier == POTION_RARE)
    {
        if (index < 0 || index >= RARE_COUNT)
        {
            return PE_SHIELD;
        }
        return RARE_POOL[index];
    }

    return PE_SHIELD;
}

Potion potion_make(PotionEffect effect, PotionTier tier)
{
    Potion potion;

    potion.effect = effect;
    potion.tier = tier;

    return potion;
}

Potion potion_random(Rng *rng, PotionTier tier)
{
    int count = potion_tier_count(tier);

    if (count <= 0)
    {
        return potion_make(PE_SHIELD, POTION_NORMAL);
    }

    return potion_make(potion_tier_effect(tier, rng_range(rng, 0, count - 1)),
                       tier);
}

void potions_init(Potions *potions)
{
    if (potions == NULL)
    {
        return;
    }

    for (int i = 0; i < POTION_CAPACITY; i++)
    {
        potions->items[i] = potion_make(PE_SHIELD, POTION_NORMAL);
    }
    potions->count = 0;
}

int potions_add(Potions *potions, Potion potion)
{
    if (potions == NULL)
    {
        return 0;
    }
    if (!effect_in_range(potion.effect))
    {
        return 0;
    }
    if (potions->count < 0 || potions->count >= POTION_CAPACITY)
    {
        return 0;
    }

    potions->items[potions->count] = potion;
    potions->count++;

    return 1;
}

void potions_remove_at(Potions *potions, int index)
{
    if (potions == NULL)
    {
        return;
    }
    if (potions->count <= 0 || potions->count > POTION_CAPACITY)
    {
        return;
    }
    if (index < 0 || index >= potions->count)
    {
        return;
    }

    for (int i = index; i < potions->count - 1; i++)
    {
        potions->items[i] = potions->items[i + 1];
    }

    potions->count--;
    potions->items[potions->count] = potion_make(PE_SHIELD, POTION_NORMAL);
}

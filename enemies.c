#include <stddef.h>

#include "enemies.h"

/* Every monster rolls its next action from the same four-way weighted table:
 * ability / debuff / attack / defend, each row summing to 100.
 *
 * weights[phase][ability active][player is carrying its themed debuff].
 * Phase is only used by the boss; normal monsters fill phase 0 and leave
 * phases 1 and 2 zero. */
static const Enemy ENEMIES[ENEMY_COUNT] = {
    [0] = {
        .id = 0,
        .name = "Gaunt Rat",
        .tier = TIER_WEAK,
        .hp = 29,
        .defend_shield = 6,
        .ability = EA_ATK_GROWTH,
        .ability_value = 3,
        .attack = {ATTACK_FLAT, 8, 0, 0},
        .debuff = PD_GNAW,
        .debuff_stacks = 1,
        .phase_count = 1,
        .weights = {
            {
                { {40, 20, 20, 20}, {60,  0, 20, 20} },
                { { 0, 40, 30, 30}, { 0, 10, 45, 45} }
            }
        }
    },
    [1] = {
        .id = 1,
        .name = "Cave Bat",
        .tier = TIER_WEAK,
        .hp = 27,
        .defend_shield = 5,
        .ability = EA_DOUBLE_STRIKE,
        .attack = {ATTACK_FLAT, 6, 0, 0},
        .debuff = PD_SCREECH,
        .debuff_stacks = 1,
        .phase_count = 1,
        .weights = {
            {
                { {45, 25, 20, 10}, {55,  0, 25, 20} },
                { { 0, 20, 55, 25}, { 0, 10, 65, 25} }
            }
        }
    },
    [2] = {
        .id = 2,
        .name = "Rot Wisp",
        .tier = TIER_WEAK,
        .hp = 26,
        .defend_shield = 5,
        .ability = EA_VULN_AURA,
        .ability_value = 1,
        .attack = {ATTACK_FLAT, 8, 0, 0},
        .debuff = PD_VULNERABLE,
        .debuff_stacks = 2,
        .phase_count = 1,
        .weights = {
            {
                { {50, 30, 10, 10}, {55,  0, 25, 20} },
                { { 0, 35, 40, 25}, { 0, 20, 50, 30} }
            }
        }
    },
    [3] = {
        .id = 3,
        .name = "Stone Crawler",
        .tier = TIER_WEAK,
        .hp = 34,
        .defend_shield = 8,
        .ability = EA_ARMOR,
        .ability_value = 3,
        .attack = {ATTACK_FLAT, 6, 0, 0},
        .debuff = PD_SUNDER,
        .debuff_stacks = 1,
        .phase_count = 1,
        .weights = {
            {
                { {30, 20, 30, 20}, {40,  0, 30, 30} },
                { { 0, 20, 40, 40}, { 0, 10, 45, 45} }
            }
        }
    },
    [4] = {
        .id = 4,
        .name = "Slime",
        .tier = TIER_NORMAL,
        .hp = 44,
        .defend_shield = 8,
        .ability = EA_LOCK,
        .ability_value = 2,
        .attack = {ATTACK_RANGE, 13, 18, 20},
        .debuff = PD_LOCK,
        .debuff_stacks = 1,
        .phase_count = 1,
        .weights = {
            {
                { {50, 30, 10, 10}, {50,  0, 20, 30} },
                { {80,  0, 10, 10}, { 0,  0, 60, 40} }
            }
        }
    },
    [5] = {
        .id = 5,
        .name = "Goblin Scrapper",
        .tier = TIER_NORMAL,
        .hp = 46,
        .defend_shield = 6,
        .ability = EA_ATK_GROWTH,
        .ability_value = 3,
        .attack = {ATTACK_FLAT, 11, 0, 0},
        .debuff = PD_WEAK,
        .debuff_stacks = 1,
        .phase_count = 1,
        .weights = {
            {
                { {35, 25, 30, 10}, {45,  0, 40, 15} },
                { { 0, 20, 55, 25}, { 0, 10, 65, 25} }
            }
        }
    },
    [6] = {
        .id = 6,
        .name = "Cursed Acolyte",
        .tier = TIER_NORMAL,
        .hp = 42,
        .defend_shield = 7,
        .ability = EA_VULN_AURA,
        .ability_value = 1,
        .attack = {ATTACK_FLAT, 9, 0, 0},
        .debuff = PD_VULNERABLE,
        .debuff_stacks = 2,
        .phase_count = 1,
        .weights = {
            {
                { {40, 40, 10, 10}, {50,  0, 25, 25} },
                { { 0, 45, 35, 20}, { 0, 30, 45, 25} }
            }
        }
    },
    [7] = {
        .id = 7,
        .name = "Mud Golem",
        .tier = TIER_NORMAL,
        .hp = 58,
        .defend_shield = 10,
        .ability = EA_REGEN,
        .ability_value = 4,
        .attack = {ATTACK_FLAT, 10, 0, 0},
        .debuff = PD_MIRE,
        .debuff_stacks = 2,
        .phase_count = 1,
        .weights = {
            {
                { {30, 10, 30, 30}, {35,  0, 35, 30} },
                { { 0, 10, 40, 50}, { 0, 10, 45, 45} }
            }
        }
    },
    [8] = {
        .id = 8,
        .name = "Sword Wraith",
        .tier = TIER_NORMAL,
        .hp = 45,
        .defend_shield = 8,
        .ability = EA_RIPOSTE,
        .ability_value = 4,
        .attack = {ATTACK_FLAT, 12, 0, 0},
        .debuff = PD_BLEED,
        .debuff_stacks = 2,
        .phase_count = 1,
        .weights = {
            {
                { {35, 20, 35, 10}, {40,  0, 45, 15} },
                { { 0, 15, 55, 30}, { 0, 10, 60, 30} }
            }
        }
    },
    [9] = {
        .id = 9,
        .name = "Plague Hound",
        .tier = TIER_NORMAL,
        .hp = 43,
        .defend_shield = 5,
        .ability = EA_ATTACK_DEBUFF,
        .attack = {ATTACK_FLAT, 11, 0, 0},
        .debuff = PD_PLAGUE,
        .debuff_stacks = 2,
        .phase_count = 1,
        .weights = {
            {
                { {40, 25, 30,  5}, {45,  0, 45, 10} },
                { { 0, 15, 65, 20}, { 0, 10, 70, 20} }
            }
        }
    },
    [10] = {
        .id = 10,
        .name = "Iron Sentinel",
        .tier = TIER_NORMAL,
        .hp = 55,
        .defend_shield = 12,
        .ability = EA_ARMOR,
        .ability_value = 3,
        .attack = {ATTACK_FLAT, 9, 0, 0},
        .debuff = PD_SUNDER,
        .debuff_stacks = 2,
        .phase_count = 1,
        .weights = {
            {
                { {30, 15, 30, 25}, {35,  0, 35, 30} },
                { { 0, 15, 40, 45}, { 0, 10, 45, 45} }
            }
        }
    },
    [11] = {
        .id = 11,
        .name = "Rift Stalker",
        .tier = TIER_NORMAL,
        .hp = 43,
        .defend_shield = 6,
        .ability = EA_DOUBLE_STRIKE,
        .attack = {ATTACK_FLAT, 9, 0, 0},
        .debuff = PD_LOCK,
        .debuff_stacks = 1,
        .phase_count = 1,
        .weights = {
            {
                { {40, 25, 25, 10}, {50,  0, 30, 20} },
                { { 0, 20, 55, 25}, { 0, 10, 65, 25} }
            }
        }
    },
    [12] = {
        .id = 12,
        .name = "Bone Collector",
        .tier = TIER_NORMAL,
        .hp = 48,
        .defend_shield = 9,
        .ability = EA_DEF_SCALE,
        .ability_value = 2,
        .attack = {ATTACK_FLAT, 10, 0, 0},
        .debuff = PD_BONE_SPUR,
        .debuff_stacks = 1,
        .phase_count = 1,
        .weights = {
            {
                { {25, 20, 30, 25}, {30,  0, 35, 35} },
                { { 0, 20, 40, 40}, { 0, 10, 45, 45} }
            }
        }
    },
    [13] = {
        .id = 13,
        .name = "Frost Warden",
        .tier = TIER_NORMAL,
        .hp = 47,
        .defend_shield = 7,
        .ability = EA_ATTACK_DEBUFF,
        .attack = {ATTACK_FLAT, 12, 0, 0},
        .debuff = PD_FROSTBITE,
        .debuff_stacks = 2,
        .phase_count = 1,
        .weights = {
            {
                { {35, 25, 35,  5}, {40,  0, 45, 15} },
                { { 0, 20, 60, 20}, { 0, 10, 65, 25} }
            }
        }
    },
    /* The Jailer and the Chained Convict only appear together, as the one
     * designed two-monster encounter in the normal pool. */
    [14] = {
        .id = 14,
        .name = "Jailer",
        .tier = TIER_NORMAL,
        .hp = 26,
        .defend_shield = 8,
        .ability = EA_ALLY_SHIELD,
        .ability_value = 6,
        .ability_value2 = 3,
        .attack = {ATTACK_FLAT, 7, 0, 0},
        .debuff = PD_LOCK,
        .debuff_stacks = 1,
        .phase_count = 1,
        .weights = {
            {
                { {45, 25, 20, 10}, {55,  0, 25, 20} },
                { { 0, 30, 40, 30}, { 0, 20, 45, 35} }
            }
        }
    },
    [15] = {
        .id = 15,
        .name = "Chained Convict",
        .tier = TIER_NORMAL,
        .hp = 28,
        .defend_shield = 4,
        .ability = EA_ATK_GROWTH,
        .ability_value = 3,
        .attack = {ATTACK_FLAT, 11, 0, 0},
        .debuff = PD_BLEED,
        .debuff_stacks = 2,
        .phase_count = 1,
        .weights = {
            {
                { {40, 20, 30, 10}, {45,  0, 40, 15} },
                { { 0, 20, 55, 25}, { 0, 10, 65, 25} }
            }
        }
    },
    [16] = {
        .id = 16,
        .name = "Greater Slime",
        .tier = TIER_ELITE,
        .hp = 120,
        .defend_shield = 10,
        .ability = EA_LOCK,
        .ability_value = 2,
        .attack = {ATTACK_RANGE, 12, 16, 20},
        .debuff = PD_ADHESION,
        .debuff_stacks = 1,
        .split_count = 2,
        .phase_count = 1,
        .weights = {
            {
                { {40, 25, 20, 15}, {55,  0, 25, 20} },
                { { 0, 35, 40, 25}, { 0, 20, 50, 30} }
            }
        }
    },
    [17] = {
        .id = 17,
        .name = "Holy Statue",
        .tier = TIER_ELITE,
        .hp = 100,
        .defend_shield = 12,
        .ability = EA_PURIFY,
        .ability_value = 2,
        .attack = {ATTACK_FLAT, 18, 0, 0},
        .debuff = PD_RETRIBUTION,
        .debuff_stacks = 2,
        .phase_count = 1,
        .weights = {
            {
                { {45, 25, 20, 10}, {55,  0, 25, 20} },
                { { 0, 30, 50, 20}, { 0, 20, 60, 20} }
            }
        }
    },
    [18] = {
        .id = 18,
        .name = "Armored Warrior",
        .tier = TIER_ELITE,
        .hp = 110,
        .defend_shield = 12,
        .ability = EA_FORTIFY,
        .ability_value = 20,
        .ability_value2 = 10,
        .attack = {ATTACK_FLAT, 8, 0, 0},
        .debuff = PD_SUNDER,
        .debuff_stacks = 2,
        .phase_count = 1,
        .weights = {
            {
                /* not fortified: ability row still available */
                { {30, 25, 30, 15}, {40,  0, 35, 25} },
                /* fortified: ability row is 0, it cannot fortify twice */
                { { 0, 25, 50, 25}, { 0, 15, 60, 25} }
            }
        }
    },
    [19] = {
        .id = 19,
        .name = "Grudge Ghost",
        .tier = TIER_ELITE,
        .hp = 70,
        .defend_shield = 6,
        .ability = EA_PHASE,
        .attack = {ATTACK_FLAT, 24, 0, 0},
        .debuff = PD_HAUNT,
        .debuff_stacks = 2,
        .phase_count = 1,
        .weights = {
            {
                { {60, 20, 10, 10}, {65,  0, 20, 15} },
                { { 0, 25, 45, 30}, { 0, 15, 55, 30} }
            }
        }
    },
    [20] = {
        .id = 20,
        .name = "Vault Warden",
        .tier = TIER_BOSS,
        .hp = 180,
        .defend_shield = 12,
        .ability = EA_RANDOM_BUFF,
        .ability_value = 0,
        .attack = {ATTACK_RANGE, 16, 20, 20},
        .attach_debuff_chance = 40,
        .debuff = PD_NONE,
        .debuff_stacks = 0,
        .phase_count = 3,
        .phase_hp_pct = {66, 33, 0},
        .weights = {
            { /* phase 0: 100% - 66%, composed */
                { {35, 25, 25, 15}, {40,  0, 35, 25} },
                { { 0, 30, 40, 30}, { 0, 20, 50, 30} }
            },
            { /* phase 1: 66% - 33%, unsteady */
                { {30, 30, 25, 15}, {35,  0, 35, 30} },
                { { 0, 30, 45, 25}, { 0, 20, 55, 25} }
            },
            { /* phase 2: below 33%, frenzied */
                { {25, 35, 25, 15}, {30,  0, 35, 35} },
                { { 0, 35, 40, 25}, { 0, 25, 50, 25} }
            }
        },
        .random_buff_pool = {EB_ATK, EB_ARMOR, EB_REGEN, EB_RIPOSTE, EB_WHISPER},
        .random_buff_count = 5,
        .random_debuff_pool = {PD_GNAW, PD_BLEED, PD_HAUNT, PD_SCREECH,
                               PD_ADHESION, PD_MIRE, PD_PLAGUE, PD_SUNDER,
                               PD_RETRIBUTION, PD_FROSTBITE},
        .random_debuff_count = 10
    }
};

/* One draw from a tier pool: the entries are equally likely, and the normal
 * pool's last entry is the designed two-monster fight. */
static const Encounter WEAK_ENCOUNTERS[] = {
    { .ids = {0},      .count = 1 },
    { .ids = {1},      .count = 1 },
    { .ids = {2},      .count = 1 },
    { .ids = {3},      .count = 1 }
};

static const Encounter NORMAL_ENCOUNTERS[] = {
    { .ids = {4},      .count = 1 },
    { .ids = {5},      .count = 1 },
    { .ids = {6},      .count = 1 },
    { .ids = {7},      .count = 1 },
    { .ids = {8},      .count = 1 },
    { .ids = {9},      .count = 1 },
    { .ids = {10},     .count = 1 },
    { .ids = {11},     .count = 1 },
    { .ids = {12},     .count = 1 },
    { .ids = {13},     .count = 1 },
    { .ids = {14, 15}, .count = 2 }
};

static const Encounter ELITE_ENCOUNTERS[] = {
    { .ids = {16}, .count = 1 },
    { .ids = {17}, .count = 1 },
    { .ids = {18}, .count = 1 },
    { .ids = {19}, .count = 1 }
};

static const Encounter BOSS_ENCOUNTERS[] = {
    { .ids = {20}, .count = 1 }
};

#define ARRAY_LEN(array) ((int)(sizeof(array) / sizeof((array)[0])))

/* The encounter pool for a tier, with its length written through count. An
 * unknown tier yields NULL and a count of 0. */
static const Encounter *encounter_pool(EnemyTier tier, int *count)
{
    switch (tier)
    {
        case TIER_WEAK:
            *count = ARRAY_LEN(WEAK_ENCOUNTERS);
            return WEAK_ENCOUNTERS;

        case TIER_NORMAL:
            *count = ARRAY_LEN(NORMAL_ENCOUNTERS);
            return NORMAL_ENCOUNTERS;

        case TIER_ELITE:
            *count = ARRAY_LEN(ELITE_ENCOUNTERS);
            return ELITE_ENCOUNTERS;

        case TIER_BOSS:
            *count = ARRAY_LEN(BOSS_ENCOUNTERS);
            return BOSS_ENCOUNTERS;

        default:
            break;
    }

    *count = 0;
    return NULL;
}

const Enemy *enemy_get(int id)
{
    if (id < 0 || id >= ENEMY_COUNT)
    {
        return NULL;
    }

    return &ENEMIES[id];
}

int enemy_count(void)
{
    return ENEMY_COUNT;
}

/* Uniform over the monsters of one tier (ignores the encounter structure). */
int enemy_random_of_tier(Rng *rng, EnemyTier tier)
{
    int pool[ENEMY_COUNT];
    int count = 0;

    for (int i = 0; i < ENEMY_COUNT; i++)
    {
        if (ENEMIES[i].tier == tier)
        {
            pool[count++] = i;
        }
    }

    if (count == 0)
    {
        return -1;
    }

    return pool[rng_range(rng, 0, count - 1)];
}

int encounter_count(EnemyTier tier)
{
    int count;
    (void)encounter_pool(tier, &count);
    return count;
}

const Encounter *encounter_at(EnemyTier tier, int index)
{
    int count;
    const Encounter *pool = encounter_pool(tier, &count);

    if (index < 0 || index >= count)
    {
        return NULL;
    }

    return &pool[index];
}

const Encounter *encounter_random(Rng *rng, EnemyTier tier)
{
    int count;
    const Encounter *pool = encounter_pool(tier, &count);

    if (count == 0)
    {
        return NULL;
    }

    return &pool[rng_range(rng, 0, count - 1)];
}

int enemy_bag_pick(unsigned char bag[], int count, Rng *rng)
{
    int unseen = 0;

    if (bag == NULL || rng == NULL || count <= 0)
    {
        return -1;
    }

    for (int i = 0; i < count; i++)
    {
        if (bag[i] == 0)
        {
            unseen++;
        }
    }

    if (unseen == 0)
    {
        for (int i = 0; i < count; i++)
        {
            bag[i] = 0;
        }
        unseen = count;
    }

    /* Pick the nth unseen slot: uniform over the bag's remaining entries. */
    int pick = rng_range(rng, 0, unseen - 1);

    for (int i = 0; i < count; i++)
    {
        if (bag[i] != 0)
        {
            continue;
        }

        if (pick == 0)
        {
            bag[i] = 1;
            return i;
        }

        pick--;
    }

    return -1;
}

#include "status.h"

static const char *const PD_NAMES[PD_COUNT] = {
    "nothing", "weak", "vulnerable", "gnaw", "bleed", "frostbite", "haunt",
    "screech", "adhesion", "mire", "retribution", "bone spur",
    "sunder", "plague", "lock"
};

static const char *const ED_NAMES[ED_COUNT] = {
    "vulnerable", "mark", "weak"
};

/* One-shot debuffs last until the next skill is used, everything else loses a
 * stack whenever the owner finishes a turn. */
int pd_is_timed(PlayerDebuff id)
{
    return !(id == PD_SCREECH || id == PD_ADHESION || id == PD_LOCK);
}

void pd_clear(PlayerDebuffs *debuffs)
{
    for (int i = 0; i < PD_COUNT; i++)
    {
        debuffs->stacks[i] = 0;
    }
}

void pd_add(PlayerDebuffs *debuffs, PlayerDebuff id, int stacks)
{
    if (id < 0 || id >= PD_COUNT || stacks <= 0)
    {
        return;
    }

    debuffs->stacks[id] += stacks;
}

void pd_set(PlayerDebuffs *debuffs, PlayerDebuff id, int stacks)
{
    if (id < 0 || id >= PD_COUNT)
    {
        return;
    }

    debuffs->stacks[id] = (stacks > 0) ? stacks : 0;
}

int pd_get(const PlayerDebuffs *debuffs, PlayerDebuff id)
{
    if (id < 0 || id >= PD_COUNT)
    {
        return 0;
    }

    return debuffs->stacks[id];
}

void pd_decay(PlayerDebuffs *debuffs)
{
    for (int i = 0; i < PD_COUNT; i++)
    {
        if (debuffs->stacks[i] > 0 && pd_is_timed((PlayerDebuff)i))
        {
            debuffs->stacks[i]--;
        }
    }
}

int pd_total(const PlayerDebuffs *debuffs)
{
    int total = 0;

    for (int i = 0; i < PD_COUNT; i++)
    {
        total += debuffs->stacks[i];
    }

    return total;
}

const char *pd_name(PlayerDebuff id)
{
    if (id < 0 || id >= PD_COUNT)
    {
        return "nothing";
    }

    return PD_NAMES[id];
}

void ed_clear(EnemyDebuffs *debuffs)
{
    for (int i = 0; i < ED_COUNT; i++)
    {
        debuffs->stacks[i] = 0;
    }
}

void ed_add(EnemyDebuffs *debuffs, EnemyDebuff id, int stacks)
{
    if (id < 0 || id >= ED_COUNT || stacks <= 0)
    {
        return;
    }

    debuffs->stacks[id] += stacks;
}

void ed_set(EnemyDebuffs *debuffs, EnemyDebuff id, int stacks)
{
    if (id < 0 || id >= ED_COUNT)
    {
        return;
    }

    debuffs->stacks[id] = (stacks > 0) ? stacks : 0;
}

int ed_get(const EnemyDebuffs *debuffs, EnemyDebuff id)
{
    if (id < 0 || id >= ED_COUNT)
    {
        return 0;
    }

    return debuffs->stacks[id];
}

void ed_decay(EnemyDebuffs *debuffs)
{
    /* Marks never fade: they are a bank the mark skills spend. */
    if (debuffs->stacks[ED_VULNERABLE] > 0)
    {
        debuffs->stacks[ED_VULNERABLE]--;
    }
    if (debuffs->stacks[ED_WEAK] > 0)
    {
        debuffs->stacks[ED_WEAK]--;
    }
}

int ed_total(const EnemyDebuffs *debuffs)
{
    int total = 0;

    for (int i = 0; i < ED_COUNT; i++)
    {
        total += debuffs->stacks[i];
    }

    return total;
}

int ed_has_debuff(const EnemyDebuffs *debuffs)
{
    return debuffs->stacks[ED_VULNERABLE] > 0 || debuffs->stacks[ED_WEAK] > 0;
}

const char *ed_name(EnemyDebuff id)
{
    if (id < 0 || id >= ED_COUNT)
    {
        return "nothing";
    }

    return ED_NAMES[id];
}

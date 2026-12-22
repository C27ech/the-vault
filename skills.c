#include "skills.h"

/* Small constructors keep the table readable: one line per effect, one block
 * per skill. The resolver in battle.c walks the list in order. */
#define DMG(v)          {.kind = SE_DAMAGE, .value = (v)}
#define DMG_OR(v, c, v2) {.kind = SE_DAMAGE, .value = (v), .condition = (c), .value2 = (v2)}
#define AOE(v)          {.kind = SE_AOE_DAMAGE, .value = (v)}
#define AOE_OR(v, c, v2) {.kind = SE_AOE_DAMAGE, .value = (v), .condition = (c), .value2 = (v2)}
#define RISE(v)         {.kind = SE_RISING, .value = (v)}
#define PER(d, v)       {.kind = SE_DAMAGE_PER_STACK, .debuff = (d), .value = (v)}
#define CONS(d, v)      {.kind = SE_CONSUME_STACKS, .debuff = (d), .value = (v)}
#define DMG_SHIELD      {.kind = SE_DAMAGE_FROM_SHIELD}
#define DMG_BLOOD       {.kind = SE_BLOOD_DAMAGE}
#define REPEAT          {.kind = SE_REPEAT_LAST}

#define SHLD(v)         {.kind = SE_SHIELD, .value = (v)}
#define SHLD_DMG        {.kind = SE_SHIELD_FROM_DAMAGE}
#define SHLD_BLOOD      {.kind = SE_BLOOD_SHIELD}

#define APPD(d, v)      {.kind = SE_APPLY_DEBUFF, .debuff = (d), .value = (v)}
#define APPD_OR(d, v, c, v2) {.kind = SE_APPLY_DEBUFF, .debuff = (d), .value = (v), .condition = (c), .value2 = (v2)}
#define APPD_ALL(d, v)  {.kind = SE_APPLY_DEBUFF, .debuff = (d), .value = (v), .target = TARGET_ALL}
#define APPD_ALL_OR(d, v, c, v2) {.kind = SE_APPLY_DEBUFF, .debuff = (d), .value = (v), .condition = (c), .value2 = (v2), .target = TARGET_ALL}
#define APPD_ALL_IF(d, v, c) {.kind = SE_APPLY_DEBUFF, .debuff = (d), .value = 0, .value2 = (v), .condition = (c), .target = TARGET_ALL, .per_enemy_condition = 1}
#define COST(d, v)      {.kind = SE_COST_DEBUFF, .debuff = (d), .value = (v)}
#define SPEND(d, v)     {.kind = SE_SPEND_DEBUFF, .debuff = (d), .value = (v)}
#define MARK_IF(v)      {.kind = SE_MARK_IF_DEBUFFED, .value = (v)}

#define ARM_DOUBLE      {.kind = SE_ARM_DOUBLE}
#define ARM_OVER        {.kind = SE_ARM_OVERCHARGE}
#define COUNTER         {.kind = SE_ARM_COUNTER}
#define PIERCE          {.kind = SE_PIERCE}
#define GUESS           {.kind = SE_GUESS_INTENT}
#define HALVE           {.kind = SE_GUARD_HALVE}
#define NULLIFY         {.kind = SE_NULLIFY}
#define PASSIVE_VULN    {.kind = SE_PASSIVE_VULN}
#define BLOCK_HIT       {.kind = SE_BLOCK_NEXT_HIT}
#define THORNS(v)       {.kind = SE_THORNS, .value = (v)}
#define SHIELD_PERSIST  {.kind = SE_SHIELD_PERSIST}
#define FORCE_DEFEND    {.kind = SE_FORCE_DEFEND}
#define SEAL_ABILITY    {.kind = SE_SEAL_ABILITY}
#define NEXT_BONUS(v)   {.kind = SE_NEXT_SKILL_BONUS, .value = (v)}

static const SkillDef SKILLS[SKILL_COUNT] = {
    /* ---------------- starting loadout ---------------- */
    [SKILL_STRIKE] = {
        .name = "Strike", .kind = SKILL_KIND_ATTACK,
        .effects = {DMG(10)}, .effect_count = 1
    },
    [SKILL_GUARD] = {
        .name = "Guard", .kind = SKILL_KIND_DEFENSE,
        .effects = {SHLD(10)}, .effect_count = 1
    },
    [SKILL_RISING] = {
        .name = "Rising Strike", .kind = SKILL_KIND_ATTACK,
        .effects = {RISE(5)}, .effect_count = 1
    },
    [SKILL_COUNTER] = {
        .name = "Counter Stance", .kind = SKILL_KIND_DEFENSE,
        .effects = {SHLD(5), COUNTER}, .effect_count = 2
    },
    [SKILL_PIERCE] = {
        .name = "Pierce", .kind = SKILL_KIND_ATTACK,
        .effects = {DMG(5), PIERCE}, .effect_count = 2
    },
    [SKILL_NULLIFY] = {
        .name = "Nullify", .kind = SKILL_KIND_ABILITY, .once_per_battle = 1,
        .effects = {NULLIFY}, .effect_count = 1
    },

    /* ---------------- vulnerable set ---------------- */
    [SKILL_OPENING_CUT] = {
        .name = "Opening Cut", .kind = SKILL_KIND_ATTACK,
        .effects = {DMG(5), APPD(ED_VULNERABLE, 3)}, .effect_count = 2
    },
    [SKILL_EXPLOIT] = {
        .name = "Exploit", .kind = SKILL_KIND_ATTACK,
        .effects = {PER(ED_VULNERABLE, 10)}, .effect_count = 1
    },
    [SKILL_FINISHER] = {
        .name = "Finisher", .kind = SKILL_KIND_ATTACK,
        .effects = {CONS(ED_VULNERABLE, 20)}, .effect_count = 1
    },
    [SKILL_BRACED_GUARD] = {
        .name = "Braced Guard", .kind = SKILL_KIND_DEFENSE,
        .effects = {SHLD(8), APPD(ED_VULNERABLE, 2)}, .effect_count = 2
    },
    [SKILL_WOUND_STANCE] = {
        .name = "Wound Stance", .kind = SKILL_KIND_DEFENSE,
        .effects = {SHLD(10), HALVE}, .effect_count = 2
    },
    [SKILL_SIPHON] = {
        .name = "Siphon Strike", .kind = SKILL_KIND_ATTACK,
        .effects = {DMG(10), SHLD_DMG}, .effect_count = 2
    },
    [SKILL_EXPOSE] = {
        .name = "Expose", .kind = SKILL_KIND_ABILITY, .once_per_battle = 1,
        .effects = {PASSIVE_VULN}, .effect_count = 1
    },

    /* ---------------- mark set ---------------- */
    [SKILL_MARK_TARGET] = {
        .name = "Mark Target", .kind = SKILL_KIND_DEFENSE,
        .effects = {APPD(ED_MARK, 1)}, .effect_count = 1
    },
    [SKILL_LOADED_STRIKE] = {
        .name = "Loaded Strike", .kind = SKILL_KIND_ATTACK,
        .effects = {ARM_DOUBLE, DMG(10)}, .effect_count = 2
    },
    [SKILL_DETONATE] = {
        .name = "Detonate", .kind = SKILL_KIND_ATTACK,
        .effects = {PER(ED_MARK, 15), SPEND(ED_MARK, 1)}, .effect_count = 2
    },
    [SKILL_COLD_READ] = {
        .name = "Cold Read", .kind = SKILL_KIND_DEFENSE,
        .effects = {SHLD(10), GUESS}, .effect_count = 2
    },
    [SKILL_SEIZE_OPENING] = {
        .name = "Seize Opening", .kind = SKILL_KIND_DEFENSE,
        .effects = {MARK_IF(2)}, .effect_count = 1
    },
    [SKILL_MARK_WARD] = {
        .name = "Mark Ward", .kind = SKILL_KIND_DEFENSE,
        .effects = {COST(ED_MARK, 2), BLOCK_HIT}, .effect_count = 2
    },

    /* ---------------- group set ---------------- */
    [SKILL_WHIRLWIND] = {
        .name = "Whirlwind", .kind = SKILL_KIND_ATTACK,
        .effects = {AOE_OR(6, COND_TARGET_VULNERABLE, 2)}, .effect_count = 1
    },
    [SKILL_CONTAGION] = {
        .name = "Contagion", .kind = SKILL_KIND_DEFENSE,
        .effects = {APPD_ALL_OR(ED_VULNERABLE, 2, COND_TARGET_VULNERABLE, 3)},
        .effect_count = 1
    },
    [SKILL_CHAIN_MARK] = {
        .name = "Chain Mark", .kind = SKILL_KIND_ATTACK,
        .effects = {AOE(4), APPD_ALL_IF(ED_VULNERABLE, 1, COND_TARGET_MARKED)},
        .effect_count = 2
    },
    [SKILL_CRUSHING_SWEEP] = {
        .name = "Crushing Sweep", .kind = SKILL_KIND_ATTACK,
        .effects = {AOE_OR(4, COND_TARGET_ATTACKING, 4)}, .effect_count = 1
    },
    [SKILL_DREAD_ROAR] = {
        .name = "Dread Roar", .kind = SKILL_KIND_ABILITY, .once_per_battle = 1,
        .effects = {APPD_ALL(ED_VULNERABLE, 2), APPD_ALL(ED_MARK, 1)},
        .effect_count = 2
    },

    /* ---------------- bulwark set ---------------- */
    [SKILL_SHIELD_BASH] = {
        .name = "Shield Bash", .kind = SKILL_KIND_ATTACK,
        .effects = {DMG_SHIELD}, .effect_count = 1
    },
    [SKILL_THORNS_STANCE] = {
        .name = "Thorns Stance", .kind = SKILL_KIND_DEFENSE,
        .effects = {THORNS(8)}, .effect_count = 1
    },
    [SKILL_BULWARK] = {
        .name = "Bulwark", .kind = SKILL_KIND_DEFENSE,
        .effects = {SHLD(12), SHIELD_PERSIST}, .effect_count = 2
    },
    [SKILL_CRUSHING_WEIGHT] = {
        .name = "Crushing Weight", .kind = SKILL_KIND_ATTACK,
        .effects = {DMG_OR(5, COND_PLAYER_SHIELD_10, 15),
                    APPD_OR(ED_MARK, 0, COND_PLAYER_SHIELD_10, 1)},
        .effect_count = 2
    },

    /* ---------------- enfeeble set ---------------- */
    [SKILL_WEAKENING_BLOW] = {
        .name = "Weakening Blow", .kind = SKILL_KIND_ATTACK,
        .effects = {DMG(6), APPD(ED_WEAK, 2)}, .effect_count = 2
    },
    [SKILL_DISARM] = {
        .name = "Disarm", .kind = SKILL_KIND_DEFENSE,
        .effects = {APPD(ED_WEAK, 2),
                    APPD_OR(ED_VULNERABLE, 0, COND_TARGET_ATTACKING, 1)},
        .effect_count = 2
    },
    [SKILL_MISDIRECT] = {
        .name = "Misdirect", .kind = SKILL_KIND_DEFENSE,
        .effects = {SHLD(6), FORCE_DEFEND}, .effect_count = 2
    },

    /* ---------------- mark support ---------------- */
    [SKILL_BRAND] = {
        .name = "Brand", .kind = SKILL_KIND_ATTACK,
        .effects = {DMG(3), APPD(ED_MARK, 1), APPD(ED_VULNERABLE, 1)},
        .effect_count = 3
    },
    [SKILL_SEAL] = {
        .name = "Seal", .kind = SKILL_KIND_DEFENSE,
        .effects = {COST(ED_MARK, 2), SEAL_ABILITY}, .effect_count = 2
    },

    /* ---------------- tempo set ---------------- */
    [SKILL_OVERCHARGE] = {
        .name = "Overcharge", .kind = SKILL_KIND_ABILITY, .once_per_battle = 1,
        .effects = {ARM_OVER}, .effect_count = 1
    },
    [SKILL_ECHO] = {
        .name = "Echo", .kind = SKILL_KIND_ABILITY, .once_per_battle = 1,
        .effects = {REPEAT}, .effect_count = 1
    },
    [SKILL_MOMENTUM] = {
        .name = "Momentum", .kind = SKILL_KIND_ATTACK,
        .effects = {DMG(4), NEXT_BONUS(8)}, .effect_count = 2
    },

    /* ---------------- event only ---------------- */
    [SKILL_BLOOD_BLADE] = {
        .name = "Blood Blade", .kind = SKILL_KIND_ATTACK, .event_only = 1,
        .effects = {DMG_BLOOD}, .effect_count = 1
    },
    [SKILL_BLOOD_WARD] = {
        .name = "Blood Ward", .kind = SKILL_KIND_DEFENSE, .event_only = 1,
        .effects = {SHLD_BLOOD}, .effect_count = 1
    }
};

const SkillDef *skill_def(SkillId id)
{
    if (id < 0 || id >= SKILL_COUNT)
    {
        return &SKILLS[SKILL_STRIKE];
    }

    return &SKILLS[id];
}

const char *skill_kind_name(SkillKind kind)
{
    switch (kind)
    {
        case SKILL_KIND_ATTACK:
            return "attack";
        case SKILL_KIND_DEFENSE:
            return "defense";
        case SKILL_KIND_ABILITY:
            return "ability";
        default:
            return "unknown";
    }
}

void loadout_defaults(SkillId loadout[SKILL_SLOTS])
{
    loadout[0] = SKILL_STRIKE;
    loadout[1] = SKILL_GUARD;
    loadout[2] = SKILL_RISING;
    loadout[3] = SKILL_COUNTER;
    loadout[4] = SKILL_PIERCE;
    loadout[5] = SKILL_NULLIFY;
}

int loadout_contains(const SkillId loadout[], int count, SkillId id)
{
    for (int i = 0; i < count; i++)
    {
        if (loadout[i] == id)
        {
            return 1;
        }
    }
    return 0;
}

int skill_pool_excluding(const SkillId loadout[], int count, SkillId out[], int max)
{
    int n = 0;

    for (int i = 0; i < SKILL_COUNT && n < max; i++)
    {
        /* Starting skills and event skills never appear as battle rewards. */
        if (i <= (int)SKILL_NULLIFY || skill_def((SkillId)i)->event_only)
        {
            continue;
        }
        if (!loadout_contains(loadout, count, (SkillId)i))
        {
            out[n++] = (SkillId)i;
        }
    }

    return n;
}

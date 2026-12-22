#include <stddef.h>

#include "battle.h"

#include "combat.h"

#define COUNTER_BONUS 10
#define VULNERABLE_PCT 150
#define WEAK_PCT 75
#define MARK_GUESS_REWARD 2

static Intent action_intent(EnemyActionKind action)
{
    return (action == ACTION_ATTACK) ? INTENT_ATTACK
         : (action == ACTION_DEFEND) ? INTENT_DEFEND
                                     : INTENT_SPECIAL;
}

/* Does the player still carry this monster's themed debuff? Locked skills are
 * a debuff without a stack counter, so they are asked about separately. */
static int player_carries(const Battle *battle, PlayerDebuff id)
{
    if (id == PD_NONE)
    {
        return 0;
    }
    if (id == PD_LOCK)
    {
        return battle->locked_mask != 0;
    }

    return pd_get(&battle->debuffs, id) > 0;
}

/* Boss has no single themed debuff: it counts as "carrying" when any of its
 * random pool is on the player. */
static int monster_debuff_present(const Battle *battle, const Enemy *definition)
{
    int i;

    if (definition->debuff != PD_NONE)
    {
        return player_carries(battle, definition->debuff);
    }

    for (i = 0; i < definition->random_debuff_count; i++)
    {
        if (pd_get(&battle->debuffs, definition->random_debuff_pool[i]) > 0)
        {
            return 1;
        }
    }

    return 0;
}

static int enemy_phase(const Enemy *definition, const EnemyUnit *unit)
{
    int phase = 0;

    if (definition->phase_count <= 1)
    {
        return 0;
    }

    for (int i = 1; i < definition->phase_count && i < 3; i++)
    {
        int threshold = definition->phase_hp_pct[i - 1];

        if (threshold > 0 &&
            (long long)unit->hp * 100 <= (long long)unit->max_hp * threshold)
        {
            phase = i;
        }
    }

    return phase;
}

static void choose_action(Battle *battle, EnemyUnit *enemy)
{
    const Enemy *definition = enemy_get(enemy->enemy_id);
    const IntentWeights *weights;
    int ability;
    int debuffed;
    int roll;

    enemy->phase = enemy_phase(definition, enemy);

    ability = enemy->ability_active ? 1 : 0;
    debuffed = monster_debuff_present(battle, definition);
    weights = &definition->weights[enemy->phase][ability][debuffed ? 1 : 0];

    roll = rng_range(battle->rng, 0, 99);
    enemy->action = (roll < weights->ability) ? ACTION_ABILITY
                  : (roll < weights->ability + weights->debuff) ? ACTION_DEBUFF
                  : (roll < weights->ability + weights->debuff + weights->attack)
                        ? ACTION_ATTACK
                        : ACTION_DEFEND;

    if (enemy->action == ACTION_ABILITY && enemy->ability_disabled > 0)
    {
        enemy->action = ACTION_ATTACK;
    }

    enemy->intent = action_intent(enemy->action);
}

static EnemyUnit make_enemy(Battle *battle, int enemy_id, int elite)
{
    const Enemy *definition = enemy_get(enemy_id);
    EnemyUnit unit;

    unit.enemy_id = enemy_id;
    unit.max_hp = definition->hp;
    unit.hp = definition->hp;
    unit.shield = 0;
    ed_clear(&unit.debuffs);

    unit.atk_bonus = 0;
    unit.armor = 0;
    unit.regen = 0;
    unit.riposte = 0;
    unit.whisper = 0;

    unit.ability_active = 0;
    unit.ability_disabled = 0;
    unit.ability_used = 0;
    unit.stunned = 0;
    unit.forced_defend = 0;
    unit.phased = 0;
    unit.split_left = definition->split_count;
    unit.phase = 0;
    unit.elite = elite;

    unit.action = ACTION_ATTACK;
    enemy_brain_init(&unit.brain);
    choose_action(battle, &unit);

    return unit;
}

void battle_start_encounter(Battle *battle, Player *player, Rng *rng,
                            const Encounter *encounter, int elite)
{
    battle->player = player;
    battle->rng = rng;
    battle->enemy_count = 0;
    battle->target = 0;

    battle->player_shield = 0;
    pd_clear(&battle->debuffs);

    battle->counter_ready = 0;
    battle->guard_halve = 0;
    battle->mark_double_ready = 0;
    battle->mark_guard_ready = 0;
    battle->guess_intent = -1;
    battle->guess_enemy = NO_TARGET;
    battle->locked_mask = 0;
    battle->loadout = NULL;
    battle->loadout_count = 0;

    battle->ability_active = 0;
    battle->ability_skip_tick = 0;
    battle->ability_used = 0;

    battle->overcharge = 0;
    battle->next_skill_bonus = 0;
    battle->thorns = 0;
    battle->shield_persist = 0;
    battle->last_damage = 0;
    battle->last_shield = 0;
    battle->extra_actions = 0;
    battle->rising_bonus = 0;
    battle->turn = 1;

    if (encounter == NULL)
    {
        return;
    }

    for (int i = 0; i < encounter->count && i < ENCOUNTER_MAX; i++)
    {
        (void)battle_add_enemy(battle, encounter->ids[i], elite);
    }
}

void battle_start(Battle *battle, Player *player, Rng *rng, int enemy_id, int elite)
{
    Encounter one;

    one.count = 1;
    one.ids[0] = enemy_id;

    battle_start_encounter(battle, player, rng, &one, elite);
}

void battle_set_loadout(Battle *battle, const SkillId loadout[], int count)
{
    battle->loadout = loadout;
    battle->loadout_count = count;
    battle->locked_mask = 0;
}

int battle_skill_locked(const Battle *battle, int slot)
{
    if (slot < 0 || slot >= 64)
    {
        return 0;
    }

    return (battle->locked_mask & (1UL << (unsigned int)slot)) != 0;
}

int battle_add_enemy(Battle *battle, int enemy_id, int elite)
{
    if (battle->enemy_count >= MAX_ENEMIES)
    {
        return -1;
    }

    battle->enemies[battle->enemy_count] = make_enemy(battle, enemy_id, elite);
    return battle->enemy_count++;
}

void battle_select_target(Battle *battle, int index)
{
    if (index >= 0 && index < battle->enemy_count && battle->enemies[index].hp > 0)
    {
        battle->target = index;
    }
}

int battle_target_index(const Battle *battle)
{
    if (battle->target >= 0 && battle->target < battle->enemy_count &&
        battle->enemies[battle->target].hp > 0)
    {
        return battle->target;
    }

    for (int i = 0; i < battle->enemy_count; i++)
    {
        if (battle->enemies[i].hp > 0)
        {
            return i;
        }
    }

    return NO_TARGET;
}

int battle_alive_count(const Battle *battle)
{
    int alive = 0;

    for (int i = 0; i < battle->enemy_count; i++)
    {
        if (battle->enemies[i].hp > 0)
        {
            alive++;
        }
    }

    return alive;
}

/* Picks `count` different carried skills and locks them for the player's next
 * action. Returns how many were locked. */
static int lock_player_skills(Battle *battle, int count)
{
    int locked = 0;

    if (battle->loadout_count <= 0)
    {
        return 0;
    }
    if (count > battle->loadout_count)
    {
        count = battle->loadout_count;
    }

    while (locked < count)
    {
        int slot = rng_range(battle->rng, 0, battle->loadout_count - 1);

        if ((battle->locked_mask & (1u << (unsigned int)slot)) == 0)
        {
            battle->locked_mask |= 1u << (unsigned int)slot;
            locked++;
        }
    }

    return locked;
}

/* Cold Read settles when the enemy has picked its next action, so the guess is
 * made without seeing it. Returns 1 and pays the marks when it was right. */
static int resolve_guess(Battle *battle, int index)
{
    int hit = 0;

    if (battle->guess_intent < 0 || battle->guess_enemy != index)
    {
        return 0;
    }

    if (battle->enemies[index].intent == (Intent)battle->guess_intent)
    {
        ed_add(&battle->enemies[index].debuffs, ED_MARK, MARK_GUESS_REWARD);
        hit = 1;
    }

    battle->guess_intent = -1;
    battle->guess_enemy = NO_TARGET;

    return hit;
}

void battle_set_guess(Battle *battle, Intent intent)
{
    int target = battle_target_index(battle);

    if (target == NO_TARGET)
    {
        return;
    }

    battle->guess_intent = (int)intent;
    battle->guess_enemy = target;
}

/* ------------------------------------------------------- skill resolution */

static void hit_enemy(Battle *battle, EnemyUnit *enemy, int *damage, int piercing,
                      int *health_lost);

static int missing_hp(const Battle *battle)
{
    return battle->player->stats.max_hp - battle->player->stats.hp;
}

static int skill_has(const SkillDef *def, SkillEffectKind kind)
{
    for (int i = 0; i < def->effect_count; i++)
    {
        if (def->effects[i].kind == kind)
        {
            return 1;
        }
    }

    return 0;
}

int skill_has_effect(const SkillDef *def, SkillEffectKind kind)
{
    return skill_has(def, kind);
}

static int condition_met(Battle *battle, const EnemyUnit *enemy,
                         SkillCondition condition)
{
    switch (condition)
    {
        case COND_NONE:
            return 1;
        case COND_TARGET_VULNERABLE:
            return enemy != NULL && ed_get(&enemy->debuffs, ED_VULNERABLE) > 0;
        case COND_TARGET_MARKED:
            return enemy != NULL && ed_get(&enemy->debuffs, ED_MARK) > 0;
        case COND_TARGET_ATTACKING:
            return enemy != NULL && enemy->intent == INTENT_ATTACK;
        case COND_PLAYER_SHIELD_10:
            return battle->player_shield >= 10;
        default:
            return 0;
    }
}

/* One-shot damage modifiers are consumed once per skill, even for AoE. */
typedef struct
{
    int double_all;
    int add;
    int sub;
} DamageMods;

static DamageMods take_damage_mods(Battle *battle, int is_attack)
{
    DamageMods mods;

    mods.double_all = 0;
    mods.add = 0;
    mods.sub = 0;

    if (battle->next_skill_bonus > 0)
    {
        mods.add += battle->next_skill_bonus;
        battle->next_skill_bonus = 0;
    }
    if (is_attack && pd_get(&battle->debuffs, PD_SCREECH) > 0)
    {
        mods.sub += 3;
        pd_set(&battle->debuffs, PD_SCREECH, 0);
    }
    if (pd_get(&battle->debuffs, PD_ADHESION) > 0)
    {
        mods.sub += 4;
        pd_set(&battle->debuffs, PD_ADHESION, 0);
    }

    return mods;
}

static int finalize_damage(Battle *battle, EnemyUnit *enemy, int base,
                           DamageMods mods)
{
    int out = base + mods.add;

    if (mods.double_all)
    {
        out *= 2;
    }
    if (ed_get(&enemy->debuffs, ED_VULNERABLE) > 0)
    {
        out = out * VULNERABLE_PCT / 100;
    }
    if (pd_get(&battle->debuffs, PD_WEAK) > 0)
    {
        out = out * WEAK_PCT / 100;
    }

    out -= 2 * pd_get(&battle->debuffs, PD_MIRE);
    out -= mods.sub;

    if (out < 1)
    {
        out = 1;
    }

    return out;
}

/* Shield gains are reduced by sunder and frostbite. */
static int gain_shield(Battle *battle, int amount)
{
    int loss = 3 * pd_get(&battle->debuffs, PD_SUNDER)
             + 1 * pd_get(&battle->debuffs, PD_FROSTBITE);
    int gained = amount - loss;

    if (gained < 0)
    {
        gained = 0;
    }

    battle->player_shield += gained;
    return gained;
}

/* Retribution / bone spur bite whenever the player uses a skill. */
static void tick_skill_use(Battle *battle)
{
    int loss = 2 * pd_get(&battle->debuffs, PD_RETRIBUTION)
             + 2 * pd_get(&battle->debuffs, PD_BONE_SPUR);

    if (loss <= 0)
    {
        return;
    }

    battle->player->stats.hp -= loss;
    if (battle->player->stats.hp < 0)
    {
        battle->player->stats.hp = 0;
    }
}

static void apply_debuff_effect(Battle *battle, const SkillEffect *effect,
                                EnemyUnit *primary)
{
    int met_primary = condition_met(battle, primary, effect->condition);

    if (effect->target == TARGET_ALL)
    {
        for (int i = 0; i < battle->enemy_count; i++)
        {
            EnemyUnit *enemy = &battle->enemies[i];
            int met;
            int stacks;

            if (enemy->hp <= 0)
            {
                continue;
            }

            met = effect->per_enemy_condition
                      ? condition_met(battle, enemy, effect->condition)
                      : met_primary;

            if (effect->condition == COND_NONE)
            {
                stacks = effect->value;
            }
            else
            {
                stacks = met ? (effect->value2 > 0 ? effect->value2 : effect->value)
                             : effect->value;
            }

            if (stacks > 0)
            {
                ed_add(&enemy->debuffs, effect->debuff, stacks);
            }
        }
        return;
    }

    if (primary == NULL)
    {
        return;
    }

    if (effect->condition == COND_NONE)
    {
        if (effect->value > 0)
        {
            ed_add(&primary->debuffs, effect->debuff, effect->value);
        }
    }
    else
    {
        int stacks = met_primary
                         ? (effect->value2 > 0 ? effect->value2 : effect->value)
                         : effect->value;

        if (stacks > 0)
        {
            ed_add(&primary->debuffs, effect->debuff, stacks);
        }
    }
}

static SkillResult resolve_ability(Battle *battle, const SkillDef *def,
                                   SkillId id, SkillResult result)
{
    int target_index = battle_target_index(battle);
    EnemyUnit *target = (target_index == NO_TARGET) ? NULL : &battle->enemies[target_index];
    EnemyUnit *primary = target;

    if (battle->ability_used & (1ULL << (unsigned int)id))
    {
        result.refused = 1;
        return result;
    }
    if (skill_has(def, SE_NULLIFY) && target == NULL)
    {
        result.refused = 1;
        return result;
    }

    battle->ability_used |= 1ULL << (unsigned int)id;

    for (int i = 0; i < def->effect_count; i++)
    {
        const SkillEffect *effect = &def->effects[i];

        switch (effect->kind)
        {
            case SE_NULLIFY:
                if (target != NULL)
                {
                    target->stunned = 1;
                    result.nullified = 1;
                }
                break;

            case SE_PASSIVE_VULN:
                battle->ability_active = 1;
                battle->ability_skip_tick = 1;
                break;

            case SE_ARM_OVERCHARGE:
                battle->overcharge = 1;
                break;

            case SE_REPEAT_LAST:
                if (battle->last_damage > 0 && target != NULL)
                {
                    result.damage = battle->last_damage;
                    (void)combat_apply_damage(&target->hp, &target->shield,
                                              battle->last_damage, 0);
                }
                if (battle->last_shield > 0)
                {
                    result.shield = gain_shield(battle, battle->last_shield);
                }
                break;

            case SE_APPLY_DEBUFF:
                apply_debuff_effect(battle, effect, primary);
                break;

            default:
                break;
        }
    }

    pd_decay(&battle->debuffs);
    battle->locked_mask = 0;
    pd_set(&battle->debuffs, PD_LOCK, 0);
    battle->last_damage = result.damage;
    battle->last_shield = result.shield;

    return result;
}

SkillResult battle_use_skill(Battle *battle, SkillId id)
{
    const SkillDef *def = skill_def(id);
    SkillResult result;
    int target_index = battle_target_index(battle);
    EnemyUnit *target = (target_index == NO_TARGET) ? NULL : &battle->enemies[target_index];
    DamageMods mods;
    int counter_bonus = 0;
    int health_lost = 0;
    int has_damage = 0;
    int damage = 0;
    int double_hit = 0;
    int overcharged = 0;
    int consume_stacks = 0;
    int i;

    result.damage = 0;
    result.shield = 0;
    result.bonus = 0;
    result.piercing = skill_has(def, SE_PIERCE);
    result.refused = 0;
    result.nullified = 0;

    if (def->kind == SKILL_KIND_ABILITY)
    {
        return resolve_ability(battle, def, id, result);
    }

    if (target == NULL)
    {
        result.refused = 1;
        return result;
    }

    /* Hard costs and blocking effects are paid before anything else. */
    for (i = 0; i < def->effect_count; i++)
    {
        const SkillEffect *effect = &def->effects[i];

        if (effect->kind == SE_COST_DEBUFF)
        {
            if (ed_get(&target->debuffs, effect->debuff) < effect->value)
            {
                result.refused = 1;
                return result;
            }
            ed_set(&target->debuffs, effect->debuff,
                   ed_get(&target->debuffs, effect->debuff) - effect->value);
        }
        else if (effect->kind == SE_BLOCK_NEXT_HIT)
        {
            battle->mark_guard_ready = 1;
        }
    }

    /* Loaded Strike: cash in the armed double or spend a mark to arm it. */
    for (i = 0; i < def->effect_count; i++)
    {
        if (def->effects[i].kind != SE_ARM_DOUBLE)
        {
            continue;
        }
        if (battle->mark_double_ready)
        {
            double_hit = 1;
            battle->mark_double_ready = 0;
        }
        else if (ed_get(&target->debuffs, ED_MARK) > 0)
        {
            ed_set(&target->debuffs, ED_MARK,
                   ed_get(&target->debuffs, ED_MARK) - 1);
            battle->mark_double_ready = 1;
        }
    }

    /* Counter Stance pays out on this skill if the enemy is about to attack. */
    if (battle->counter_ready)
    {
        if (target->intent == INTENT_ATTACK)
        {
            counter_bonus = COUNTER_BONUS;
        }
        battle->counter_ready = 0;
    }

    /* Base damage sources. */
    for (i = 0; i < def->effect_count; i++)
    {
        const SkillEffect *effect = &def->effects[i];

        switch (effect->kind)
        {
            case SE_DAMAGE:
                if (!has_damage)
                {
                    int base = effect->value;

                    if (condition_met(battle, target, effect->condition) &&
                        effect->value2 > 0)
                    {
                        base = effect->value2;
                    }
                    damage = base;
                    has_damage = 1;
                }
                break;

            case SE_RISING:
                damage = effect->value + battle->rising_bonus;
                battle->rising_bonus += effect->value;
                has_damage = 1;
                break;

            case SE_DAMAGE_PER_STACK:
                damage += effect->value * ed_get(&target->debuffs, effect->debuff);
                has_damage = 1;
                break;

            case SE_CONSUME_STACKS:
                damage = effect->value * ed_get(&target->debuffs, effect->debuff);
                consume_stacks = 1;
                has_damage = 1;
                break;

            case SE_DAMAGE_FROM_SHIELD:
                damage = battle->player_shield;
                battle->player_shield = 0;
                has_damage = 1;
                break;

            case SE_BLOOD_DAMAGE:
                damage = missing_hp(battle);
                has_damage = 1;
                break;

            case SE_REPEAT_LAST:
                damage = battle->last_damage;
                has_damage = damage > 0;
                break;

            default:
                break;
        }
    }

    if (double_hit)
    {
        damage *= 2;
    }
    overcharged = battle->overcharge;
    battle->overcharge = 0;
    mods = take_damage_mods(battle, def->kind == SKILL_KIND_ATTACK);
    mods.double_all = overcharged;

    if (has_damage && damage > 0)
    {
        int final = finalize_damage(battle, target, damage, mods);
        int hit = final;

        if (counter_bonus > 0)
        {
            hit += counter_bonus;
        }
        health_lost = 0;
        hit_enemy(battle, target, &hit, result.piercing, &health_lost);
        result.damage = hit;
        result.bonus = counter_bonus;
    }

    /* Consume-the-stacks skills clear them after the hit so the vulnerable
     * bonus still applies to this attack. */
    if (consume_stacks)
    {
        ed_set(&target->debuffs, ED_VULNERABLE, 0);
    }

    /* AoE damage effects hit every living enemy. */
    for (i = 0; i < def->effect_count; i++)
    {
        const SkillEffect *effect = &def->effects[i];

        if (effect->kind != SE_AOE_DAMAGE)
        {
            continue;
        }

        for (int e = 0; e < battle->enemy_count; e++)
        {
            EnemyUnit *enemy = &battle->enemies[e];
            int one = effect->value;

            if (enemy->hp <= 0)
            {
                continue;
            }
            if (condition_met(battle, enemy, effect->condition) && effect->value2 > 0)
            {
                one += effect->value2;
            }

            int lost = 0;

            one = finalize_damage(battle, enemy, one, mods);
            hit_enemy(battle, enemy, &one, result.piercing, &lost);
            health_lost += lost;
            result.damage += one;
        }
    }

    /* Shields. */
    for (i = 0; i < def->effect_count; i++)
    {
        const SkillEffect *effect = &def->effects[i];

        switch (effect->kind)
        {
            case SE_SHIELD:
                result.shield += gain_shield(battle, effect->value * (overcharged ? 2 : 1));
                break;
            case SE_SHIELD_FROM_DAMAGE:
                result.shield += gain_shield(battle, health_lost * (overcharged ? 2 : 1));
                break;
            case SE_BLOOD_SHIELD:
                result.shield += gain_shield(battle, missing_hp(battle) * (overcharged ? 2 : 1));
                break;
            default:
                break;
        }
    }

    /* Debuffs, flags and lingering effects. */
    for (i = 0; i < def->effect_count; i++)
    {
        const SkillEffect *effect = &def->effects[i];

        switch (effect->kind)
        {
            case SE_APPLY_DEBUFF:
                apply_debuff_effect(battle, effect, target);
                break;

            case SE_MARK_IF_DEBUFFED:
                if (ed_has_debuff(&target->debuffs))
                {
                    ed_add(&target->debuffs, ED_MARK, effect->value);
                }
                break;

            case SE_SPEND_DEBUFF:
                if (ed_get(&target->debuffs, effect->debuff) > 0)
                {
                    ed_set(&target->debuffs, effect->debuff,
                           ed_get(&target->debuffs, effect->debuff) - effect->value);
                }
                break;

            case SE_ARM_COUNTER:
                battle->counter_ready = 1;
                break;
            case SE_GUARD_HALVE:
                if (ed_get(&target->debuffs, ED_VULNERABLE) > 0)
                {
                    battle->guard_halve = 1;
                }
                break;
            case SE_THORNS:
                battle->thorns = effect->value;
                break;
            case SE_SHIELD_PERSIST:
                battle->shield_persist = 1;
                break;
            case SE_FORCE_DEFEND:
                target->forced_defend = 1;
                break;
            case SE_SEAL_ABILITY:
                target->ability_disabled = 2;
                break;
            case SE_NEXT_SKILL_BONUS:
                battle->next_skill_bonus += effect->value;
                break;
            default:
                break;
        }
    }

    tick_skill_use(battle);

    pd_decay(&battle->debuffs);
    battle->locked_mask = 0;
    pd_set(&battle->debuffs, PD_LOCK, 0);
    battle->last_damage = result.damage;
    battle->last_shield = result.shield;

    return result;
}

int battle_use_potion(Battle *battle, Potion potion)
{
    int target = battle_target_index(battle);
    int amount = potion_amount(&potion);

    switch (potion.effect)
    {
        case PE_SHIELD:
            (void)gain_shield(battle, amount);
            return 1;

        case PE_DAMAGE:
        {
            EnemyUnit *enemy;
            int damage = amount;

            if (target == NO_TARGET)
            {
                return 0;
            }

            enemy = &battle->enemies[target];
            if (ed_get(&enemy->debuffs, ED_VULNERABLE) > 0)
            {
                damage = damage * VULNERABLE_PCT / 100;
            }
            (void)combat_apply_damage(&enemy->hp, &enemy->shield, damage, 0);
            return 1;
        }

        case PE_VULNERABLE:
            if (target == NO_TARGET)
            {
                return 0;
            }
            ed_add(&battle->enemies[target].debuffs, ED_VULNERABLE, amount);
            return 1;

        case PE_WEAK:
            if (target == NO_TARGET)
            {
                return 0;
            }
            ed_add(&battle->enemies[target].debuffs, ED_WEAK, amount);
            return 1;

        case PE_MARK:
            if (target == NO_TARGET)
            {
                return 0;
            }
            ed_add(&battle->enemies[target].debuffs, ED_MARK, amount);
            return 1;

        case PE_CLEANSE:
            battle->locked_mask = 0;
            for (int i = 0; i < PD_COUNT; i++)
            {
                int stacks = pd_get(&battle->debuffs, (PlayerDebuff)i);

                if (stacks <= 0)
                {
                    continue;
                }
                if (amount >= 99)
                {
                    pd_set(&battle->debuffs, (PlayerDebuff)i, 0);
                }
                else
                {
                    pd_set(&battle->debuffs, (PlayerDebuff)i, stacks - amount);
                }
            }
            return 1;

        case PE_THORN:
            battle->thorns += amount;
            return 1;

        case PE_FOCUS:
            battle->next_skill_bonus += amount;
            return 1;

        case PE_HEAL:
            battle->player->stats.hp += amount;
            if (battle->player->stats.hp > battle->player->stats.max_hp)
            {
                battle->player->stats.hp = battle->player->stats.max_hp;
            }
            return 1;

        case PE_SMOKE:
            if (target == NO_TARGET)
            {
                return 0;
            }
            battle->enemies[target].forced_defend = 1;
            return 1;

        case PE_EXTRA_ACTION:
            battle->extra_actions += 1;
            return 1;

        case PE_DOUBLE_DEBUFFS:
            if (target == NO_TARGET)
            {
                return 0;
            }
            for (int i = 0; i < ED_COUNT; i++)
            {
                int stacks = ed_get(&battle->enemies[target].debuffs, (EnemyDebuff)i);

                if (stacks > 0)
                {
                    ed_set(&battle->enemies[target].debuffs, (EnemyDebuff)i, stacks * 2);
                }
            }
            return 1;

        case PE_REFRESH:
            battle->ability_used = 0;
            return 1;

        default:
            return 0;
    }
}

static int roll_attack(Battle *battle, const Enemy *definition, const EnemyUnit *unit)
{
    int base = definition->attack.low;

    if (definition->attack.kind == ATTACK_RANGE &&
        definition->attack.high > 0 &&
        rng_chance(battle->rng, definition->attack.high_chance))
    {
        base = definition->attack.high;
    }

    return base + unit->atk_bonus;
}

static void hit_enemy(Battle *battle, EnemyUnit *enemy, int *damage, int piercing,
                      int *health_lost)
{
    int amount = *damage;

    if (enemy->phased)
    {
        *damage = 0;
        *health_lost = 0;
        return;
    }

    amount -= enemy->armor;
    if (amount < 1)
    {
        amount = 1;
    }

    *damage = amount;
    *health_lost = combat_apply_damage(&enemy->hp, &enemy->shield, amount, piercing);

    if (*health_lost > 0 && enemy->riposte > 0)
    {
        battle->player->stats.hp -= enemy->riposte;
        if (battle->player->stats.hp < 0)
        {
            battle->player->stats.hp = 0;
        }
    }
}

static int apply_themed_debuff(Battle *battle, const Enemy *definition, int stacks,
                               int *out_id)
{
    if (definition->debuff == PD_NONE || stacks <= 0)
    {
        return 0;
    }

    if (definition->debuff == PD_LOCK)
    {
        int locked = lock_player_skills(battle, stacks);

        pd_add(&battle->debuffs, PD_LOCK, locked);
        if (out_id != NULL)
        {
            *out_id = (int)PD_LOCK;
        }
        return locked;
    }

    pd_add(&battle->debuffs, definition->debuff, stacks);
    if (out_id != NULL)
    {
        *out_id = (int)definition->debuff;
    }
    return 0;
}

static void try_attach(Battle *battle, const Enemy *definition, const EnemyUnit *unit,
                       EnemyTurnResult *result)
{
    int chance;
    PlayerDebuff id;

    if (definition->random_debuff_count <= 0)
    {
        return;
    }

    chance = definition->attach_debuff_chance + 20 * unit->whisper;
    if (chance > 100)
    {
        chance = 100;
    }
    if (!rng_chance(battle->rng, chance))
    {
        return;
    }

    id = definition->random_debuff_pool[
        rng_range(battle->rng, 0, definition->random_debuff_count - 1)];
    pd_add(&battle->debuffs, id, 1);
    result->debuff_id = (int)id;
}

static void apply_buff(EnemyUnit *enemy, EnemyBuff buff)
{
    switch (buff)
    {
        case EB_ATK:
            enemy->atk_bonus += 2;
            break;
        case EB_ARMOR:
            enemy->armor += 2;
            break;
        case EB_REGEN:
            enemy->regen += 2;
            break;
        case EB_RIPOSTE:
            enemy->riposte += 3;
            break;
        case EB_WHISPER:
            enemy->whisper += 1;
            break;
        default:
            break;
    }
}

static void purify_self(EnemyUnit *enemy, int amount)
{
    int left = amount;

    for (int id = 0; id < ED_COUNT && left > 0; id++)
    {
        int stacks = ed_get(&enemy->debuffs, (EnemyDebuff)id);
        int take = (stacks < left) ? stacks : left;

        if (take > 0)
        {
            ed_set(&enemy->debuffs, (EnemyDebuff)id, stacks - take);
            left -= take;
        }
    }
}

static int try_split(Battle *battle, int index)
{
    EnemyUnit *unit = &battle->enemies[index];
    const Enemy *definition = enemy_get(unit->enemy_id);
    EnemyUnit child;

    if (definition->split_count <= 0 || unit->split_left <= 0 ||
        battle->enemy_count >= MAX_ENEMIES)
    {
        return 0;
    }
    if ((long long)unit->hp * 2 > (long long)unit->max_hp)
    {
        return 0;
    }

    unit->max_hp /= 2;
    if (unit->max_hp < 1)
    {
        unit->max_hp = 1;
    }
    unit->hp /= 2;
    if (unit->hp < 1)
    {
        unit->hp = 1;
    }
    unit->split_left -= 1;

    child = *unit;
    child.shield = 0;
    ed_clear(&child.debuffs);
    battle->enemies[battle->enemy_count++] = child;

    return 1;
}

static void enemy_use_ability(Battle *battle, EnemyUnit *enemy,
                              const Enemy *definition, EnemyTurnResult *result)
{
    switch (definition->ability)
    {
        case EA_FORTIFY:
            if (!enemy->ability_used)
            {
                enemy->ability_used = 1;
                enemy->ability_active = 1;
                enemy->max_hp += definition->ability_value;
                enemy->hp += definition->ability_value2;
                if (enemy->hp > enemy->max_hp)
                {
                    enemy->hp = enemy->max_hp;
                }
                enemy->atk_bonus += definition->ability_value2;
                result->buff = 1;
            }
            break;

        case EA_RANDOM_BUFF:
        {
            int pick;
            EnemyBuff buff;

            enemy->ability_active = 1;
            if (definition->random_buff_count <= 0)
            {
                break;
            }
            pick = rng_range(battle->rng, 0, definition->random_buff_count - 1);
            buff = definition->random_buff_pool[pick];
            apply_buff(enemy, buff);
            result->random_buff = (int)buff;
            result->buff = 1;
            break;
        }

        case EA_ALLY_SHIELD:
            enemy->ability_active = 1;
            for (int i = 0; i < battle->enemy_count; i++)
            {
                if (i == (int)(enemy - battle->enemies) || battle->enemies[i].hp <= 0)
                {
                    continue;
                }
                battle->enemies[i].shield += definition->ability_value;
            }
            enemy->shield += definition->ability_value2;
            result->shield = definition->ability_value2;
            result->buff = 1;
            break;

        case EA_LOCK:
            enemy->ability_active = 1;
            result->locked = apply_themed_debuff(battle, definition,
                                                 definition->ability_value,
                                                 &result->debuff_id);
            result->buff = 1;
            break;

        case EA_VULN_AURA:
            enemy->ability_active = 1;
            pd_add(&battle->debuffs, PD_VULNERABLE, definition->ability_value);
            result->debuff_id = (int)PD_VULNERABLE;
            result->buff = 1;
            break;

        case EA_PHASE:
            enemy->ability_active = 1;
            enemy->phased = 1;
            result->phased = 1;
            break;

        case EA_PURIFY:
            enemy->ability_active = 1;
            purify_self(enemy, definition->ability_value);
            result->buff = 1;
            break;

        default:
            enemy->ability_active = 1;
            if (definition->ability == EA_ARMOR)
            {
                enemy->armor = definition->ability_value;
            }
            else if (definition->ability == EA_REGEN)
            {
                enemy->regen = definition->ability_value;
            }
            else if (definition->ability == EA_RIPOSTE)
            {
                enemy->riposte = definition->ability_value;
            }
            result->buff = 1;
            break;
    }
}

static void player_turn_tick(Battle *battle)
{
    int direct = 2 * pd_get(&battle->debuffs, PD_GNAW)
               + 2 * pd_get(&battle->debuffs, PD_BLEED)
               + 1 * pd_get(&battle->debuffs, PD_FROSTBITE);
    int haunting = 2 * pd_get(&battle->debuffs, PD_HAUNT);

    if (direct > 0)
    {
        (void)combat_apply_damage(&battle->player->stats.hp,
                                  &battle->player_shield, direct, 0);
    }
    if (haunting > 0)
    {
        battle->player->stats.hp -= haunting;
        if (battle->player->stats.hp < 0)
        {
            battle->player->stats.hp = 0;
        }
    }
}

int battle_enemy_turns(Battle *battle, EnemyTurnResult out[], int max)
{
    int written = 0;
    int count = battle->enemy_count;

    for (int i = 0; i < count && written < max; i++)
    {
        EnemyUnit *enemy = &battle->enemies[i];
        const Enemy *definition = enemy_get(enemy->enemy_id);
        EnemyTurnResult result;

        if (enemy->hp <= 0)
        {
            continue;
        }

        result.enemy_index = i;
        result.action = enemy->action;
        result.damage = 0;
        result.shield = 0;
        result.buff = 0;
        result.debuff = 0;
        result.stunned = 0;
        result.blocked = 0;
        result.guess_hit = 0;
        result.locked = 0;
        result.healed = 0;
        result.phased = 0;
        result.split = 0;
        result.random_buff = -1;
        result.debuff_id = -1;

        if (enemy->forced_defend)
        {
            enemy->forced_defend = 0;
            enemy->action = ACTION_DEFEND;
            enemy->intent = INTENT_DEFEND;
        }
        if (enemy->phased)
        {
            enemy->phased = 0;
        }
        if (enemy->regen > 0)
        {
            int before = enemy->hp;

            enemy->hp += enemy->regen;
            if (enemy->hp > enemy->max_hp)
            {
                enemy->hp = enemy->max_hp;
            }
            result.healed = enemy->hp - before;
        }

        if (enemy->ability_active)
        {
            if (definition->ability == EA_ATK_GROWTH)
            {
                enemy->atk_bonus += definition->ability_value;
            }
            else if (definition->ability == EA_VULN_AURA)
            {
                pd_add(&battle->debuffs, PD_VULNERABLE, definition->ability_value);
                result.debuff_id = (int)PD_VULNERABLE;
            }
            else if (definition->ability == EA_PURIFY)
            {
                purify_self(enemy, definition->ability_value);
            }
        }

        if (try_split(battle, i))
        {
            result.split = 1;
        }

        /* A sealed ability cannot fire even if it was queued before the seal. */
        if (enemy->action == ACTION_ABILITY && enemy->ability_disabled > 0)
        {
            enemy->action = ACTION_ATTACK;
            enemy->intent = INTENT_ATTACK;
        }

        result.action = enemy->action;

        if (enemy->stunned)
        {
            enemy->stunned = 0;
            result.stunned = 1;
            choose_action(battle, enemy);
            result.guess_hit = resolve_guess(battle, i);
            out[written++] = result;
            continue;
        }

        switch (enemy->action)
        {
            case ACTION_ATTACK:
            {
                int hits = (definition->ability == EA_DOUBLE_STRIKE &&
                            enemy->ability_active) ? 2 : 1;

                for (int h = 0; h < hits; h++)
                {
                    int damage = roll_attack(battle, definition, enemy);

                    if (ed_get(&enemy->debuffs, ED_WEAK) > 0)
                    {
                        damage = damage * WEAK_PCT / 100;
                    }
                    if (pd_get(&battle->debuffs, PD_VULNERABLE) > 0)
                    {
                        damage = damage * VULNERABLE_PCT / 100;
                    }
                    damage += 2 * pd_get(&battle->debuffs, PD_PLAGUE);

                    if (battle->mark_guard_ready)
                    {
                        battle->mark_guard_ready = 0;
                        damage = 0;
                        result.blocked = 1;
                    }
                    else if (battle->guard_halve)
                    {
                        damage /= 2;
                    }

                    (void)combat_apply_damage(&battle->player->stats.hp,
                                              &battle->player_shield, damage, 0);
                    result.damage += damage;

                    if (battle->thorns > 0)
                    {
                        (void)combat_apply_damage(&enemy->hp, &enemy->shield,
                                                  battle->thorns, 0);
                    }
                }

                if (definition->ability == EA_ATTACK_DEBUFF)
                {
                    (void)apply_themed_debuff(battle, definition,
                                              definition->debuff_stacks,
                                              &result.debuff_id);
                }
                else
                {
                    try_attach(battle, definition, enemy, &result);
                }
                break;
            }

            case ACTION_DEFEND:
                enemy->shield += definition->defend_shield;
                result.shield = definition->defend_shield;

                if (definition->ability == EA_DEF_SCALE)
                {
                    enemy->atk_bonus += definition->ability_value;
                }
                try_attach(battle, definition, enemy, &result);
                break;

            case ACTION_DEBUFF:
            {
                int stacks = definition->debuff_stacks;

                if (definition->debuff == PD_NONE &&
                    definition->random_debuff_count > 0)
                {
                    PlayerDebuff id = definition->random_debuff_pool[
                        rng_range(battle->rng, 0,
                                  definition->random_debuff_count - 1)];

                    pd_add(&battle->debuffs, id, 1);
                    result.debuff_id = (int)id;
                    result.debuff = 1;

                    if (definition->random_buff_count > 0)
                    {
                        EnemyBuff buff = definition->random_buff_pool[
                            rng_range(battle->rng, 0,
                                      definition->random_buff_count - 1)];

                        apply_buff(enemy, buff);
                        result.random_buff = (int)buff;
                    }
                    break;
                }

                if (definition->ability == EA_LOCK && enemy->ability_active)
                {
                    stacks = definition->ability_value;
                }
                result.locked = apply_themed_debuff(battle, definition, stacks,
                                                    &result.debuff_id);
                result.debuff = 1;
                break;
            }

            case ACTION_ABILITY:
            default:
                enemy_use_ability(battle, enemy, definition, &result);
                break;
        }

        if (enemy->ability_disabled > 0)
        {
            enemy->ability_disabled--;
        }

        choose_action(battle, enemy);
        result.guess_hit = resolve_guess(battle, i);
        out[written++] = result;
    }

    battle->turn++;

    if (battle->shield_persist)
    {
        battle->shield_persist = 0;
    }
    else
    {
        battle->player_shield = 0;
    }

    battle->guard_halve = 0;
    battle->thorns = 0;

    {
        int tick_ability = battle->ability_active;

        if (battle->ability_skip_tick)
        {
            battle->ability_skip_tick = 0;
            tick_ability = 0;
        }

        for (int i = 0; i < battle->enemy_count; i++)
        {
            if (battle->enemies[i].hp <= 0)
            {
                continue;
            }

            ed_decay(&battle->enemies[i].debuffs);
            if (tick_ability)
            {
                ed_add(&battle->enemies[i].debuffs, ED_VULNERABLE, 1);
            }
        }
    }

    player_turn_tick(battle);

    return written;
}

int battle_result(const Battle *battle)
{
    if (battle_alive_count(battle) == 0)
    {
        return 1;
    }
    if (battle->player->stats.hp <= 0)
    {
        return -1;
    }
    return 0;
}

const char *battle_enemy_name(const Battle *battle, int index)
{
    if (index < 0 || index >= battle->enemy_count)
    {
        return "enemy";
    }
    return enemy_get(battle->enemies[index].enemy_id)->name;
}

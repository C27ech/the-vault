#include <stdio.h>
#include <string.h>

#include "battle.h"
#include "enemies.h"
#include "game.h"
#include "i18n.h"
#include "ui.h"
#include "version.h"

#define MAP_BUFFER 4096

static void prompt_slot(Game *game, SkillId chosen);

/* -------------------------------------------------------------- language */

static AppState do_language_select(Game *game)
{
    int choice = 0;
    int read;

    (void)game;
    ui_rule();
    i18n_printf("THE VAULT v%s\n", THE_VAULT_VERSION);
    i18n_printf("Choose a language / 选择语言\n");
    i18n_printf("  1. English\n");
    i18n_printf("  2. 中文\n");

    read = ui_read_int("> ", &choice);
    if (read < 0)
    {
        return STATE_EXIT;
    }
    if (choice == 1)
    {
        i18n_set_language(LANGUAGE_EN);
        return STATE_MAIN_MENU;
    }
    if (choice == 2)
    {
        i18n_set_language(LANGUAGE_ZH);
        return STATE_MAIN_MENU;
    }

    i18n_printf("Please type 1 or 2. / 请输入 1 或 2。\n");
    return STATE_LANGUAGE;
}

/* ---------------------------------------------------------------- battle */


static void start_battle(Game *game, const Encounter *encounter, int elite)
{
    int i;

    battle_start_encounter(&game->battle, &game->player, &game->rng, encounter, elite);
    battle_set_loadout(&game->battle, game->loadout, game->loadout_count);
    game->state = STATE_BATTLE;

    for (i = 0; i < game->battle.enemy_count; i++)
    {
        int id = game->battle.enemies[i].enemy_id;

        i18n_printf("\n%s%s appears! (HP %d)\n", elite ? i18n_text("Elite ") : "",
               i18n_text(battle_enemy_name(&game->battle, i)), game->battle.enemies[i].hp);
        i18n_printf("It intends to: %s\n", i18n_text(intent_name(game->battle.enemies[i].intent)));

        if (bestiary_is_known(&game->bestiary, id))
        {
            i18n_printf("Monster log: you have met this one before.\n");
        }
    }
}

static void drop_potion(Game *game, int elite)
{
    PotionTier tier = POTION_NORMAL;
    Potion potion;

    if (elite)
    {
        /* Elites always pay out, and half the time it is the better bottle. */
        if (rng_chance(&game->rng, 50))
        {
            tier = POTION_RARE;
        }
    }
    else
    {
        if (!rng_chance(&game->rng, 40))
        {
            return;
        }
        if (rng_chance(&game->rng, 20))
        {
            tier = POTION_RARE;
        }
    }

    potion = potion_random(&game->rng, tier);
    (void)potions_add(&game->potions, potion);
    i18n_printf("\nThe enemy dropped a %s.\n", i18n_text(potion_name(&potion)));
}

static void finish_battle(Game *game, int won)
{
    int elite = 0;
    int i;

    for (i = 0; i < game->battle.enemy_count; i++)
    {
        bestiary_record(&game->bestiary, game->battle.enemies[i].enemy_id);
        if (game->battle.enemies[i].elite)
        {
            elite = 1;
        }
    }
    (void)bestiary_save(&game->bestiary, BESTIARY_FILE);

    if (won)
    {
        i18n_printf("\nThe room is clear.\n");
        game->battles_won++;

        if (map_current_type(&game->map) == NODE_BOSS)
        {
            game->state = STATE_VICTORY;
            return;
        }

        drop_potion(game, elite);
        game->state = STATE_REWARD;
        return;
    }

    game->state = STATE_GAME_OVER;
}

static void describe_skill(const SkillDef *def)
{
    int first = 1;

    for (int i = 0; i < def->effect_count; i++)
    {
        const SkillEffect *effect = &def->effects[i];
        const char *sep = first ? "" : i18n_text(", ");

        switch (effect->kind)
        {
            case SE_DAMAGE:
                i18n_printf("%s%d dmg", sep, effect->value);
                if (effect->value2 > 0)
                {
                    i18n_printf(" (%d if set up)", effect->value2);
                }
                break;
            case SE_AOE_DAMAGE:
                i18n_printf("%s%d dmg to all", sep, effect->value);
                break;
            case SE_RISING:
                i18n_printf("%s%d dmg, +%d per use", sep, effect->value, effect->value);
                break;
            case SE_DAMAGE_PER_STACK:
                i18n_printf("%s%d per %s", sep, effect->value, i18n_text(ed_name(effect->debuff)));
                break;
            case SE_CONSUME_STACKS:
                i18n_printf("%s%d per %s (consumes)", sep, effect->value,
                       i18n_text(ed_name(effect->debuff)));
                break;
            case SE_DAMAGE_FROM_SHIELD:
                i18n_printf("%sdamage = shield", sep);
                break;
            case SE_BLOOD_DAMAGE:
                i18n_printf("%sdamage = missing health", sep);
                break;
            case SE_REPEAT_LAST:
                i18n_printf("%srepeat last skill", sep);
                break;
            case SE_SHIELD:
                i18n_printf("%sshield %d", sep, effect->value);
                break;
            case SE_SHIELD_FROM_DAMAGE:
                i18n_printf("%sshield = damage dealt", sep);
                break;
            case SE_BLOOD_SHIELD:
                i18n_printf("%sshield = missing health", sep);
                break;
            case SE_APPLY_DEBUFF:
                i18n_printf("%s+%d %s", sep,
                       effect->value2 > 0 ? effect->value2 : effect->value,
                       i18n_text(ed_name(effect->debuff)));
                break;
            case SE_MARK_IF_DEBUFFED:
                i18n_printf("%s+%d marks if debuffed", sep, effect->value);
                break;
            case SE_ARM_DOUBLE:
                i18n_printf("%sspend a mark: next use doubles", sep);
                break;
            case SE_COST_DEBUFF:
                i18n_printf("%sspend %d %s", sep, effect->value,
                       i18n_text(ed_name(effect->debuff)));
                break;
            case SE_SPEND_DEBUFF:
                i18n_printf("%sspend %d %s", sep, effect->value,
                       i18n_text(ed_name(effect->debuff)));
                break;
            case SE_ARM_COUNTER:
                i18n_printf("%sarms counter", sep);
                break;
            case SE_GUESS_INTENT:
                i18n_printf("%sguess the next intent: +2 marks", sep);
                break;
            case SE_GUARD_HALVE:
                i18n_printf("%shalve damage if vulnerable", sep);
                break;
            case SE_NULLIFY:
                i18n_printf("%sskips target's action", sep);
                break;
            case SE_PASSIVE_VULN:
                i18n_printf("%s+1 vulnerable each turn", sep);
                break;
            case SE_BLOCK_NEXT_HIT:
                i18n_printf("%sblock the next hit", sep);
                break;
            case SE_THORNS:
                i18n_printf("%s%d thorns this turn", sep, effect->value);
                break;
            case SE_SHIELD_PERSIST:
                i18n_printf("%sshield persists", sep);
                break;
            case SE_FORCE_DEFEND:
                i18n_printf("%sforce a defend", sep);
                break;
            case SE_SEAL_ABILITY:
                i18n_printf("%sseal their ability", sep);
                break;
            case SE_NEXT_SKILL_BONUS:
                i18n_printf("%s+%d dmg next skill", sep, effect->value);
                break;
            case SE_ARM_OVERCHARGE:
                i18n_printf("%sdouble the next skill", sep);
                break;
            default:
                continue;
        }

        first = 0;
    }

    if (skill_has_effect(def, SE_PIERCE))
    {
        i18n_printf(" (pierce)");
    }

    if (first)
    {
        i18n_printf("no effect");
    }
}

static void show_battle(const Game *game)
{
    const Battle *battle = &game->battle;
    int target = battle_target_index(battle);

    ui_rule();

    for (int i = 0; i < battle->enemy_count; i++)
    {
        const EnemyUnit *enemy = &battle->enemies[i];

        i18n_printf("%c %d. %-14s", (i == target) ? '>' : ' ', i + 1,
               i18n_text(battle_enemy_name(battle, i)));

        if (enemy->hp <= 0)
        {
            i18n_printf("  defeated\n");
            continue;
        }

        i18n_printf("  HP %d/%d  shield %d  vuln %d  marks %d  weak %d  intent %s\n",
               enemy->hp, enemy->max_hp, enemy->shield,
               ed_get(&enemy->debuffs, ED_VULNERABLE),
               ed_get(&enemy->debuffs, ED_MARK),
               ed_get(&enemy->debuffs, ED_WEAK), i18n_text(intent_name(enemy->intent)));
    }

    i18n_printf("You   HP %d/%d  shield %d%s%s%s%s%s\n", battle->player->stats.hp,
           battle->player->stats.max_hp, battle->player_shield,
           battle->guard_halve ? i18n_text("  (guarded)") : "",
           battle->mark_guard_ready ? i18n_text("  (warded)") : "",
           battle->mark_double_ready ? i18n_text("  (loaded)") : "",
           battle->thorns > 0 ? i18n_text("  (thorns)") : "",
           battle->overcharge ? i18n_text("  (overcharged)") : "");

    {
        int shown = 0;

        i18n_printf("      debuffs: ");
        for (int d = 1; d < PD_COUNT; d++)
        {
            int stacks = pd_get(&battle->debuffs, (PlayerDebuff)d);

            if (stacks <= 0)
            {
                continue;
            }
            i18n_printf("%s%s %d", shown ? i18n_text(", ") : "", i18n_text(pd_name((PlayerDebuff)d)), stacks);
            shown = 1;
        }
        i18n_printf("%s\n", shown ? "" : i18n_text("none"));
    }

    for (int i = 0; i < game->loadout_count; i++)
    {
        const SkillDef *def = skill_def(game->loadout[i]);
        i18n_printf("  %d. %-15s [%c]  ", i + 1, i18n_text(def->name),
               def->kind == SKILL_KIND_ATTACK ? 'A'
               : (def->kind == SKILL_KIND_DEFENSE ? 'D' : 'P'));
        describe_skill(def);
        if (battle_skill_locked(battle, i))
        {
            i18n_printf("  (locked)");
        }
        i18n_printf("\n");
    }
    i18n_printf("  %d. Potions (%d)\n", game->loadout_count + 1, game->potions.count);
    i18n_printf("  0. Change target\n");
}

static AppState do_target_menu(Game *game)
{
    Battle *battle = &game->battle;
    int choice;
    int read;

    ui_rule();
    i18n_printf("Choose a target:\n");

    for (int i = 0; i < battle->enemy_count; i++)
    {
        if (battle->enemies[i].hp > 0)
        {
            i18n_printf("  %d. %s (HP %d)\n", i + 1, i18n_text(battle_enemy_name(battle, i)),
                   battle->enemies[i].hp);
        }
    }
    i18n_printf("  0. Back\n");

    read = ui_read_int("> ", &choice);
    if (read < 0)
    {
        return STATE_EXIT;
    }
    if (choice >= 1 && choice <= battle->enemy_count)
    {
        battle_select_target(battle, choice - 1);
    }

    return STATE_BATTLE;
}

static AppState do_potion_menu(Game *game)
{
    int choice;
    int read;

    ui_rule();
    i18n_printf("Potions - a free action, and you may drink as many as you like:\n");

    if (game->potions.count == 0)
    {
        i18n_printf("  (empty)\n");
    }

    for (int i = 0; i < game->potions.count; i++)
    {
        const Potion *potion = &game->potions.items[i];

        int amount = potion_amount(potion);

        i18n_printf("  %d. %-24s", i + 1, i18n_text(potion_name(potion)));
        if (amount > 0)
        {
            i18n_printf(" %d", amount);
        }
        i18n_printf("\n");
    }
    i18n_printf("  0. Back\n");

    read = ui_read_int("> ", &choice);
    if (read < 0)
    {
        return STATE_EXIT;
    }

    if (choice >= 1 && choice <= game->potions.count)
    {
        const Potion *potion = &game->potions.items[choice - 1];

        if (battle_use_potion(&game->battle, *potion))
        {
            i18n_printf("You use the %s.\n", i18n_text(potion_name(potion)));
            potions_remove_at(&game->potions, choice - 1);
        }
        else
        {
            i18n_printf("That potion has no target.\n");
        }
    }

    return STATE_BATTLE;
}

static int skill_references_mark(const SkillDef *def)
{
    for (int i = 0; i < def->effect_count; i++)
    {
        if (def->effects[i].debuff == ED_MARK)
        {
            return 1;
        }
    }

    return 0;
}

static AppState do_battle(Game *game)
{
    Battle *battle = &game->battle;
    int choice;
    int read;

    show_battle(game);

    read = ui_read_int("> ", &choice);

    if (read < 0)
    {
        return STATE_EXIT;
    }
    if (read == 0)
    {
        i18n_printf("Enter a number.\n");
        return STATE_BATTLE;
    }
    if (choice == 0)
    {
        return do_target_menu(game);
    }

    if (choice >= 1 && choice <= game->loadout_count)
    {
        SkillId used = game->loadout[choice - 1];
        const SkillDef *def = skill_def(used);
        int target = battle_target_index(battle);

        if (battle_skill_locked(battle, choice - 1))
        {
            i18n_printf("That skill is locked this turn.\n");
            return STATE_BATTLE;
        }

        SkillResult result = battle_use_skill(battle, used);

        if (result.refused)
        {
            i18n_printf("You do not have what this skill needs.\n");
            return STATE_BATTLE;
        }
        if (result.damage > 0)
        {
            i18n_printf("You deal %d damage%s.\n", result.damage,
                   result.piercing ? i18n_text(" (pierces shield)") : "");
        }
        if (result.bonus > 0)
        {
            i18n_printf("Counter bonus: +%d.\n", result.bonus);
        }
        if (result.shield > 0)
        {
            i18n_printf("You gain %d shield.\n", result.shield);
        }
        if (result.nullified)
        {
            i18n_printf("You nullify %s.\n", i18n_text(battle_enemy_name(battle, battle_target_index(battle))));
        }
        if (result.damage == 0 && result.shield == 0 && !result.refused)
        {
            i18n_printf("Nothing happens.\n");
        }

        if (skill_has_effect(def, SE_GUESS_INTENT))
        {
            int guess = 1;

            i18n_printf("Guess %s's next intent: 1 attack, 2 defend, 3 special\n",
                   i18n_text(battle_enemy_name(battle, target)));
            read = ui_read_int("> ", &guess);
            if (read < 0)
            {
                return STATE_EXIT;
            }

            battle_set_guess(battle, guess == 2 ? INTENT_DEFEND
                                   : guess == 3 ? INTENT_SPECIAL
                                                : INTENT_ATTACK);
        }

        if (target != NO_TARGET && skill_references_mark(def))
        {
            int marks = ed_get(&battle->enemies[target].debuffs, ED_MARK);

            i18n_printf("%s carries %d mark%s.\n", i18n_text(battle_enemy_name(battle, target)),
                   marks, marks == 1 ? "" : i18n_text("s"));
        }
    }
    else if (choice == game->loadout_count + 1)
    {
        return do_potion_menu(game);
    }
    else
    {
        i18n_printf("Unknown action.\n");
        return STATE_BATTLE;
    }

    if (battle_result(battle) == 1)
    {
        finish_battle(game, 1);
        return game->state;
    }

    if (battle->extra_actions > 0)
    {
        battle->extra_actions--;
        i18n_printf("You still have an extra action this turn.\n");
    }
    else
    {
        EnemyTurnResult turns[MAX_ENEMIES];
        int count = battle_enemy_turns(battle, turns, MAX_ENEMIES);

        for (int i = 0; i < count; i++)
        {
            const char *name = i18n_text(battle_enemy_name(battle, turns[i].enemy_index));

            if (turns[i].stunned)
            {
                i18n_printf("%s is nullified and does nothing.\n", name);
            }
            else if (turns[i].blocked)
            {
                i18n_printf("%s attacks, but the marks swallow the blow.\n", name);
            }
            else
            {
                switch (turns[i].action)
                {
                    case ACTION_ATTACK:
                        i18n_printf("%s attacks for %d.\n", name, turns[i].damage);
                        break;
                    case ACTION_DEFEND:
                        if (turns[i].shield > 0)
                        {
                            i18n_printf("%s gains %d shield.\n", name, turns[i].shield);
                        }
                        else
                        {
                            i18n_printf("%s defends.\n", name);
                        }
                        break;
                    case ACTION_DEBUFF:
                        i18n_printf("%s curses you.\n", name);
                        break;
                    case ACTION_ABILITY:
                    default:
                        if (turns[i].phased)
                        {
                            i18n_printf("%s becomes intangible.\n", name);
                        }
                        else if (turns[i].locked > 0)
                        {
                            i18n_printf("%s locks %d of your skills.\n", name,
                                   turns[i].locked);
                        }
                        else
                        {
                            i18n_printf("%s grows stronger.\n", name);
                        }
                        break;
                }

                if (turns[i].healed > 0)
                {
                    i18n_printf("%s regenerates %d.\n", name, turns[i].healed);
                }
                if (turns[i].split)
                {
                    i18n_printf("%s splits into two!\n", name);
                }
                if (turns[i].debuff_id > 0)
                {
                    i18n_printf("You are afflicted: %s.\n",
                           i18n_text(pd_name((PlayerDebuff)turns[i].debuff_id)));
                }
            }

            if (turns[i].guess_hit)
            {
                i18n_printf("Cold Read was right: %s gains 2 marks.\n", name);
            }
        }
    }

    if (battle_result(battle) == -1)
    {
        bestiary_record(&game->bestiary, battle->enemies[0].enemy_id);
        (void)bestiary_save(&game->bestiary, BESTIARY_FILE);
        return STATE_GAME_OVER;
    }

    return STATE_BATTLE;
}

/* ------------------------------------------------------------------- map */

static AppState do_map(Game *game)
{
    char buffer[MAP_BUFFER];
    int choices[MAP_COLS];
    int count;
    int pick = 0;
    int read;

    if (map_at_boss(&game->map))
    {
        return STATE_ROOM;
    }

    count = map_choices(&game->map, choices);
    if (count < 1)
    {
        i18n_printf("No route left.\n");
        return STATE_VICTORY;
    }

    i18n_printf("\n");
    map_render(&game->map, buffer, sizeof buffer);
    fputs(buffer, stdout);

    i18n_printf("\nNext node (floor %d):\n", game->map.floor + 2);
    for (int i = 0; i < count; i++)
    {
        NodeType type = (NodeType)game->map.nodes[game->map.floor + 1][choices[i]].type;
        i18n_printf("  %d. column %c - %s\n", i + 1, 'A' + choices[i],
               i18n_text(map_node_name(type)));
    }

    read = ui_read_int("> ", &pick);
    if (read < 0)
    {
        return STATE_EXIT;
    }
    if (read == 0 || pick < 1 || pick > count)
    {
        i18n_printf("Pick 1-%d.\n", count);
        return STATE_MAP;
    }

    if (!map_move(&game->map, choices[pick - 1]))
    {
        return STATE_MAP;
    }

    return STATE_ROOM;
}

static const Encounter *pick_battle_encounter(Game *game)
{
    EnemyTier tier = (game->map.floor < 3) ? TIER_WEAK : TIER_NORMAL;
    const Encounter *encounter = encounter_random(&game->rng, tier);

    if (encounter == NULL)
    {
        encounter = encounter_random(&game->rng, TIER_NORMAL);
    }

    return encounter;
}

static void offer_skills(Game *game, int count)
{
    SkillId pool[SKILL_COUNT];
    SkillId offer[8];
    int pool_count = skill_pool_excluding(game->loadout, game->loadout_count,
                                          pool, SKILL_COUNT);
    int offer_count = 0;
    int pick = 0;
    int read;

    if (pool_count <= 0)
    {
        i18n_printf("There is nothing new to learn.\n");
        return;
    }
    if (count > pool_count)
    {
        count = pool_count;
    }
    if (count > 8)
    {
        count = 8;
    }

    while (offer_count < count)
    {
        int index = rng_range(&game->rng, 0, pool_count - 1);
        int duplicate = 0;

        for (int i = 0; i < offer_count; i++)
        {
            if (offer[i] == pool[index])
            {
                duplicate = 1;
            }
        }
        if (!duplicate)
        {
            offer[offer_count++] = pool[index];
        }
    }

    i18n_printf("Choose a skill (0 to skip):\n");
    for (int i = 0; i < offer_count; i++)
    {
        const SkillDef *def = skill_def(offer[i]);

        i18n_printf("  %d. %-15s [%c]  ", i + 1, i18n_text(def->name),
               def->kind == SKILL_KIND_ATTACK ? 'A'
               : (def->kind == SKILL_KIND_DEFENSE ? 'D' : 'P'));
        describe_skill(def);
        i18n_printf("\n");
    }

    read = ui_read_int("> ", &pick);
    if (read < 0 || pick < 1 || pick > offer_count)
    {
        i18n_printf("You pass on the offer.\n");
        return;
    }

    prompt_slot(game, offer[pick - 1]);
}

static void apply_event_effect(Game *game, const EventEffect *effect, int *begin_battle)
{
    switch (effect->kind)
    {
        case EE_HEAL:
            player_heal(&game->player, effect->value);
            i18n_printf("You recover %d health.\n", effect->value);
            break;

        case EE_LOSE_HP:
            game->player.stats.hp -= effect->value;
            if (game->player.stats.hp < 0)
            {
                game->player.stats.hp = 0;
            }
            i18n_printf("You lose %d health.\n", effect->value);
            break;

        case EE_GAIN_MAX_HP:
            game->player.stats.max_hp += effect->value;
            player_heal(&game->player, effect->value);
            i18n_printf("Your maximum health rises by %d.\n", effect->value);
            break;

        case EE_LOSE_MAX_HP:
            player_pay_blood(&game->player, effect->value);
            i18n_printf("Your maximum health falls by %d.\n", effect->value);
            break;

        case EE_GAIN_POTION:
        {
            PotionTier tier = effect->value > 0 ? POTION_RARE : POTION_NORMAL;
            Potion potion = potion_random(&game->rng, tier);

            (void)potions_add(&game->potions, potion);
            i18n_printf("You gain a %s.\n", i18n_text(potion_name(&potion)));
            break;
        }

        case EE_SKILL_CHOICE:
            offer_skills(game, effect->value);
            break;

        case EE_GRANT_SKILL:
            prompt_slot(game, (SkillId)effect->value);
            break;

        case EE_START_BATTLE:
            *begin_battle = 1;
            break;

        default:
            break;
    }
}

static AppState run_event(Game *game)
{
    int index = event_bag_pick(game->event_bag, &game->rng);
    const EventDef *def = event_get(index);
    const EventOption *option;
    int choice = 0;
    int read;
    int begin_battle = 0;
    int uses;
    int i;

    ui_rule();
    i18n_printf("EVENT: %s\n", i18n_text(def->name));
    i18n_printf("%s\n", i18n_text(def->text));

    for (i = 0; i < def->option_count; i++)
    {
        i18n_printf("  %d. %s\n", i + 1, i18n_text(def->options[i].label));
    }
    i18n_printf("  0. Leave\n");

    read = ui_read_int("> ", &choice);
    if (read < 0)
    {
        return STATE_EXIT;
    }
    if (choice < 1 || choice > def->option_count)
    {
        i18n_printf("You move on.\n");
        ui_pause();
        return STATE_MAP;
    }

    option = &def->options[choice - 1];
    uses = (option->max_uses > 0) ? option->max_uses : 1;

    while (uses > 0)
    {
        const EventOutcome *outcome = event_roll_outcome(option, &game->rng);

        if (outcome == NULL)
        {
            break;
        }

        i18n_printf("\n%s\n", i18n_text(outcome->text));
        for (i = 0; i < outcome->effect_count; i++)
        {
            apply_event_effect(game, &outcome->effects[i], &begin_battle);
        }

        uses--;

        if (begin_battle || uses <= 0)
        {
            break;
        }

        i18n_printf("Continue? 1 yes, 0 no\n");
        read = ui_read_int("> ", &choice);
        if (read < 0 || choice != 1)
        {
            break;
        }
    }

    if (begin_battle)
    {
        start_battle(game, pick_battle_encounter(game), 0);
        return STATE_BATTLE;
    }

    if (!player_is_alive(&game->player))
    {
        ui_pause();
        return STATE_GAME_OVER;
    }

    ui_pause();
    return STATE_MAP;
}

static AppState do_room(Game *game)
{
    NodeType type = map_current_type(&game->map);
    int choice;
    int read;

    switch (type)
    {
        case NODE_BATTLE:
            start_battle(game, pick_battle_encounter(game), 0);
            return STATE_BATTLE;

        case NODE_ELITE:
        {
            const Encounter *encounter = encounter_random(&game->rng, TIER_ELITE);
            int index = enemy_bag_pick(game->elite_bag,
                                       encounter_count(TIER_ELITE), &game->rng);

            if (index >= 0)
            {
                encounter = encounter_at(TIER_ELITE, index);
            }
            start_battle(game, encounter, 1);
            return STATE_BATTLE;
        }

        case NODE_BOSS:
            start_battle(game, encounter_random(&game->rng, TIER_BOSS), 0);
            return STATE_BATTLE;

        case NODE_REST:
            ui_rule();
            i18n_printf("You find a quiet corner to rest.\n");
            i18n_printf("  1. Recover 20%% of your health\n");
            i18n_printf("  2. Raise your max health by 5 and heal 5\n");

            read = ui_read_int("> ", &choice);
            if (read < 0)
            {
                return STATE_EXIT;
            }
            if (choice == 2)
            {
                game->player.stats.max_hp += 5;
                player_heal(&game->player, 5);
                i18n_printf("You feel tougher.\n");
            }
            else
            {
                player_heal(&game->player, game->player.stats.max_hp / 5);
                i18n_printf("You recover.\n");
            }
            ui_pause();
            return STATE_MAP;

        case NODE_EVENT:
            return run_event(game);

        default:
            return STATE_MAP;
    }
}

static void prompt_slot(Game *game, SkillId chosen)
{
    int pick;
    int read;

    i18n_printf("\nReplace which slot? (0 to cancel)\n");
    for (int i = 0; i < game->loadout_count; i++)
    {
        i18n_printf("  %d. %s\n", i + 1, i18n_text(skill_def(game->loadout[i])->name));
    }

    read = ui_read_int("> ", &pick);
    if (read < 0)
    {
        return;
    }
    if (read == 0 || pick < 1 || pick > game->loadout_count)
    {
        i18n_printf("Kept the current loadout.\n");
        return;
    }

    i18n_printf("Replaced %s with %s.\n",
               i18n_text(skill_def(game->loadout[pick - 1])->name),
               i18n_text(skill_def(chosen)->name));
    game->loadout[pick - 1] = chosen;
}

static AppState do_reward(Game *game)
{
    SkillId pool[SKILL_COUNT];
    int pool_count = skill_pool_excluding(game->loadout, game->loadout_count,
                                          pool, SKILL_COUNT);
    SkillId offer[3];
    int offer_count = 0;
    SkillId chosen;
    int pick;
    int read;

    if (pool_count == 0)
    {
        i18n_printf("\nNo new skills available.\n");
        ui_pause();
        return STATE_MAP;
    }

    while (offer_count < 3 && offer_count < pool_count)
    {
        int index = rng_range(&game->rng, 0, pool_count - 1);
        int duplicate = 0;

        for (int i = 0; i < offer_count; i++)
        {
            if (offer[i] == pool[index])
            {
                duplicate = 1;
            }
        }
        if (!duplicate)
        {
            offer[offer_count++] = pool[index];
        }
    }

    ui_rule();
    i18n_printf("Learn a skill (0 to skip):\n");
    for (int i = 0; i < offer_count; i++)
    {
        const SkillDef *def = skill_def(offer[i]);
        i18n_printf("  %d. %-15s [%c]  ", i + 1, i18n_text(def->name),
               def->kind == SKILL_KIND_ATTACK ? 'A'
               : (def->kind == SKILL_KIND_DEFENSE ? 'D' : 'P'));
        describe_skill(def);
        i18n_printf("\n");
    }

    read = ui_read_int("> ", &pick);
    if (read < 0)
    {
        return STATE_EXIT;
    }
    if (read == 0 || pick < 1 || pick > offer_count)
    {
        i18n_printf("Skipped.\n");
        return STATE_MAP;
    }

    chosen = offer[pick - 1];

    prompt_slot(game, chosen);

    return STATE_MAP;
}

static AppState do_bestiary(Game *game)
{
    int choice;

    ui_title("MONSTER LOG");

    for (int i = 0; i < ENEMY_COUNT; i++)
    {
        const Enemy *enemy = enemy_get(i);
        if (bestiary_is_known(&game->bestiary, i))
        {
            i18n_printf("  %-14s  (met)\n", i18n_text(enemy->name));
        }
        else
        {
            i18n_printf("  %-14s  ???\n", i18n_text(enemy->name));
        }
    }

    i18n_printf("\nDiscovered %d/%d.\n", bestiary_count(&game->bestiary), ENEMY_COUNT);
    i18n_printf("0. Back\n");

    int read = ui_read_int("> ", &choice);
    (void)choice;
    if (read < 0)
    {
        return STATE_EXIT;
    }
    return STATE_MAIN_MENU;
}

/* ------------------------------------------------------- menu and ending */

static AppState do_main_menu(Game *game)
{
    int choice;
    int read;

    ui_title("THE VAULT");
    i18n_printf("v%s\n", THE_VAULT_VERSION);
    i18n_printf("1. New run\n");
    i18n_printf("2. Monster log (%d/%d)\n", bestiary_count(&game->bestiary), ENEMY_COUNT);
    i18n_printf("3. Quit\n");
    i18n_printf("4. Language / 语言\n");

    read = ui_read_int("> ", &choice);
    if (read < 0)
    {
        return STATE_EXIT;
    }
    if (read == 0)
    {
        i18n_printf("Enter a number.\n");
        return STATE_MAIN_MENU;
    }

    switch (choice)
    {
        case 1:
            game->player = player_new();
            potions_init(&game->potions);
            map_generate(&game->map, rng_next(&game->rng));
            map_reset_position(&game->map);
            loadout_defaults(game->loadout);
            game->loadout_count = SKILL_SLOTS;
            game->battles_won = 0;
            for (int i = 0; i < 4; i++)
            {
                game->elite_bag[i] = 0;
            }
            for (int i = 0; i < EVENT_COUNT; i++)
            {
                game->event_bag[i] = 0;
            }
            i18n_printf("\nVault seed: %u\n", game->map.seed);
            game->state = STATE_MAP;
            return STATE_MAP;

        case 2:
            return STATE_BESTIARY;

        case 3:
            return STATE_EXIT;

        case 4:
            return STATE_LANGUAGE;

        default:
            i18n_printf("Unknown option.\n");
            return STATE_MAIN_MENU;
    }
}

static AppState do_game_over(Game *game)
{
    ui_rule();
    i18n_printf("You fall in the vault.\n");
    i18n_printf("Battles won %d, monsters %d/%d.\n", game->battles_won,
           bestiary_count(&game->bestiary), ENEMY_COUNT);
    ui_pause();
    return STATE_MAIN_MENU;
}

static AppState do_victory(Game *game)
{
    ui_rule();
    i18n_printf("The Warden falls. You clear the vault.\n");
    i18n_printf("Battles won %d, monsters %d/%d.\n", game->battles_won,
           bestiary_count(&game->bestiary), ENEMY_COUNT);
    ui_pause();
    return STATE_MAIN_MENU;
}

/* ------------------------------------------------------------------- FSM */

void game_init(Game *game, unsigned seed)
{
    rng_seed(&game->rng, seed);
    game->player = player_new();
    potions_init(&game->potions);
    bestiary_init(&game->bestiary);
    map_generate(&game->map, seed);
    map_reset_position(&game->map);
    loadout_defaults(game->loadout);
    game->loadout_count = SKILL_SLOTS;

    game->state = STATE_LANGUAGE;
    game->battles_won = 0;

    for (int i = 0; i < 4; i++)
    {
        game->elite_bag[i] = 0;
    }
    for (int i = 0; i < EVENT_COUNT; i++)
    {
        game->event_bag[i] = 0;
    }
}

int game_run(Game *game)
{
    while (game->state != STATE_EXIT)
    {
        switch (game->state)
        {
            case STATE_LANGUAGE:
                game->state = do_language_select(game);
                break;
            case STATE_MAIN_MENU:
                game->state = do_main_menu(game);
                break;
            case STATE_MAP:
                game->state = do_map(game);
                break;
            case STATE_ROOM:
                game->state = do_room(game);
                break;
            case STATE_BATTLE:
                game->state = do_battle(game);
                break;
            case STATE_REWARD:
                game->state = do_reward(game);
                break;
            case STATE_EVENT:
                game->state = STATE_MAP;
                break;
            case STATE_BESTIARY:
                game->state = do_bestiary(game);
                break;
            case STATE_GAME_OVER:
                game->state = do_game_over(game);
                break;
            case STATE_VICTORY:
                game->state = do_victory(game);
                break;
            case STATE_EXIT:
                break;
            default:
                game->state = STATE_EXIT;
                break;
        }
    }
    return 0;
}

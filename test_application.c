/* Unit tests for the pure game logic.
 *
 * This is a separate executable: it links the operation modules but not the
 * interactive game loop, so every test runs without keyboard input. */

#include <stdio.h>
#include <string.h>

#include "bestiary.h"
#include "character.h"
#include "battle.h"
#include "combat.h"
#include "enemies.h"
#include "enemy_ai.h"
#include "events.h"
#include "i18n.h"
#include "skills.h"
#include "items.h"
#include "rng.h"
#include "map.h"

#define TEST_FILE "/tmp/unit2_bestiary_test.txt"

static int tests_run = 0;
static int tests_failed = 0;

static void check_int(const char *name, int expected, int actual)
{
    tests_run++;
    printf("%-54s expected %-6d actual %-6d %s\n", name, expected, actual,
           (expected == actual) ? "PASS" : "FAIL");

    if (expected != actual)
    {
        tests_failed++;
    }
}

static void check_true(const char *name, int condition)
{
    check_int(name, 1, condition ? 1 : 0);
}

static void test_rng(void)
{
    Rng a;
    Rng b;
    int same = 1;
    int in_range = 1;

    rng_seed(&a, 42u);
    rng_seed(&b, 42u);

    for (int i = 0; i < 10; i++)
    {
        if (rng_next(&a) != rng_next(&b))
        {
            same = 0;
        }
    }
    check_true("rng: same seed gives the same sequence", same);

    rng_seed(&a, 7u);
    for (int i = 0; i < 200; i++)
    {
        int value = rng_range(&a, 3, 9);
        if (value < 3 || value > 9)
        {
            in_range = 0;
        }
    }
    check_true("rng: range stays inside inclusive bounds", in_range);

    check_true("rng: chance(0) never fires", rng_chance(&a, 0) == 0);
    check_true("rng: chance(100) always fires", rng_chance(&a, 100) == 1);
}

static void test_character(void)
{
    Player player = player_new();

    check_int("character: starts with 56 health", 56, player.stats.hp);

    player.stats.hp = player.stats.max_hp - 5;
    player_heal(&player, 1000);
    check_int("character: healing never exceeds max HP", player.stats.max_hp,
              player.stats.hp);

    check_true("character: 1 HP is still alive", player_is_alive(&player));
    player.stats.hp = 0;
    check_true("character: 0 HP is dead", !player_is_alive(&player));
}

static void test_combat(void)
{
    int hp = 20;
    int shield = 10;
    check_int("combat: shield absorbs the hit", 0,
              combat_apply_damage(&hp, &shield, 10, 0));
    check_int("combat: health is untouched while shielded", 20, hp);
    check_int("combat: shield is spent", 0, shield);

    hp = 20;
    shield = 4;
    check_int("combat: overflow reaches health", 6,
              combat_apply_damage(&hp, &shield, 10, 0));
    check_int("combat: health after overflow", 14, hp);

    hp = 20;
    shield = 10;
    check_int("combat: piercing ignores shield", 5,
              combat_apply_damage(&hp, &shield, 5, 1));
    check_int("combat: piercing leaves the shield alone", 10, shield);
}

static void test_intents(void)
{
    EnemyBrain brain;

    enemy_brain_init(&brain);
    check_int("intent: opens with special", INTENT_SPECIAL, enemy_brain_next(&brain));
    check_int("intent: then attacks", INTENT_ATTACK, enemy_brain_next(&brain));
    check_int("intent: then defends", INTENT_DEFEND, enemy_brain_next(&brain));
    check_int("intent: then cycles back", INTENT_SPECIAL, enemy_brain_next(&brain));
}

static Rng g_test_rng;

static void start_test_battle(Battle *battle, Player *player, int enemy_id, int elite)
{
    static SkillId loadout[SKILL_SLOTS];
    static int ready = 0;

    if (!ready)
    {
        loadout_defaults(loadout);
        ready = 1;
    }

    rng_seed(&g_test_rng, 12345u);
    battle_start(battle, player, &g_test_rng, enemy_id, elite);
    battle_set_loadout(battle, loadout, SKILL_SLOTS);
}

static EnemyTurnResult enemy_turn_once(Battle *battle)
{
    EnemyTurnResult out[MAX_ENEMIES];
    battle_enemy_turns(battle, out, MAX_ENEMIES);
    return out[0];
}

static void test_skills(void)
{
    Player player = player_new();
    Battle battle;
    SkillResult result;
    Intent next;

    start_test_battle(&battle, &player, 0, 0);
    check_int("skills: strike deals 10", 10,
              battle_use_skill(&battle, SKILL_STRIKE).damage);
    check_int("skills: strike reduces enemy HP", 19, battle.enemies[0].hp);

    start_test_battle(&battle, &player, 0, 0);
    result = battle_use_skill(&battle, SKILL_GUARD);
    check_int("skills: guard gives 10 shield", 10, result.shield);
    check_int("skills: guard shield is stored", 10, battle.player_shield);

    start_test_battle(&battle, &player, 0, 0);
    check_int("skills: rising starts at 5", 5,
              battle_use_skill(&battle, SKILL_RISING).damage);
    check_int("skills: rising grows to 10", 10,
              battle_use_skill(&battle, SKILL_RISING).damage);
    check_int("skills: rising grows to 15", 15,
              battle_use_skill(&battle, SKILL_RISING).damage);

    start_test_battle(&battle, &player, 0, 0);
    battle.enemies[0].intent = INTENT_ATTACK;
    battle_use_skill(&battle, SKILL_COUNTER);
    check_int("skills: counter arms the bonus", 1, battle.counter_ready);
    result = battle_use_skill(&battle, SKILL_STRIKE);
    check_int("skills: counter adds 10 against an attack", 20, result.damage);
    check_int("skills: counter bonus is reported", 10, result.bonus);

    start_test_battle(&battle, &player, 0, 0);
    battle.enemies[0].intent = INTENT_DEFEND;
    battle_use_skill(&battle, SKILL_COUNTER);
    check_int("skills: counter does not fire against a defend", 10,
              battle_use_skill(&battle, SKILL_STRIKE).damage);

    start_test_battle(&battle, &player, 0, 0);
    battle.enemies[0].shield = 10;
    battle_use_skill(&battle, SKILL_PIERCE);
    check_int("skills: pierce ignores enemy shield", 10, battle.enemies[0].shield);
    check_int("skills: pierce damages enemy HP", 24, battle.enemies[0].hp);

    start_test_battle(&battle, &player, 0, 0);
    player.stats.hp = 30; /* 26 missing */
    check_int("skills: blood blade deals the missing health",
              player.stats.max_hp - 30,
              battle_use_skill(&battle, SKILL_BLOOD_BLADE).damage);

    start_test_battle(&battle, &player, 0, 0);
    player.stats.hp = 30;
    check_int("skills: blood ward shields the missing health",
              player.stats.max_hp - 30,
              battle_use_skill(&battle, SKILL_BLOOD_WARD).shield);
    player.stats.hp = player.stats.max_hp;

    start_test_battle(&battle, &player, 0, 0);
    ed_set(&battle.enemies[0].debuffs, ED_VULNERABLE, 1);
    check_int("skills: vulnerable raises damage by 50%", 15,
              battle_use_skill(&battle, SKILL_STRIKE).damage);

    start_test_battle(&battle, &player, 0, 0);
    result = battle_use_skill(&battle, SKILL_OPENING_CUT);
    check_int("skills: opening cut deals 5", 5, result.damage);
    check_int("skills: opening cut adds 3 vulnerable", 3, ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));

    start_test_battle(&battle, &player, 0, 0);
    ed_set(&battle.enemies[0].debuffs, ED_VULNERABLE, 3);
    check_int("skills: exploit pays 10 per stack", 45,
              battle_use_skill(&battle, SKILL_EXPLOIT).damage);

    start_test_battle(&battle, &player, 0, 0);
    ed_set(&battle.enemies[0].debuffs, ED_VULNERABLE, 3);
    check_int("skills: finisher pays 20 per stack plus the vulnerable bonus", 90,
              battle_use_skill(&battle, SKILL_FINISHER).damage);
    check_int("skills: finisher consumes the stacks", 0, ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));

    start_test_battle(&battle, &player, 0, 0);
    result = battle_use_skill(&battle, SKILL_BRACED_GUARD);
    check_int("skills: braced guard gives 8 shield", 8, result.shield);
    check_int("skills: braced guard adds 2 vulnerable", 2, ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));

    start_test_battle(&battle, &player, 0, 0);
    battle.enemies[0].intent = INTENT_ATTACK;
    battle.enemies[0].action = ACTION_ATTACK;
    ed_set(&battle.enemies[0].debuffs, ED_VULNERABLE, 1);
    battle_use_skill(&battle, SKILL_WOUND_STANCE);
    check_int("skills: wound stance arms the guard", 1, battle.guard_halve);
    {
        EnemyTurnResult turn = enemy_turn_once(&battle);
        check_int("skills: wound stance halves the hit", 4, turn.damage);
    }

    start_test_battle(&battle, &player, 0, 0);
    result = battle_use_skill(&battle, SKILL_SIPHON);
    check_int("skills: siphon strike deals 10", 10, result.damage);
    check_int("skills: siphon strike shields the health it takes", 10, result.shield);
    check_int("skills: siphon strike shield is stored", 10, battle.player_shield);

    start_test_battle(&battle, &player, 0, 0);
    battle.enemies[0].shield = 6;
    result = battle_use_skill(&battle, SKILL_SIPHON);
    check_int("skills: siphon strike pays only the health lost", 4, result.shield);

    start_test_battle(&battle, &player, 0, 0);
    ed_set(&battle.enemies[0].debuffs, ED_VULNERABLE, 1);
    result = battle_use_skill(&battle, SKILL_SIPHON);
    check_int("skills: siphon strike follows vulnerable", 15, result.shield);

    start_test_battle(&battle, &player, 0, 0);
    battle_use_skill(&battle, SKILL_MARK_TARGET);
    check_int("marks: mark target adds one", 1, ed_get(&battle.enemies[0].debuffs, ED_MARK));

    start_test_battle(&battle, &player, 0, 0);
    ed_set(&battle.enemies[0].debuffs, ED_MARK, 3);
    enemy_turn_once(&battle);
    check_int("marks: marks never tick down", 3, ed_get(&battle.enemies[0].debuffs, ED_MARK));

    start_test_battle(&battle, &player, 0, 0);
    ed_set(&battle.enemies[0].debuffs, ED_MARK, 1);
    result = battle_use_skill(&battle, SKILL_LOADED_STRIKE);
    check_int("marks: loaded strike spends the mark", 0, ed_get(&battle.enemies[0].debuffs, ED_MARK));
    check_int("marks: the first loaded hit is not doubled", 10, result.damage);
    check_int("marks: the next loaded hit is armed", 1, battle.mark_double_ready);
    check_int("marks: the armed hit doubles", 20,
              battle_use_skill(&battle, SKILL_LOADED_STRIKE).damage);
    check_int("marks: the double is spent", 0, battle.mark_double_ready);

    start_test_battle(&battle, &player, 0, 0);
    ed_set(&battle.enemies[0].debuffs, ED_MARK, 3);
    result = battle_use_skill(&battle, SKILL_DETONATE);
    check_int("marks: detonate pays 15 per mark", 45, result.damage);
    check_int("marks: detonate spends one mark", 2, ed_get(&battle.enemies[0].debuffs, ED_MARK));

    start_test_battle(&battle, &player, 0, 0);
    check_int("marks: detonate without marks does nothing", 0,
              battle_use_skill(&battle, SKILL_DETONATE).damage);

    /* The rat picks its next action from a weighted table. Probe it first: the
     * probe and the real battle share the seed and the draw order. */
    {
        Battle probe;

        start_test_battle(&probe, &player, 0, 0);
        enemy_turn_once(&probe);
        next = probe.enemies[0].intent;

        start_test_battle(&battle, &player, 0, 0);
        result = battle_use_skill(&battle, SKILL_COLD_READ);
        check_int("marks: cold read gives 10 shield", 10, result.shield);

        battle_set_guess(&battle, next);
        check_int("marks: cold read arms the guess", next, battle.guess_intent);
        {
            EnemyTurnResult turn = enemy_turn_once(&battle);
            check_int("marks: a right guess is reported", 1, turn.guess_hit);
        }
        check_int("marks: a right guess pays two marks", 2,
                  ed_get(&battle.enemies[0].debuffs, ED_MARK));
    }

    start_test_battle(&battle, &player, 0, 0);
    battle_set_guess(&battle, (next == INTENT_ATTACK) ? INTENT_DEFEND
                                                      : INTENT_ATTACK);
    {
        EnemyTurnResult turn = enemy_turn_once(&battle);
        check_int("marks: a wrong guess pays nothing", 0, turn.guess_hit);
    }
    check_int("marks: a wrong guess gives no marks", 0, ed_get(&battle.enemies[0].debuffs, ED_MARK));

    start_test_battle(&battle, &player, 0, 0);
    ed_set(&battle.enemies[0].debuffs, ED_VULNERABLE, 1);
    battle_use_skill(&battle, SKILL_SEIZE_OPENING);
    check_int("marks: seize opening pays on a debuff", 2, ed_get(&battle.enemies[0].debuffs, ED_MARK));

    start_test_battle(&battle, &player, 0, 0);
    battle_use_skill(&battle, SKILL_SEIZE_OPENING);
    check_int("marks: seize opening needs another debuff", 0,
              ed_get(&battle.enemies[0].debuffs, ED_MARK));

    start_test_battle(&battle, &player, 0, 0);
    ed_set(&battle.enemies[0].debuffs, ED_MARK, 1);
    check_int("marks: mark ward needs two marks", 1,
              battle_use_skill(&battle, SKILL_MARK_WARD).refused);
    check_int("marks: a refused ward keeps the mark", 1, ed_get(&battle.enemies[0].debuffs, ED_MARK));

    ed_set(&battle.enemies[0].debuffs, ED_MARK, 2);
    check_int("marks: mark ward is used", 0,
              battle_use_skill(&battle, SKILL_MARK_WARD).refused);
    check_int("marks: mark ward spends both marks", 0, ed_get(&battle.enemies[0].debuffs, ED_MARK));
    check_int("marks: mark ward arms the block", 1, battle.mark_guard_ready);

    start_test_battle(&battle, &player, 0, 0);
    ed_set(&battle.enemies[0].debuffs, ED_MARK, 2);
    battle.enemies[0].action = ACTION_ATTACK;
    battle.enemies[0].intent = INTENT_ATTACK;
    battle_use_skill(&battle, SKILL_MARK_WARD);
    {
        int hp_before = player.stats.hp;
        EnemyTurnResult turn = enemy_turn_once(&battle);

        check_int("marks: the warded hit is blocked", 1, turn.blocked);
        check_int("marks: the warded hit deals nothing", 0, turn.damage);
        check_int("marks: the player keeps their health", hp_before,
                  player.stats.hp);
    }

    start_test_battle(&battle, &player, 0, 0);
    check_int("skills: nullify marks the target", 1,
              battle_use_skill(&battle, SKILL_NULLIFY).nullified);
    {
        EnemyTurnResult turn = enemy_turn_once(&battle);
        check_int("skills: a nullified enemy loses its action", 1, turn.stunned);
        check_int("skills: a nullified enemy deals no damage", 0, turn.damage);
    }
    check_int("skills: nullify cannot be reused", 1,
              battle_use_skill(&battle, SKILL_NULLIFY).refused);

    start_test_battle(&battle, &player, 0, 0);
    battle_use_skill(&battle, SKILL_EXPOSE);
    check_int("skills: ability activates", 1, battle.ability_active);
    check_int("skills: ability refuses a second use", 1,
              battle_use_skill(&battle, SKILL_EXPOSE).refused);

    start_test_battle(&battle, &player, 0, 0);
    ed_set(&battle.enemies[0].debuffs, ED_VULNERABLE, 3);
    enemy_turn_once(&battle);
    check_int("skills: vulnerable decays by one", 2, ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));

    start_test_battle(&battle, &player, 0, 0);
    check_int("skills: nullify marks the target", 1,
              battle_use_skill(&battle, SKILL_NULLIFY).nullified);
    {
        EnemyTurnResult turn = enemy_turn_once(&battle);
        check_int("skills: a nullified enemy loses its action", 1, turn.stunned);
        check_int("skills: a nullified enemy deals no damage", 0, turn.damage);
    }
    check_int("skills: nullify cannot be reused", 1,
              battle_use_skill(&battle, SKILL_NULLIFY).refused);

    start_test_battle(&battle, &player, 0, 0);
    battle_use_skill(&battle, SKILL_EXPOSE);
    enemy_turn_once(&battle);
    check_int("skills: the ability does not tick on its activation turn", 0,
              ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));
    enemy_turn_once(&battle);
    check_int("skills: the ability offsets the decay from the next turn", 1,
              ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));
}

static void test_blood_price(void)
{
    Player player = player_new();

    check_int("blood price: starts at zero", 0, player.blood_price);
    check_int("blood price: starts at 56 max HP", 56, player.stats.max_hp);

    player_pay_blood(&player, 8);
    check_int("blood price: max HP drops by 8", 48, player.stats.max_hp);
    check_int("blood price: health is clamped", 48, player.stats.hp);
    check_int("blood price: total is recorded", 8, player.blood_price);

    player_pay_blood(&player, 100);
    check_int("blood price: max HP never drops below 1", 1, player.stats.max_hp);
}

static void test_monster_rules(void)
{
    Player player = player_new();
    Battle battle;
    EnemyTurnResult turn;
    int before;

    start_test_battle(&battle, &player, 0, 0);
    pd_set(&battle.debuffs, PD_WEAK, 1);
    check_int("weak: cuts player damage by 25%", 7,
              battle_use_skill(&battle, SKILL_STRIKE).damage);
    check_int("weak: fades after the player acts", 0, pd_get(&battle.debuffs, PD_WEAK));

    start_test_battle(&battle, &player, 0, 0);
    check_int("shield: guard gives 10", 10,
              battle_use_skill(&battle, SKILL_GUARD).shield);
    battle_use_skill(&battle, SKILL_STRIKE);
    check_int("shield: survives the player's action", 10, battle.player_shield);
    enemy_turn_once(&battle);
    check_int("shield: expires after the enemy turn", 0, battle.player_shield);

    start_test_battle(&battle, &player, 0, 0);
    check_int("rat: starts with 29 HP", 29, battle.enemies[0].hp);

    battle.enemies[0].action = ACTION_ATTACK;
    turn = enemy_turn_once(&battle);
    check_int("rat: the attack deals its attack value", 8, turn.damage);

    start_test_battle(&battle, &player, 0, 0);
    before = battle.enemies[0].atk_bonus;
    battle.enemies[0].action = ACTION_ABILITY;
    turn = enemy_turn_once(&battle);
    check_int("rat: the ability activates", 1, battle.enemies[0].ability_active);
    check_int("rat: no growth on the activation turn", before,
              battle.enemies[0].atk_bonus);

    enemy_turn_once(&battle);
    check_int("rat: the ability adds 3 attack from the next turn", before + 3,
              battle.enemies[0].atk_bonus);

    start_test_battle(&battle, &player, 0, 0);
    battle.enemies[0].action = ACTION_DEBUFF;
    turn = enemy_turn_once(&battle);
    check_int("rat: the debuff applies gnaw", 1,
              pd_get(&battle.debuffs, PD_GNAW));
}

static void test_loadout(void)
{
    SkillId loadout[SKILL_SLOTS];
    SkillId pool[SKILL_COUNT];

    loadout_defaults(loadout);
    check_true("loadout: contains strike",
               loadout_contains(loadout, SKILL_SLOTS, SKILL_STRIKE));
    check_true("loadout: does not contain heavy blow",
               !loadout_contains(loadout, SKILL_SLOTS, SKILL_OPENING_CUT));

    int n = skill_pool_excluding(loadout, SKILL_SLOTS, pool, SKILL_COUNT);
    check_int("loadout: pool excludes carried, starting and event skills",
              SKILL_COUNT - SKILL_SLOTS - 2, n);
    check_true("loadout: starting skills never drop",
               !loadout_contains(pool, n, SKILL_STRIKE) &&
               !loadout_contains(pool, n, SKILL_NULLIFY));
    check_true("loadout: event skills never drop",
               !loadout_contains(pool, n, SKILL_BLOOD_BLADE));
    check_true("loadout: pool offers heavy blow",
               loadout_contains(pool, n, SKILL_OPENING_CUT));

    loadout[0] = SKILL_OPENING_CUT;
    check_true("loadout: a slot can be replaced",
               loadout_contains(loadout, SKILL_SLOTS, SKILL_OPENING_CUT));
}

static void test_battle(void)
{
    Player player = player_new();
    Battle battle;
    EnemyTurnResult turn;

    start_test_battle(&battle, &player, 0, 0);

    battle.enemies[0].action = ACTION_ABILITY;
    turn = enemy_turn_once(&battle);
    check_int("battle: special buffs the enemy", 1, turn.buff);

    battle.enemies[0].action = ACTION_ATTACK;
    turn = enemy_turn_once(&battle);
    check_int("battle: the attack deals damage", 1, turn.damage > 0);
    check_int("battle: player shield expires each turn", 0, battle.player_shield);

    battle.enemies[0].action = ACTION_DEFEND;
    turn = enemy_turn_once(&battle);
    check_int("battle: defending grants shield", 1, turn.shield > 0);

    battle.enemies[0].hp = 0;
    check_int("battle: enemy at zero HP is a win", 1, battle_result(&battle));

    start_test_battle(&battle, &player, 0, 0);
    player.stats.hp = 0;
    check_int("battle: player at zero HP is a loss", -1, battle_result(&battle));
}

static void test_slime(void)
{
    Player player = player_new();
    Battle battle;
    EnemyTurnResult turn;

    start_test_battle(&battle, &player, 4, 0);
    battle.enemies[0].action = ACTION_DEFEND;
    turn = enemy_turn_once(&battle);
    check_int("slime: defending gives 8 shield", 8, turn.shield);

    battle.enemies[0].action = ACTION_ATTACK;
    turn = enemy_turn_once(&battle);
    check_true("slime: its hit is 13 or 18",
               turn.damage == 13 || turn.damage == 18);

    start_test_battle(&battle, &player, 4, 0);
    battle.enemies[0].action = ACTION_DEBUFF;
    turn = enemy_turn_once(&battle);
    check_int("slime: the debuff locks one skill", 1, turn.locked);
    {
        int locked = 0;

        for (int i = 0; i < SKILL_SLOTS; i++)
        {
            locked += battle_skill_locked(&battle, i);
        }
        check_int("slime: exactly one slot is locked", 1, locked);
    }

    battle_use_skill(&battle, SKILL_STRIKE);
    check_int("slime: acting clears the lock", 0, battle.locked_mask);

    start_test_battle(&battle, &player, 4, 0);
    battle.enemies[0].action = ACTION_ABILITY;
    turn = enemy_turn_once(&battle);
    check_int("slime: the ability locks two skills", 2, turn.locked);
    check_int("slime: the ability stays active", 1,
              battle.enemies[0].ability_active);

    start_test_battle(&battle, &player, 4, 0);
    battle.enemies[0].ability_active = 1;
    battle.enemies[0].action = ACTION_DEBUFF;
    turn = enemy_turn_once(&battle);
    check_int("slime: an active ability upgrades the lock", 2, turn.locked);

    /* The elite tier has its own pool, so nothing is scaled up. */
    start_test_battle(&battle, &player, 0, 1);
    check_int("elite: the base health is used", 29,
              battle.enemies[0].max_hp);
    check_int("elite: the base attack is used", 8, enemy_get(0)->attack.low);
}

static void test_items(void)
{
    Potions potions;
    Potion normal_shield = potion_make(PE_SHIELD, POTION_NORMAL);
    Potion rare_damage = potion_make(PE_DAMAGE, POTION_RARE);

    potions_init(&potions);
    check_int("potions: start empty", 0, potions.count);

    for (int i = 0; i < 5; i++)
    {
        check_int("potions: no slot limit", 1, potions_add(&potions, normal_shield));
    }
    check_int("potions: five potions are kept", 5, potions.count);

    check_int("potions: a normal shield potion is worth 10", 10,
              potion_amount(&normal_shield));
    check_int("potions: a rare damage potion is worth 30", 30,
              potion_amount(&rare_damage));
    check_int("potions: normal tier has ten kinds", 10,
              potion_tier_count(POTION_NORMAL));
    check_int("potions: rare tier has twelve kinds", 12,
              potion_tier_count(POTION_RARE));
    check_true("potions: rare potions are named as such",
               strcmp(potion_name(&rare_damage), "Rare Damage Potion") == 0);
    check_int("potions: rare cleanse uses the all sentinel", 99,
              potion_amount(&(Potion){PE_CLEANSE, POTION_RARE}));

    potions_remove_at(&potions, 0);
    check_int("potions: removing shifts the list", 4, potions.count);
    check_int("potions: the next potion moves up", PE_SHIELD,
              potions.items[0].effect);
}

static void test_potions_in_battle(void)
{
    Player player = player_new();
    Battle battle;
    Potion normal_shield = potion_make(PE_SHIELD, POTION_NORMAL);
    Potion rare_shield = potion_make(PE_SHIELD, POTION_RARE);
    Potion normal_damage = potion_make(PE_DAMAGE, POTION_NORMAL);
    Potion rare_damage = potion_make(PE_DAMAGE, POTION_RARE);
    Potion normal_vuln = potion_make(PE_VULNERABLE, POTION_NORMAL);
    Potion rare_vuln = potion_make(PE_VULNERABLE, POTION_RARE);

    start_test_battle(&battle, &player, 0, 0);
    check_int("potions: shield potion is used", 1,
              battle_use_potion(&battle, normal_shield));
    check_int("potions: a normal shield potion gives 10", 10,
              battle.player_shield);
    check_int("potions: a second potion is still a free action", 1,
              battle_use_potion(&battle, rare_shield));
    check_int("potions: a rare shield potion raises the total to 30", 30,
              battle.player_shield);

    start_test_battle(&battle, &player, 0, 0);
    battle.enemies[0].hp = 60;
    battle.enemies[0].max_hp = 60;
    battle_use_potion(&battle, normal_damage);
    check_int("potions: a normal damage potion deals 15", 45,
              battle.enemies[0].hp);

    start_test_battle(&battle, &player, 0, 0);
    battle.enemies[0].hp = 60;
    battle.enemies[0].max_hp = 60;
    battle_use_potion(&battle, rare_damage);
    check_int("potions: a rare damage potion deals 30", 30,
              battle.enemies[0].hp);

    start_test_battle(&battle, &player, 0, 0);
    battle.enemies[0].hp = 60;
    battle.enemies[0].max_hp = 60;
    ed_set(&battle.enemies[0].debuffs, ED_VULNERABLE, 1);
    battle_use_potion(&battle, normal_damage);
    check_int("potions: vulnerable turns 15 into 22", 38, battle.enemies[0].hp);

    start_test_battle(&battle, &player, 0, 0);
    battle_use_potion(&battle, normal_vuln);
    check_int("potions: a normal vulnerable potion adds 2", 2,
              ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));

    start_test_battle(&battle, &player, 0, 0);
    battle_use_potion(&battle, rare_vuln);
    check_int("potions: a rare vulnerable potion adds 4", 4,
              ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));
}

static void test_bestiary(void)
{
    Bestiary bestiary;
    Bestiary loaded;

    bestiary_init(&bestiary);
    check_int("bestiary: starts empty", 0, bestiary_count(&bestiary));
    check_true("bestiary: unknown enemy is not known",
               !bestiary_is_known(&bestiary, 2));

    bestiary_record(&bestiary, 0);
    check_int("bestiary: the rat is recorded", 1, bestiary_count(&bestiary));
    check_true("bestiary: recorded enemy is known",
               bestiary_is_known(&bestiary, 0));

    remove(TEST_FILE);
    check_int("bestiary: saving writes the file", 1,
              bestiary_save(&bestiary, TEST_FILE));

    bestiary_init(&loaded);
    check_int("bestiary: loading an existing file succeeds", 1,
              bestiary_load(&loaded, TEST_FILE));
    check_int("bestiary: saved discoveries survive the round trip", 1,
              bestiary_count(&loaded));
    check_true("bestiary: loaded entry matches",
               bestiary_is_known(&loaded, 0));

    remove(TEST_FILE);
    bestiary_init(&loaded);
    check_int("bestiary: a missing file loads as empty", 0,
              bestiary_load(&loaded, TEST_FILE));
    check_int("bestiary: missing file leaves it empty", 0,
              bestiary_count(&loaded));
}

static void test_map(void)
{
    Map a;
    Map b;
    int same = 1;
    int every_floor = 1;
    int short_moves = 1;
    int crossings = 0;

    map_generate(&a, 123u);
    map_generate(&b, 123u);

    for (int f = 0; f < MAP_FLOORS; f++)
    {
        int any = 0;
        for (int c = 0; c < MAP_COLS; c++)
        {
            if (a.nodes[f][c].exists || b.nodes[f][c].exists)
            {
                any = 1;
            }
            if (a.nodes[f][c].exists != b.nodes[f][c].exists ||
                a.nodes[f][c].type != b.nodes[f][c].type ||
                a.nodes[f][c].edges != b.nodes[f][c].edges)
            {
                same = 0;
            }
        }
        if (!any)
        {
            every_floor = 0;
        }
    }

    check_true("map: the same seed rebuilds the same map", same);
    check_true("map: every floor has at least one node", every_floor);
    check_int("map: the boss sits at the top", NODE_BOSS,
              a.nodes[MAP_FLOORS - 1][MAP_COLS / 2].type);

    int floor0_all_battle = 1;
    for (int c = 0; c < MAP_COLS; c++)
    {
        if (a.nodes[0][c].exists && a.nodes[0][c].type != NODE_BATTLE)
        {
            floor0_all_battle = 0;
        }
    }
    check_true("map: the first floor is all battles", floor0_all_battle);

    int elites = 0;
    for (int f = 0; f < MAP_FLOORS; f++)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            if (a.nodes[f][c].exists && a.nodes[f][c].type == NODE_ELITE)
            {
                elites++;
            }
        }
    }
    check_true("map: at most five elite rooms", elites <= 5);

    for (int f = 0; f < MAP_FLOORS - 1; f++)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            for (int t = 0; t < MAP_COLS; t++)
            {
                if (!(a.nodes[f][c].edges & (1u << t)))
                {
                    continue;
                }
                if (t > c + 1 || t < c - 1)
                {
                    short_moves = 0;
                }
            }
        }
    }
    check_true("map: every route moves at most one column", short_moves);

    for (int f = 0; f < MAP_FLOORS - 1; f++)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            for (int t = 0; t < MAP_COLS; t++)
            {
                if (!(a.nodes[f][c].edges & (1u << t)))
                {
                    continue;
                }
                for (int c2 = 0; c2 < MAP_COLS; c2++)
                {
                    if (c2 == c)
                    {
                        continue;
                    }
                    for (int t2 = 0; t2 < MAP_COLS; t2++)
                    {
                        if (!(a.nodes[f][c2].edges & (1u << t2)))
                        {
                            continue;
                        }
                        if ((c < c2 && t > t2) || (c > c2 && t < t2))
                        {
                            crossings = 1;
                        }
                    }
                }
            }
        }
    }
    check_true("map: routes never cross", crossings == 0);

    int choices[MAP_COLS];
    map_reset_position(&a);
    int n = map_choices(&a, choices);
    check_true("map: the first floor offers a choice", n > 0);
    check_true("map: moving to a choice advances a floor",
               map_move(&a, choices[0]) && a.floor == 0);

    int unreachable = -1;
    for (int c = 0; c < MAP_COLS; c++)
    {
        int found = 0;
        int next[MAP_COLS];
        int m = map_choices(&a, next);
        for (int i = 0; i < m; i++)
        {
            if (next[i] == c)
            {
                found = 1;
            }
        }
        if (!found)
        {
            unreachable = c;
            break;
        }
    }
    if (unreachable >= 0)
    {
        check_true("map: moving to an unconnected column fails",
                   !map_move(&a, unreachable));
    }
}

static void test_enemies(void)
{
    const Enemy *rat = enemy_get(0);
    Rng rng;

    check_true("enemies: a valid id returns a table entry", rat != NULL);
    check_true("enemies: an invalid id returns NULL", enemy_get(99) == NULL);

    if (rat != NULL)
    {
        check_int("enemies: the rat is in the weak tier", TIER_WEAK, rat->tier);
        check_int("enemies: the rat applies gnaw", PD_GNAW, rat->debuff);
        check_int("enemies: the rat has one phase", 1, rat->phase_count);
    }

    rng_seed(&rng, 7u);
    check_true("enemies: the weak tier is populated",
               enemy_random_of_tier(&rng, TIER_WEAK) >= 0);
    check_true("enemies: the normal tier is populated",
               enemy_random_of_tier(&rng, TIER_NORMAL) >= 0);
    check_true("enemies: the elite tier is populated",
               enemy_random_of_tier(&rng, TIER_ELITE) >= 0);
    check_true("enemies: the boss tier is populated",
               enemy_random_of_tier(&rng, TIER_BOSS) >= 0);

    check_int("enemies: four weak encounters", 4, encounter_count(TIER_WEAK));
    check_int("enemies: eleven normal encounters", 11,
              encounter_count(TIER_NORMAL));
    check_int("enemies: four elite encounters", 4, encounter_count(TIER_ELITE));
    check_int("enemies: the last normal encounter is a pair", 2,
              encounter_at(TIER_NORMAL, 10)->count);
}

static void test_new_skills(void)
{
    Player player = player_new();
    Battle battle;
    SkillResult result;
    EnemyTurnResult turn;

    /* ------------------------------------------------------------ group set */
    start_test_battle(&battle, &player, 0, 0);
    (void)battle_add_enemy(&battle, 1, 0);
    battle_select_target(&battle, 1);
    result = battle_use_skill(&battle, SKILL_WHIRLWIND);
    check_int("skills: whirlwind hits the first enemy", 23,
              battle.enemies[0].hp);
    check_int("skills: whirlwind hits the second enemy", 21,
              battle.enemies[1].hp);
    check_int("skills: whirlwind reports both hits", 12, result.damage);

    start_test_battle(&battle, &player, 0, 0);
    (void)battle_add_enemy(&battle, 1, 0);
    ed_set(&battle.enemies[0].debuffs, ED_VULNERABLE, 1);
    check_int("skills: whirlwind pays extra against vulnerable", 18,
              battle_use_skill(&battle, SKILL_WHIRLWIND).damage);

    start_test_battle(&battle, &player, 0, 0);
    (void)battle_add_enemy(&battle, 1, 0);
    battle_use_skill(&battle, SKILL_CONTAGION);
    check_int("skills: contagion seeds the target", 2,
              ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));
    check_int("skills: contagion reaches the other enemy", 2,
              ed_get(&battle.enemies[1].debuffs, ED_VULNERABLE));

    start_test_battle(&battle, &player, 0, 0);
    (void)battle_add_enemy(&battle, 1, 0);
    ed_set(&battle.enemies[0].debuffs, ED_VULNERABLE, 1);
    battle_use_skill(&battle, SKILL_CONTAGION);
    check_int("skills: contagion upgrades from a seeded target", 4,
              ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));
    check_int("skills: contagion upgrades every enemy", 3,
              ed_get(&battle.enemies[1].debuffs, ED_VULNERABLE));

    start_test_battle(&battle, &player, 0, 0);
    (void)battle_add_enemy(&battle, 1, 0);
    ed_set(&battle.enemies[0].debuffs, ED_MARK, 1);
    result = battle_use_skill(&battle, SKILL_CHAIN_MARK);
    check_int("skills: chain mark hits every enemy", 8, result.damage);
    check_int("skills: chain mark marks the marked enemy", 1,
              ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));
    check_int("skills: chain mark skips the unmarked enemy", 0,
              ed_get(&battle.enemies[1].debuffs, ED_VULNERABLE));

    start_test_battle(&battle, &player, 0, 0);
    (void)battle_add_enemy(&battle, 1, 0);
    battle.enemies[0].intent = INTENT_ATTACK;
    battle.enemies[1].intent = INTENT_DEFEND;
    result = battle_use_skill(&battle, SKILL_CRUSHING_SWEEP);
    check_int("skills: crushing sweep punishes an attacker", 21,
              battle.enemies[0].hp);
    check_int("skills: crushing sweep only clips a defender", 23,
              battle.enemies[1].hp);
    check_int("skills: crushing sweep reports both hits", 12, result.damage);

    start_test_battle(&battle, &player, 0, 0);
    (void)battle_add_enemy(&battle, 1, 0);
    result = battle_use_skill(&battle, SKILL_DREAD_ROAR);
    check_int("skills: dread roar is used", 0, result.refused);
    check_int("skills: dread roar adds two vulnerable", 2,
              ed_get(&battle.enemies[1].debuffs, ED_VULNERABLE));
    check_int("skills: dread roar adds a mark", 1,
              ed_get(&battle.enemies[0].debuffs, ED_MARK));
    check_int("skills: dread roar cannot be reused", 1,
              battle_use_skill(&battle, SKILL_DREAD_ROAR).refused);

    /* ---------------------------------------------------------- bulwark set */
    start_test_battle(&battle, &player, 0, 0);
    battle_use_skill(&battle, SKILL_GUARD);
    result = battle_use_skill(&battle, SKILL_SHIELD_BASH);
    check_int("skills: shield bash cashes the shield", 10, result.damage);
    check_int("skills: shield bash spends the shield", 0,
              battle.player_shield);
    check_int("skills: shield bash hurts the enemy", 19,
              battle.enemies[0].hp);

    start_test_battle(&battle, &player, 0, 0);
    battle_use_skill(&battle, SKILL_THORNS_STANCE);
    check_int("skills: thorns stance arms the thorns", 8, battle.thorns);
    battle.enemies[0].action = ACTION_ATTACK;
    turn = enemy_turn_once(&battle);
    check_int("skills: thorns stance still takes the hit", 8, turn.damage);
    check_int("skills: thorns stance bites the attacker", 21,
              battle.enemies[0].hp);
    check_int("skills: thorns stance expires after the turn", 0,
              battle.thorns);

    start_test_battle(&battle, &player, 0, 0);
    result = battle_use_skill(&battle, SKILL_BULWARK);
    check_int("skills: bulwark gives 12 shield", 12, result.shield);
    check_int("skills: bulwark stores the shield", 12, battle.player_shield);
    check_int("skills: bulwark marks the shield persistent", 1,
              battle.shield_persist);
    battle.enemies[0].action = ACTION_DEFEND;
    enemy_turn_once(&battle);
    check_int("skills: the bulwark shield survives the enemy turn", 12,
              battle.player_shield);

    start_test_battle(&battle, &player, 0, 0);
    battle.player_shield = 10;
    result = battle_use_skill(&battle, SKILL_CRUSHING_WEIGHT);
    check_int("skills: crushing weight hits 15 behind a shield", 15,
              result.damage);
    check_int("skills: crushing weight adds a mark behind a shield", 1,
              ed_get(&battle.enemies[0].debuffs, ED_MARK));

    start_test_battle(&battle, &player, 0, 0);
    result = battle_use_skill(&battle, SKILL_CRUSHING_WEIGHT);
    check_int("skills: crushing weight hits 5 without a shield", 5,
              result.damage);
    check_int("skills: crushing weight adds no mark without a shield", 0,
              ed_get(&battle.enemies[0].debuffs, ED_MARK));

    /* --------------------------------------------------------- enfeeble set */
    start_test_battle(&battle, &player, 0, 0);
    result = battle_use_skill(&battle, SKILL_WEAKENING_BLOW);
    check_int("skills: weakening blow deals 6", 6, result.damage);
    check_int("skills: weakening blow adds two weak", 2,
              ed_get(&battle.enemies[0].debuffs, ED_WEAK));

    start_test_battle(&battle, &player, 0, 0);
    battle.enemies[0].intent = INTENT_ATTACK;
    battle_use_skill(&battle, SKILL_DISARM);
    check_int("skills: disarm adds two weak", 2,
              ed_get(&battle.enemies[0].debuffs, ED_WEAK));
    check_int("skills: disarm adds vulnerable to an attacker", 1,
              ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));

    start_test_battle(&battle, &player, 0, 0);
    battle.enemies[0].intent = INTENT_DEFEND;
    battle_use_skill(&battle, SKILL_DISARM);
    check_int("skills: disarm adds no vulnerable to a defender", 0,
              ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));

    start_test_battle(&battle, &player, 0, 0);
    result = battle_use_skill(&battle, SKILL_MISDIRECT);
    check_int("skills: misdirect gives 6 shield", 6, result.shield);
    check_int("skills: misdirect arms the forced defend", 1,
              battle.enemies[0].forced_defend);
    battle.enemies[0].action = ACTION_ATTACK;
    {
        EnemyTurnResult turn = enemy_turn_once(&battle);

        check_int("skills: misdirect rewrites the queued action", ACTION_DEFEND,
                  turn.action);
        check_int("skills: misdirect clears the forced flag", 0,
                  battle.enemies[0].forced_defend);
    }

    /* ------------------------------------------------------- mark support set */
    start_test_battle(&battle, &player, 0, 0);
    result = battle_use_skill(&battle, SKILL_BRAND);
    check_int("skills: brand deals 3", 3, result.damage);
    check_int("skills: brand adds a mark", 1,
              ed_get(&battle.enemies[0].debuffs, ED_MARK));
    check_int("skills: brand adds vulnerable", 1,
              ed_get(&battle.enemies[0].debuffs, ED_VULNERABLE));

    start_test_battle(&battle, &player, 0, 0);
    ed_set(&battle.enemies[0].debuffs, ED_MARK, 1);
    check_int("skills: seal needs two marks", 1,
              battle_use_skill(&battle, SKILL_SEAL).refused);
    check_int("skills: a refused seal keeps the mark", 1,
              ed_get(&battle.enemies[0].debuffs, ED_MARK));

    start_test_battle(&battle, &player, 0, 0);
    ed_set(&battle.enemies[0].debuffs, ED_MARK, 2);
    result = battle_use_skill(&battle, SKILL_SEAL);
    check_int("skills: seal is used", 0, result.refused);
    check_int("skills: seal spends both marks", 0,
              ed_get(&battle.enemies[0].debuffs, ED_MARK));
    check_int("skills: seal disables the ability for two turns", 2,
              battle.enemies[0].ability_disabled);
    battle.enemies[0].action = ACTION_DEFEND;
    enemy_turn_once(&battle);
    check_int("skills: the seal counts down", 1,
              battle.enemies[0].ability_disabled);

    /* ------------------------------------------------------------- tempo set */
    start_test_battle(&battle, &player, 0, 0);
    result = battle_use_skill(&battle, SKILL_OVERCHARGE);
    check_int("skills: overcharge is used", 0, result.refused);
    check_int("skills: overcharge arms the next skill", 1, battle.overcharge);
    check_int("skills: overcharge doubles the next skill", 20,
              battle_use_skill(&battle, SKILL_STRIKE).damage);
    check_int("skills: overcharge is spent", 0, battle.overcharge);

    start_test_battle(&battle, &player, 0, 0);
    battle_use_skill(&battle, SKILL_STRIKE);
    result = battle_use_skill(&battle, SKILL_ECHO);
    check_int("skills: echo repeats the last damage", 10, result.damage);
    check_int("skills: echo deals the repeated damage", 9,
              battle.enemies[0].hp);

    start_test_battle(&battle, &player, 0, 0);
    battle_use_skill(&battle, SKILL_GUARD);
    result = battle_use_skill(&battle, SKILL_ECHO);
    check_int("skills: echo repeats the last shield", 10, result.shield);
    check_int("skills: echo stores the repeated shield", 20,
              battle.player_shield);

    start_test_battle(&battle, &player, 0, 0);
    result = battle_use_skill(&battle, SKILL_MOMENTUM);
    check_int("skills: momentum deals 4", 4, result.damage);
    check_int("skills: momentum arms the next skill", 8,
              battle.next_skill_bonus);
    check_int("skills: momentum pays on the next skill", 18,
              battle_use_skill(&battle, SKILL_STRIKE).damage);
    check_int("skills: momentum is spent", 0, battle.next_skill_bonus);
}

static void test_new_mechanics(void)
{
    Player player = player_new();
    Battle battle;
    EnemyTurnResult turn;

    start_test_battle(&battle, &player, 0, 0);
    pd_set(&battle.debuffs, PD_MIRE, 1);
    check_int("mechanics: mire cuts skill damage by 2 per stack", 8,
              battle_use_skill(&battle, SKILL_STRIKE).damage);
    check_int("mechanics: mire fades after the player acts", 0,
              pd_get(&battle.debuffs, PD_MIRE));

    start_test_battle(&battle, &player, 0, 0);
    pd_set(&battle.debuffs, PD_MIRE, 2);
    check_int("mechanics: two mire stacks cut 4 damage", 6,
              battle_use_skill(&battle, SKILL_STRIKE).damage);

    start_test_battle(&battle, &player, 0, 0);
    pd_set(&battle.debuffs, PD_SUNDER, 1);
    check_int("mechanics: sunder cuts 3 shield per stack", 7,
              battle_use_skill(&battle, SKILL_GUARD).shield);
    check_int("mechanics: the reduced shield is stored", 7,
              battle.player_shield);

    start_test_battle(&battle, &player, 0, 0);
    pd_set(&battle.debuffs, PD_SUNDER, 2);
    check_int("mechanics: two sunder stacks cut 6 shield", 4,
              battle_use_skill(&battle, SKILL_GUARD).shield);

    start_test_battle(&battle, &player, 0, 0);
    player.stats.hp = player.stats.max_hp;
    pd_set(&battle.debuffs, PD_RETRIBUTION, 1);
    battle_use_skill(&battle, SKILL_STRIKE);
    check_int("mechanics: retribution costs 2 health per stack", 54,
              player.stats.hp);
    check_int("mechanics: retribution fades after the player acts", 0,
              pd_get(&battle.debuffs, PD_RETRIBUTION));

    start_test_battle(&battle, &player, 0, 0);
    player.stats.hp = player.stats.max_hp;
    pd_set(&battle.debuffs, PD_PLAGUE, 2);
    battle.enemies[0].action = ACTION_ATTACK;
    turn = enemy_turn_once(&battle);
    check_int("mechanics: plague adds 2 taken damage per stack", 12,
              turn.damage);
    check_int("mechanics: plague damage reaches health", 44, player.stats.hp);

    start_test_battle(&battle, &player, 0, 0);
    player.stats.hp = player.stats.max_hp;
    pd_set(&battle.debuffs, PD_GNAW, 2);
    battle.enemies[0].action = ACTION_DEFEND;
    turn = enemy_turn_once(&battle);
    check_int("mechanics: gnaw ticks 2 damage per stack at turn end", 52,
              player.stats.hp);
    check_int("mechanics: gnaw survives the enemy turn", 2,
              pd_get(&battle.debuffs, PD_GNAW));
    battle_use_skill(&battle, SKILL_STRIKE);
    check_int("mechanics: gnaw fades after the player acts", 1,
              pd_get(&battle.debuffs, PD_GNAW));

    start_test_battle(&battle, &player, 0, 0);
    player.stats.hp = player.stats.max_hp;
    ed_set(&battle.enemies[0].debuffs, ED_WEAK, 1);
    battle.enemies[0].action = ACTION_ATTACK;
    turn = enemy_turn_once(&battle);
    check_int("mechanics: enemy weak cuts its attack by 25%", 6, turn.damage);
    check_int("mechanics: the weakened hit leaves 50 health", 50,
              player.stats.hp);
    check_int("mechanics: enemy weak fades at the end of its turn", 0,
              ed_get(&battle.enemies[0].debuffs, ED_WEAK));
}

static void test_encounters(void)
{
    Player player = player_new();
    Battle battle;
    const Encounter *pair;
    Rng rng;

    check_int("encounters: four weak entries", 4, encounter_count(TIER_WEAK));
    check_int("encounters: eleven normal entries", 11,
              encounter_count(TIER_NORMAL));
    check_int("encounters: four elite entries", 4,
              encounter_count(TIER_ELITE));
    check_int("encounters: one boss entry", 1, encounter_count(TIER_BOSS));

    pair = encounter_at(TIER_NORMAL, 10);
    check_true("encounters: the last normal entry is a pair",
               pair != NULL && pair->count == 2);
    if (pair != NULL && pair->count == 2)
    {
        check_int("encounters: the pair starts with the jailer", 14,
                  pair->ids[0]);
        check_int("encounters: the pair ends with the convict", 15,
                  pair->ids[1]);
    }

    {
        unsigned char bag[4];
        int seen[4];
        int covered = 1;
        int pick;

        memset(bag, 0, sizeof bag);
        memset(seen, 0, sizeof seen);
        rng_seed(&rng, 1234u);

        for (int i = 0; i < 4; i++)
        {
            pick = enemy_bag_pick(bag, 4, &rng);
            if (pick < 0 || pick >= 4)
            {
                covered = 0;
                continue;
            }
            seen[pick]++;
        }
        for (int i = 0; i < 4; i++)
        {
            if (seen[i] != 1)
            {
                covered = 0;
            }
        }
        check_true("encounters: the elite bag covers every index once",
                   covered);

        pick = enemy_bag_pick(bag, 4, &rng);
        check_true("encounters: the elite bag resets after a full cycle",
                   pick >= 0 && pick < 4 && bag[pick] == 1);
    }

    rng_seed(&g_test_rng, 12345u);
    if (pair != NULL)
    {
        battle_start_encounter(&battle, &player, &g_test_rng, pair, 0);
        check_int("encounters: the pair starts two monsters", 2,
                  battle.enemy_count);
        check_int("encounters: both pair monsters are alive", 2,
                  battle_alive_count(&battle));
        check_int("encounters: the first monster is the jailer", 14,
                  battle.enemies[0].enemy_id);
        check_int("encounters: the second monster is the convict", 15,
                  battle.enemies[1].enemy_id);
    }
}

static void test_boss(void)
{
    Player player = player_new();
    Battle battle;
    EnemyTurnResult turn;

    check_int("boss: the vault warden is enemy 20", 20, enemy_get(20)->id);
    check_int("boss: has 180 HP", 180, enemy_get(20)->hp);
    check_int("boss: has three phases", 3, enemy_get(20)->phase_count);

    start_test_battle(&battle, &player, 20, 0);
    check_int("boss: starts at full health", 180, battle.enemies[0].hp);
    check_int("boss: starts in phase zero", 0, battle.enemies[0].phase);

    battle.enemies[0].hp = 118; /* 65% of 180: crosses the 66% line */
    battle.enemies[0].action = ACTION_DEFEND;
    enemy_turn_once(&battle);
    check_int("boss: below 66% enters phase one", 1, battle.enemies[0].phase);

    battle.enemies[0].hp = 59; /* 32% of 180: crosses the 33% line */
    battle.enemies[0].action = ACTION_DEFEND;
    enemy_turn_once(&battle);
    check_int("boss: below 33% enters phase two", 2, battle.enemies[0].phase);

    /* The random-buff ability rolls one of the five unit buffs. Run it
     * repeatedly: every use must report a buff and change the unit. */
    start_test_battle(&battle, &player, 20, 0);
    {
        int reported = 0;
        int changed = 0;

        for (int i = 0; i < 12; i++)
        {
            int atk = battle.enemies[0].atk_bonus;
            int armor = battle.enemies[0].armor;
            int regen = battle.enemies[0].regen;
            int riposte = battle.enemies[0].riposte;
            int whisper = battle.enemies[0].whisper;

            battle.enemies[0].action = ACTION_ABILITY;
            turn = enemy_turn_once(&battle);

            if (turn.random_buff >= 0 && turn.random_buff < 5)
            {
                reported++;
            }
            if (battle.enemies[0].atk_bonus != atk ||
                battle.enemies[0].armor != armor ||
                battle.enemies[0].regen != regen ||
                battle.enemies[0].riposte != riposte ||
                battle.enemies[0].whisper != whisper)
            {
                changed++;
            }
        }
        check_int("boss: the random ability reports a buff", 12, reported);
        check_int("boss: the random ability changes the unit", 12, changed);
    }

    /* Attacks and defends both roll for a random player debuff. */
    start_test_battle(&battle, &player, 20, 0);
    {
        int attacks = 0;
        int defends = 0;

        for (int i = 0; i < 20; i++)
        {
            player.stats.hp = player.stats.max_hp;
            battle.enemies[0].action = ACTION_ATTACK;
            turn = enemy_turn_once(&battle);
            if (turn.debuff_id >= 0)
            {
                attacks++;
            }

            player.stats.hp = player.stats.max_hp;
            battle.enemies[0].action = ACTION_DEFEND;
            turn = enemy_turn_once(&battle);
            if (turn.debuff_id >= 0)
            {
                defends++;
            }
        }
        check_true("boss: attacks can attach a player debuff", attacks > 0);
        check_true("boss: defends can attach a player debuff", defends > 0);
    }
}

static void test_events(void)
{
    Rng rng;

    check_int("events: eight events", 8, event_count());
    check_true("events: the first event is the sealed scroll",
               strcmp(event_get(0)->name, "Sealed Scroll") == 0);

    {
        int all_sum_100 = 1;

        for (int id = 0; id < event_count(); id++)
        {
            const EventDef *event = event_get(id);

            for (int o = 0; o < event->option_count; o++)
            {
                const EventOption *option = &event->options[o];
                int sum = 0;

                for (int k = 0; k < option->outcome_count; k++)
                {
                    sum += option->outcomes[k].weight;
                }
                if (sum != 100)
                {
                    all_sum_100 = 0;
                }
            }
        }
        check_true("events: every option's outcome weights sum to 100",
                   all_sum_100);
    }

    {
        unsigned char bag[EVENT_COUNT];
        int seen[EVENT_COUNT];
        int covered = 1;
        int pick;

        memset(bag, 0, sizeof bag);
        memset(seen, 0, sizeof seen);
        rng_seed(&rng, 4242u);

        for (int i = 0; i < EVENT_COUNT; i++)
        {
            pick = event_bag_pick(bag, &rng);
            if (pick < 0 || pick >= EVENT_COUNT)
            {
                covered = 0;
                continue;
            }
            seen[pick]++;
        }
        for (int i = 0; i < EVENT_COUNT; i++)
        {
            if (seen[i] != 1)
            {
                covered = 0;
            }
        }
        check_true("events: the bag shows every event once", covered);

        pick = event_bag_pick(bag, &rng);
        check_true("events: the bag resets when it is empty",
                   pick >= 0 && pick < EVENT_COUNT && bag[pick] == 1);
    }

    rng_seed(&rng, 777u);
    {
        int non_null = 1;
        int own_only = 1;

        for (int id = 0; id < event_count(); id++)
        {
            const EventDef *event = event_get(id);

            for (int o = 0; o < event->option_count; o++)
            {
                const EventOption *option = &event->options[o];

                for (int roll = 0; roll < 25; roll++)
                {
                    const EventOutcome *outcome =
                        event_roll_outcome(option, &rng);

                    if (outcome == NULL)
                    {
                        non_null = 0;
                    }
                    else if (outcome < option->outcomes ||
                             outcome >= option->outcomes +
                                            option->outcome_count)
                    {
                        own_only = 0;
                    }
                }
            }
        }
        check_true("events: every roll returns an outcome", non_null);
        check_true("events: a roll picks one of the option's outcomes",
                   own_only);
    }

    {
        EventOption empty;

        memset(&empty, 0, sizeof empty);
        check_true("events: rolling an empty option returns NULL",
                   event_roll_outcome(&empty, &rng) == NULL);
        check_true("events: rolling a NULL option returns NULL",
                   event_roll_outcome(NULL, &rng) == NULL);
    }
}

static void test_i18n(void)
{
    i18n_set_language(LANGUAGE_EN);
    check_true("i18n: English is the default", i18n_language() == LANGUAGE_EN);
    check_true("i18n: English strings pass through unchanged",
               strcmp(i18n_text("Strike"), "Strike") == 0);
    check_true("i18n: an unknown string falls back to English",
               strcmp(i18n_text("not a game string"), "not a game string") == 0);

    i18n_set_language(LANGUAGE_ZH);
    check_true("i18n: a skill name is translated",
               strcmp(i18n_text("Strike"), "打击") == 0);
    check_true("i18n: the catalogue covers a monster name",
               strcmp(i18n_text(enemy_get(0)->name), "瘦鼠") == 0);
    check_true("i18n: the catalogue covers an event name",
               strcmp(i18n_text(event_get(0)->name), "密封卷轴") == 0);
    check_true("i18n: translated formats keep their placeholders",
               strcmp(i18n_text("You gain %d shield.\n"), "你获得 %d 点护盾。\n") == 0);
    check_true("i18n: the English plural suffix is dropped in Chinese",
               strcmp(i18n_text("s"), "") == 0);

    i18n_set_language(LANGUAGE_EN);
    check_true("i18n: switching back restores English",
               strcmp(i18n_text("Strike"), "Strike") == 0);
}

int main(void)
{
    printf("Running The Vault tests\n\n");

    test_rng();
    test_character();
    test_combat();
    test_intents();
    test_skills();
    test_blood_price();
    test_monster_rules();
    test_loadout();
    test_battle();
    test_slime();
    test_items();
    test_potions_in_battle();
    test_bestiary();
    test_map();
    test_enemies();
    test_new_skills();
    test_new_mechanics();
    test_encounters();
    test_boss();
    test_events();
    test_i18n();

    printf("\nTests run: %d\n", tests_run);
    printf("Tests failed: %d\n", tests_failed);

    if (tests_failed == 0)
    {
        printf("All tests passed.\n");
        return 0;
    }

    printf("Some tests failed.\n");
    return 1;
}

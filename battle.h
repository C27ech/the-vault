#ifndef BATTLE_H
#define BATTLE_H

#include "character.h"
#include "enemies.h"
#include "enemy_ai.h"
#include "items.h"
#include "rng.h"
#include "skills.h"
#include "status.h"

#define MAX_ENEMIES 4
#define NO_TARGET (-1)

typedef enum
{
    ACTION_ATTACK = 0,
    ACTION_DEFEND,
    ACTION_ABILITY,
    ACTION_DEBUFF
} EnemyActionKind;

typedef struct
{
    int enemy_id;
    int max_hp;
    int hp;
    int shield;
    EnemyDebuffs debuffs;

    int atk_bonus;        /* attack growth */
    int armor;            /* flat damage reduction */
    int regen;
    int riposte;
    int whisper;          /* boss: extra attach chance */

    int ability_active;
    int ability_disabled; /* turns the ability stays sealed */
    int ability_used;     /* one-shot abilities (fortify) */
    int stunned;
    int forced_defend;
    int phased;           /* intangible until its next action */
    int split_left;
    int phase;
    int elite;

    EnemyActionKind action;
    Intent intent;
    EnemyBrain brain;
} EnemyUnit;

typedef struct
{
    int damage;
    int shield;
    int bonus;
    int piercing;
    int refused;   /* cost not met, no target, or already used */
    int nullified; /* the target lost its next action */
} SkillResult;

typedef struct
{
    Player *player;
    Rng *rng;

    EnemyUnit enemies[MAX_ENEMIES];
    int enemy_count;
    int target;

    int player_shield;
    PlayerDebuffs debuffs;

    int counter_ready;
    int guard_halve;
    int mark_double_ready;
    int mark_guard_ready;
    int guess_intent;
    int guess_enemy;
    unsigned long locked_mask;
    const SkillId *loadout;
    int loadout_count;

    int ability_active;
    int ability_skip_tick;
    unsigned long long ability_used;

    int overcharge;
    int next_skill_bonus;
    int thorns;
    int shield_persist;
    int last_damage;
    int last_shield;
    int extra_actions;

    int rising_bonus;
    int turn;
} Battle;

typedef struct
{
    int enemy_index;
    EnemyActionKind action;
    int damage;
    int shield;
    int buff;
    int debuff;
    int stunned;
    int blocked;      /* Mark Ward ate the hit */
    int guess_hit;    /* Cold Read guessed this action */
    int locked;       /* how many player skills were locked */
    int healed;
    int phased;
    int split;
    int random_buff;  /* EnemyBuff id, or -1 */
    int debuff_id;    /* PlayerDebuff id, or -1 */
} EnemyTurnResult;

void battle_start(Battle *battle, Player *player, Rng *rng, int enemy_id, int elite);

/* Starts a battle from an encounter entry (one or two monsters). */
void battle_start_encounter(Battle *battle, Player *player, Rng *rng,
                            const Encounter *encounter, int elite);

/* The skills the player carries, so a monster can lock some of them. The array
 * has to outlive the battle. */
void battle_set_loadout(Battle *battle, const SkillId loadout[], int count);

/* 1 when the skill definition contains an effect of that kind. */
int skill_has_effect(const SkillDef *def, SkillEffectKind kind);

/* 1 when the slot is locked for this turn. */
int battle_skill_locked(const Battle *battle, int slot);

/* Adds another enemy to the battle. Returns its index, or -1 when full. */
int battle_add_enemy(Battle *battle, int enemy_id, int elite);

void battle_select_target(Battle *battle, int index);
int battle_target_index(const Battle *battle);
int battle_alive_count(const Battle *battle);

/* Resolves one player skill against the selected target. */
SkillResult battle_use_skill(Battle *battle, SkillId id);

/* Cold Read asks the player to name the target's next intent. -1 clears it. */
void battle_set_guess(Battle *battle, Intent intent);

/* Potions are free actions, so they never end the turn. Returns 0 when there
 * is no target or the potion does nothing. */
int battle_use_potion(Battle *battle, Potion potion);

/* Every living enemy acts, then the round ends. Returns how many results were
 * written. */
int battle_enemy_turns(Battle *battle, EnemyTurnResult out[], int max);

/* 1 = all enemies defeated, -1 = player defeated, 0 = ongoing. */
int battle_result(const Battle *battle);

const char *battle_enemy_name(const Battle *battle, int index);

#endif

#ifndef GAME_H
#define GAME_H

#include "battle.h"
#include "events.h"
#include "bestiary.h"
#include "character.h"
#include "items.h"
#include "map.h"
#include "rng.h"

typedef enum
{
    STATE_MAIN_MENU = 0,
    STATE_LANGUAGE,
    STATE_MAP,
    STATE_ROOM,
    STATE_BATTLE,
    STATE_REWARD,
    STATE_EVENT,
    STATE_INVENTORY,
    STATE_BESTIARY,
    STATE_GAME_OVER,
    STATE_VICTORY,
    STATE_EXIT
} AppState;

typedef struct
{
    Player player;
    Potions potions;
    Bestiary bestiary;
    Rng rng;
    Map map;
    Battle battle;

    SkillId loadout[SKILL_SLOTS];
    int loadout_count;

    AppState state;
    int battles_won;

    unsigned char elite_bag[4];
    unsigned char event_bag[EVENT_COUNT];
} Game;

void game_init(Game *game, unsigned seed);

/* Runs the FSM until STATE_EXIT. Returns 0 on a normal exit. */
int game_run(Game *game);

#endif

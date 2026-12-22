#ifndef EVENTS_H
#define EVENTS_H

#include "rng.h"
#include "skills.h"

#define EVENT_COUNT 8
#define EVENT_OPTIONS_MAX 3
#define EVENT_OUTCOMES_MAX 3
#define EVENT_EFFECTS_MAX 3

/* What an outcome does when it resolves. Effects are applied by game.c because
 * they touch the run state (health, potions, skills, battles). */
typedef enum
{
    EE_NONE = 0,
    EE_HEAL,          /* value: heal current HP */
    EE_LOSE_HP,       /* value: lose current HP */
    EE_GAIN_MAX_HP,   /* value: raise max HP (and heal by the same amount) */
    EE_LOSE_MAX_HP,   /* value: lower max HP */
    EE_GAIN_POTION,   /* value: 0 normal, 1 rare */
    EE_SKILL_CHOICE,  /* value: number of random reward skills offered */
    EE_GRANT_SKILL,   /* value: one specific SkillId */
    EE_START_BATTLE,  /* value unused: a normal battle follows */
    EE_COIN_FLIP      /* value: max HP gained on a win, HP lost on a loss */
} EventEffectKind;

typedef struct
{
    EventEffectKind kind;
    int value;
} EventEffect;

typedef struct
{
    int weight; /* percent; outcomes within an option sum to 100 */
    EventEffect effects[EVENT_EFFECTS_MAX];
    int effect_count;
    const char *text;
} EventOutcome;

typedef struct
{
    const char *label;
    EventOutcome outcomes[EVENT_OUTCOMES_MAX];
    int outcome_count;
    int max_uses; /* 0 = one use; 3 = the gambler's coin */
} EventOption;

typedef struct
{
    const char *name;
    const char *text;
    EventOption options[EVENT_OPTIONS_MAX];
    int option_count;
} EventDef;

const EventDef *event_get(int id);
int event_count(void);

/* No-repeat bag over the 8 events: returns an index not yet in the bag and
 * marks it used. The bag is reset only when every entry has been seen. */
int event_bag_pick(unsigned char bag[], Rng *rng);

/* Rolls one outcome of an option by weight. Returns NULL if the option has no
 * outcomes. */
const EventOutcome *event_roll_outcome(const EventOption *option, Rng *rng);

#endif

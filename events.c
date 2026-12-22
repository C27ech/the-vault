#include <stddef.h>

#include "events.h"

/* events.c is pure data plus the two small helpers declared in events.h. The
 * effects themselves are applied by game.c because they touch the run state
 * (health, potions, skills and battles); this table only describes them.
 *
 * Every option's outcome weights sum to 100. A max_uses of 0 means "one use";
 * only the gambler's coin sets a larger cap. */

/* Effect constructors keep one outcome per line block readable. */
#define FX_NONE             {EE_NONE, 0}
#define FX_HEAL(v)          {EE_HEAL, (v)}
#define FX_LOSE_HP(v)       {EE_LOSE_HP, (v)}
#define FX_GAIN_MAX_HP(v)   {EE_GAIN_MAX_HP, (v)}
#define FX_LOSE_MAX_HP(v)   {EE_LOSE_MAX_HP, (v)}
#define FX_NORMAL_POTION    {EE_GAIN_POTION, 0}
#define FX_RARE_POTION      {EE_GAIN_POTION, 1}
#define FX_SKILL_CHOICE(n)  {EE_SKILL_CHOICE, (n)}
#define FX_GRANT_SKILL(s)   {EE_GRANT_SKILL, (s)}
#define FX_START_BATTLE     {EE_START_BATTLE, 0}

static const EventDef EVENTS[EVENT_COUNT] = {
    /* ---------------------------------------------------------- Sealed Scroll
     * A deterministic price for one of the two event-only skills. */
    [0] = {
        .name = "Sealed Scroll",
        .text = "A sealed scroll rests on a stone pedestal. The wax is still "
                "warm, and the runes cut into the parchment seem to drink the "
                "torchlight. A voice in your head whispers that it only asks "
                "for a little blood.",
        .options = {
            [0] = {
                .label = "Leave it alone",
                .outcomes = {
                    [0] = {
                        .weight = 100,
                        .effects = {FX_NONE},
                        .effect_count = 1,
                        .text = "You step away from the pedestal. The whispering "
                                "fades, and the scroll waits for the next traveler."
                    }
                },
                .outcome_count = 1,
                .max_uses = 0
            },
            [1] = {
                .label = "Pay 8 max HP for Blood Blade",
                .outcomes = {
                    [0] = {
                        .weight = 100,
                        .effects = {FX_LOSE_MAX_HP(8),
                                    FX_GRANT_SKILL(SKILL_BLOOD_BLADE)},
                        .effect_count = 2,
                        .text = "You press your palm to the scroll. Eight years "
                                "of life drain into the ink, and a crimson blade "
                                "takes shape in your hand. You learned Blood Blade."
                    }
                },
                .outcome_count = 1,
                .max_uses = 0
            },
            [2] = {
                .label = "Pay 8 max HP for Blood Ward",
                .outcomes = {
                    [0] = {
                        .weight = 100,
                        .effects = {FX_LOSE_MAX_HP(8),
                                    FX_GRANT_SKILL(SKILL_BLOOD_WARD)},
                        .effect_count = 2,
                        .text = "You press your palm to the scroll. Eight years "
                                "of life drain into the ink, and a shield of "
                                "hardened blood closes around your arm. You "
                                "learned Blood Ward."
                    }
                },
                .outcome_count = 1,
                .max_uses = 0
            }
        },
        .option_count = 3
    },

    /* --------------------------------------------------------------- Peddler
     * Small heal for free, or pay 6 HP to pick from five random skills. */
    [1] = {
        .name = "Peddler",
        .text = "A peddler with too many teeth waves you over to a cart full "
                "of odds and ends. 'You look half dead,' he says. 'I can fix "
                "that, or I can make you stronger. Everything has a price.'",
        .options = {
            [0] = {
                .label = "Leave",
                .outcomes = {
                    [0] = {
                        .weight = 100,
                        .effects = {FX_NONE},
                        .effect_count = 1,
                        .text = "You wave the peddler away and keep walking. He "
                                "calls after you, but you do not look back."
                    }
                },
                .outcome_count = 1,
                .max_uses = 0
            },
            [1] = {
                .label = "Rest and recover",
                .outcomes = {
                    [0] = {
                        .weight = 100,
                        .effects = {FX_HEAL(8)},
                        .effect_count = 1,
                        .text = "The peddler shares a thin soup and lets you sit "
                                "by his fire. You recover 8 HP."
                    }
                },
                .outcome_count = 1,
                .max_uses = 0
            },
            [2] = {
                .label = "Pay 6 HP for a skill",
                .outcomes = {
                    [0] = {
                        .weight = 100,
                        .effects = {FX_LOSE_HP(6), FX_SKILL_CHOICE(5)},
                        .effect_count = 2,
                        .text = "The peddler cuts your arm and reads the blood, "
                                "then grins and offers you a choice of "
                                "techniques. You lose 6 HP and pick one skill."
                    }
                },
                .outcome_count = 1,
                .max_uses = 0
            }
        },
        .option_count = 3
    },

    /* -------------------------------------------------------------- Old Dice
     * Cheap gamble for potions; the only losing face costs 6 HP. */
    [2] = {
        .name = "Old Dice",
        .text = "A pair of bone dice sits on a rotting table. A faded sign "
                "reads: 'Roll for fortune. No refunds.' There is nobody around "
                "to stop you.",
        .options = {
            [0] = {
                .label = "Leave",
                .outcomes = {
                    [0] = {
                        .weight = 100,
                        .effects = {FX_NONE},
                        .effect_count = 1,
                        .text = "You leave the dice where they lie. Fortune is "
                                "not worth the trouble today."
                    }
                },
                .outcome_count = 1,
                .max_uses = 0
            },
            [1] = {
                .label = "Roll the dice",
                .outcomes = {
                    [0] = {
                        .weight = 40,
                        .effects = {FX_RARE_POTION},
                        .effect_count = 1,
                        .text = "The dice come up double sixes. A rare potion "
                                "materializes in your pack."
                    },
                    [1] = {
                        .weight = 35,
                        .effects = {FX_NORMAL_POTION},
                        .effect_count = 1,
                        .text = "The dice come up a modest pair. A normal potion "
                                "appears in your pack."
                    },
                    [2] = {
                        .weight = 25,
                        .effects = {FX_LOSE_HP(6)},
                        .effect_count = 1,
                        .text = "The dice come up snake eyes. A spectral blade "
                                "slashes your side for 6 damage."
                    }
                },
                .outcome_count = 3,
                .max_uses = 0
            }
        },
        .option_count = 2
    },

    /* ----------------------------------------------------------- Blood Altar
     * The 10 HP price lives in both outcomes: the option always pays it. */
    [3] = {
        .name = "Blood Altar",
        .text = "A stone altar with a rusted basin waits in the middle of the "
                "chamber. The basin is empty, but the runes around it glow "
                "faintly. A plaque reads: 'Give blood, and the altar may give "
                "more back.'",
        .options = {
            [0] = {
                .label = "Leave",
                .outcomes = {
                    [0] = {
                        .weight = 100,
                        .effects = {FX_NONE},
                        .effect_count = 1,
                        .text = "You leave the altar untouched. The runes dim "
                                "behind you."
                    }
                },
                .outcome_count = 1,
                .max_uses = 0
            },
            [1] = {
                .label = "Offer 10 HP",
                .outcomes = {
                    [0] = {
                        .weight = 55,
                        .effects = {FX_LOSE_HP(10), FX_GAIN_MAX_HP(10)},
                        .effect_count = 2,
                        .text = "Your blood fills the basin. The runes flare, "
                                "and new vigor surges through you. Max HP +10."
                    },
                    [1] = {
                        .weight = 45,
                        .effects = {FX_LOSE_HP(10), FX_NONE},
                        .effect_count = 2,
                        .text = "Your blood fills the basin, and nothing "
                                "answers. You staunch the wound and walk away "
                                "10 HP lighter."
                    }
                },
                .outcome_count = 2,
                .max_uses = 0
            }
        },
        .option_count = 2
    },

    /* -------------------------------------------------------- Abandoned Camp
     * A safe heal most of the time; sometimes a normal battle interrupts it. */
    [4] = {
        .name = "Abandoned Camp",
        .text = "A cold campfire and a torn tent mark an abandoned camp. The "
                "coals are still faintly warm, and no one has claimed the "
                "place. It might be safe to rest here.",
        .options = {
            [0] = {
                .label = "Leave",
                .outcomes = {
                    [0] = {
                        .weight = 100,
                        .effects = {FX_NONE},
                        .effect_count = 1,
                        .text = "You leave the camp behind and press on into "
                                "the dark."
                    }
                },
                .outcome_count = 1,
                .max_uses = 0
            },
            [1] = {
                .label = "Rest",
                .outcomes = {
                    [0] = {
                        .weight = 70,
                        .effects = {FX_HEAL(14)},
                        .effect_count = 1,
                        .text = "You rest by the embers and recover 14 HP."
                    },
                    [1] = {
                        .weight = 30,
                        .effects = {FX_START_BATTLE},
                        .effect_count = 1,
                        .text = "You close your eyes, and wake to something "
                                "growling at the edge of the firelight. Battle!"
                    }
                },
                .outcome_count = 2,
                .max_uses = 0
            }
        },
        .option_count = 2
    },

    /* ----------------------------------------------------------- Mimic Chest
     * High risk potion source. The rare face grants two rare potions. */
    [5] = {
        .name = "Mimic Chest",
        .text = "A heavy chest sits in the middle of the room, its lid cracked "
                "open just enough to show a glint of gold. The wood looks "
                "strangely... toothy.",
        .options = {
            [0] = {
                .label = "Leave",
                .outcomes = {
                    [0] = {
                        .weight = 100,
                        .effects = {FX_NONE},
                        .effect_count = 1,
                        .text = "You leave the chest alone. Whatever is inside "
                                "can keep it."
                    }
                },
                .outcome_count = 1,
                .max_uses = 0
            },
            [1] = {
                .label = "Open it",
                .outcomes = {
                    [0] = {
                        .weight = 45,
                        .effects = {FX_RARE_POTION, FX_RARE_POTION},
                        .effect_count = 2,
                        .text = "The chest is full of potions. You take two "
                                "rare potions."
                    },
                    [1] = {
                        .weight = 35,
                        .effects = {FX_NORMAL_POTION},
                        .effect_count = 1,
                        .text = "The chest is mostly junk, but one normal "
                                "potion is still good."
                    },
                    [2] = {
                        .weight = 20,
                        .effects = {FX_LOSE_HP(15)},
                        .effect_count = 1,
                        .text = "The lid snaps shut on your arm - a mimic! You "
                                "tear yourself free and lose 15 HP."
                    }
                },
                .outcome_count = 3,
                .max_uses = 0
            }
        },
        .option_count = 2
    },

    /* --------------------------------------------------------- Gambler's Coin
     * Pure 50/50 for max HP. Capped at three flips per visit. */
    [6] = {
        .name = "Gambler's Coin",
        .text = "A gaunt gambler flips a tarnished coin and catches it without "
                "looking. 'Heads or tails?' he asks. 'Winner walks away "
                "healthier.' He does not explain what the loser gets.",
        .options = {
            [0] = {
                .label = "Leave",
                .outcomes = {
                    [0] = {
                        .weight = 100,
                        .effects = {FX_NONE},
                        .effect_count = 1,
                        .text = "You decline the game. The gambler shrugs and "
                                "flips the coin for himself."
                    }
                },
                .outcome_count = 1,
                .max_uses = 0
            },
            [1] = {
                .label = "Call heads",
                .outcomes = {
                    [0] = {
                        .weight = 50,
                        .effects = {FX_GAIN_MAX_HP(8)},
                        .effect_count = 1,
                        .text = "The coin lands heads. The gambler pays up "
                                "without a word. Max HP +8."
                    },
                    [1] = {
                        .weight = 50,
                        .effects = {FX_LOSE_HP(8)},
                        .effect_count = 1,
                        .text = "The coin lands tails. The gambler grins and "
                                "takes his fee in blood. You lose 8 HP."
                    }
                },
                .outcome_count = 2,
                .max_uses = 3
            },
            [2] = {
                .label = "Call tails",
                .outcomes = {
                    [0] = {
                        .weight = 50,
                        .effects = {FX_GAIN_MAX_HP(8)},
                        .effect_count = 1,
                        .text = "The coin lands tails. The gambler pays up "
                                "without a word. Max HP +8."
                    },
                    [1] = {
                        .weight = 50,
                        .effects = {FX_LOSE_HP(8)},
                        .effect_count = 1,
                        .text = "The coin lands heads. The gambler grins and "
                                "takes his fee in blood. You lose 8 HP."
                    }
                },
                .outcome_count = 2,
                .max_uses = 3
            }
        },
        .option_count = 3
    },

    /* -------------------------------------------------------- Ancient Library
     * Pay 8 HP on a bad roll for a three-skill choice on a good one. */
    [7] = {
        .name = "Ancient Library",
        .text = "Rows of ruined shelves stretch into the dark. Most of the "
                "books have rotted away, but a single tome lies open on a "
                "lectern, its pages still crisp. The air tastes of dust and old "
                "ink.",
        .options = {
            [0] = {
                .label = "Leave",
                .outcomes = {
                    [0] = {
                        .weight = 100,
                        .effects = {FX_NONE},
                        .effect_count = 1,
                        .text = "You leave the tome to the dust and walk on."
                    }
                },
                .outcome_count = 1,
                .max_uses = 0
            },
            [1] = {
                .label = "Study",
                .outcomes = {
                    [0] = {
                        .weight = 60,
                        .effects = {FX_SKILL_CHOICE(3)},
                        .effect_count = 1,
                        .text = "You pore over the tome for hours. When you "
                                "close it, you have learned a technique. Choose "
                                "a skill."
                    },
                    [1] = {
                        .weight = 40,
                        .effects = {FX_LOSE_HP(8)},
                        .effect_count = 1,
                        .text = "A ward carved into the pages bites into your "
                                "hand. You lose 8 HP."
                    }
                },
                .outcome_count = 2,
                .max_uses = 0
            }
        },
        .option_count = 2
    }
};

const EventDef *event_get(int id)
{
    if (id < 0 || id >= EVENT_COUNT)
    {
        id = 0;
    }

    return &EVENTS[id];
}

int event_count(void)
{
    return EVENT_COUNT;
}

int event_bag_pick(unsigned char bag[], Rng *rng)
{
    int pool[EVENT_COUNT];
    int count = 0;
    int pick;

    /* The only case where no event can be drawn at all. */
    if (EVENT_COUNT <= 0)
    {
        return -1;
    }

    for (int i = 0; i < EVENT_COUNT; i++)
    {
        if (bag[i] == 0)
        {
            pool[count++] = i;
        }
    }

    if (count == 0)
    {
        for (int i = 0; i < EVENT_COUNT; i++)
        {
            bag[i] = 0;
        }

        return event_bag_pick(bag, rng);
    }

    pick = pool[rng_range(rng, 0, count - 1)];
    bag[pick] = 1;

    return pick;
}

const EventOutcome *event_roll_outcome(const EventOption *option, Rng *rng)
{
    int roll;
    int cumulative = 0;

    if (option == NULL || option->outcome_count <= 0)
    {
        return NULL;
    }

    roll = rng_range(rng, 0, 99);

    for (int i = 0; i < option->outcome_count; i++)
    {
        cumulative += option->outcomes[i].weight;

        if (roll < cumulative)
        {
            return &option->outcomes[i];
        }
    }

    /* The weights are authored to sum to 100; if a table is ever short the
     * last outcome takes the remaining rolls rather than returning NULL. */
    return &option->outcomes[option->outcome_count - 1];
}

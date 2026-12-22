#ifndef CHARACTER_H
#define CHARACTER_H

typedef struct
{
    int hp;
    int max_hp;
} Stats;

typedef struct
{
    Stats stats;
    int blood_price; /* total max HP given up to events */
} Player;

Player player_new(void);

/* Heals without exceeding max_hp. */
void player_heal(Player *player, int amount);

/* Pays a blood price: max HP falls, health is clamped and the total is recorded. */
void player_pay_blood(Player *player, int amount);

int player_is_alive(const Player *player);

#endif

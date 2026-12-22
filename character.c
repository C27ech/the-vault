#include "character.h"

#define BASE_MAX_HP 56

Player player_new(void)
{
    Player player;

    player.stats.max_hp = BASE_MAX_HP;
    player.stats.hp = BASE_MAX_HP;
    player.blood_price = 0;

    return player;
}

void player_heal(Player *player, int amount)
{
    if (amount <= 0)
    {
        return;
    }

    player->stats.hp += amount;

    if (player->stats.hp > player->stats.max_hp)
    {
        player->stats.hp = player->stats.max_hp;
    }
}

void player_pay_blood(Player *player, int amount)
{
    if (amount <= 0)
    {
        return;
    }

    player->stats.max_hp -= amount;

    if (player->stats.max_hp < 1)
    {
        player->stats.max_hp = 1;
    }
    if (player->stats.hp > player->stats.max_hp)
    {
        player->stats.hp = player->stats.max_hp;
    }

    player->blood_price += amount;
}

int player_is_alive(const Player *player)
{
    return player->stats.hp > 0;
}

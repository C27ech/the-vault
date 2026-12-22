#ifndef COMBAT_H
#define COMBAT_H

/* Applies `amount` damage to a target with hit points and shield.
 * Shield absorbs first unless the damage is piercing.
 * Returns how much health was actually lost. */
int combat_apply_damage(int *hp, int *shield, int amount, int piercing);

#endif

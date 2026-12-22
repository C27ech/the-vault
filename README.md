# The Vault

English | [简体中文](README.zh-CN.md)

Version 1.1.0

A turn-based roguelike that runs in a terminal. Every run builds a new
15-floor vault: you pick a route, fight or avoid what is on it, and win with
the skills you find and the potions you save. Clear the Vault Warden on the
last floor to win.

## Start playing

```bash
make           # build
./dungeon      # random run
./dungeon 123  # fixed seed, useful for repeating a map
make test      # run the automated tests
```

On launch you are asked to pick a language: `1` for English, `2` for 中文.
The choice applies to every screen. You can switch language again at any time
from the main menu with `4`.

## How to play

**Main menu** — `1` new run, `2` monster log, `3` quit, `4` language.

**Map** — the vault is 15 floors by 7 columns with six routes. Type the number
of a reachable node to move there.

| Symbol | Room |
|---|---|
| `M` | battle |
| `E` | elite |
| `R` | rest |
| `?` | event |
| `B` | boss |

`[@]` is where you are and `[*]` is where you can go.

**Battle** — you always act first, then every living monster acts. Number keys
use your carried skills in order; the number after them opens the potion menu;
`0` changes the target.

**Intents** — before you act, each monster shows only the category of what it
will do: attack, defend or special. Both "use its ability" and "apply its
debuff" show up as special.

**Cold Read** — after that skill resolves, guess the target's next intent with
`1` attack, `2` defend, `3` special. A correct guess gives marks.

**Rewards** — after a normal or elite fight you are offered three random reward
skills you do not carry. Pick one and a slot to replace it with, or skip.

**Rest** — choose one: recover 20% of your max HP, or raise your max HP by 5
and heal 5.

**Potions** — a free action: drinking one does not end your turn, so you can
drink several and still use a skill.

**Events** — pick an option by number, or `0` to leave. The Gambler's Coin asks
`Continue? 1 yes, 0 no` after every flip.

## Core rules

- You start with **56 HP** and never level up. There is no gold, no shop and no
  relics; your only run-long resources are the six skills you carry and the
  potions in the bag.
- You carry **six skills** at a time. There are 38 skills: 6 starting skills,
  30 reward-pool skills and 2 event-only skills. Starting and event skills
  never appear as battle rewards. P (ability) skills can be used once per
  battle.
- Enemies and the player use a few shared status effects:

| Status | On the enemy | On you |
|---|---|---|
| Vulnerable | takes 50% more damage, loses one stack after it acts | takes 50% more damage |
| Mark | never fades, only spent by mark skills | — |
| Weak | deals 25% less damage, loses a stack after it acts | your damage is reduced by 25% |

- Shields absorb damage before HP. Your leftover shield expires when the enemy
  turn ends unless a skill says otherwise; a monster's shield lasts until it is
  used up.
- Monster debuffs on you: **gnaw / bleed / haunt** (lose HP at the start of your
  turn), **frostbite** (HP loss, weaker shields), **screech / adhesion** (your
  next skill deals less damage), **mire** (skill damage down), **retribution /
  bone spur** (lose HP when you use a skill), **sunder** (weaker shields),
  **plague** (take more damage) and **lock** (some carried skills are unusable
  until you act). The battle screen lists your active debuffs and marks locked
  skills with `(locked)`.
- The weak monster pool only seeds the first three floors. After that, battles
  draw from the normal pool.
- Elites appear from floor 6 onwards, at most five elite rooms per map. An elite
  only repeats after all four elites have appeared in the run.
- The boss waits on floor 15; the whole floor before it is a rest floor.
- Normal rooms are single fights, except for one designed two-monster encounter:
  the Jailer and the Chained Convict always appear together.

## Skills (38)

Starting skills (6):

| Skill | Type | Effect |
|---|---|---|
| Strike | A | 10 damage |
| Guard | D | 10 shield |
| Rising Strike | A | 5 damage, +5 for each use this battle |
| Counter Stance | D | 5 shield; if the target intends to attack, your next hit deals +10 |
| Pierce | A | 5 damage, ignores shield |
| Nullify | P | once per battle: the target loses its next action |

Reward pool — vulnerable theme (7):

| Skill | Type | Effect |
|---|---|---|
| Opening Cut | A | 5 damage, +3 vulnerable |
| Exploit | A | 10 damage per vulnerable stack; the hit still gets the vulnerable bonus |
| Finisher | A | 20 damage per vulnerable stack (then the vulnerable bonus), consumes all stacks |
| Braced Guard | D | 8 shield, +2 vulnerable |
| Wound Stance | D | 10 shield; if the target is vulnerable, enemy attacks deal half damage this turn |
| Siphon Strike | A | 10 damage, then shield equal to the health the hit removed |
| Expose | P | once per battle: every enemy gains +1 vulnerable at the start of each turn |

Reward pool — mark theme (6):

| Skill | Type | Effect |
|---|---|---|
| Mark Target | D | +1 mark |
| Loaded Strike | A | 10 damage; spend a mark to make your next Loaded Strike deal double |
| Detonate | A | 15 damage per mark, then spends 1 mark |
| Cold Read | D | 10 shield, then guess the target's next intent; a correct guess gives +2 marks |
| Seize Opening | D | +2 marks if the target carries another debuff (vulnerable or weak) |
| Mark Ward | D | spend 2 marks: the next hit you take deals no damage |

Reward pool — group theme (5):

| Skill | Type | Effect |
|---|---|---|
| Whirlwind | A | 6 damage to all enemies, +2 to any carrying vulnerable |
| Contagion | D | +2 vulnerable to all enemies, or +3 if your current target is vulnerable |
| Chain Mark | A | 4 damage to all enemies; each enemy carrying a mark also gains +1 vulnerable |
| Crushing Sweep | A | 4 damage to all enemies, +4 to any intending to attack |
| Dread Roar | P | once per battle: all enemies gain +2 vulnerable and +1 mark |

Reward pool — bulwark theme (4):

| Skill | Type | Effect |
|---|---|---|
| Shield Bash | A | damage equal to your current shield, then consumes the shield |
| Thorns Stance | D | this turn each hit you take deals 8 damage back to the attacker |
| Bulwark | D | 12 shield; the shield survives your next action |
| Crushing Weight | A | 5 damage; with 10+ shield it deals 15 and adds 1 mark instead |

Reward pool — enfeeble theme (3):

| Skill | Type | Effect |
|---|---|---|
| Weakening Blow | A | 6 damage, +2 enemy weak |
| Disarm | D | +2 enemy weak; if the target intends to attack, also +1 vulnerable |
| Misdirect | D | 6 shield; forces the target's next action to be defend |

Reward pool — mark support (2):

| Skill | Type | Effect |
|---|---|---|
| Brand | A | 3 damage, +1 mark and +1 vulnerable |
| Seal | D | spend 2 marks: the target cannot use its ability for 2 turns |

Reward pool — tempo theme (3):

| Skill | Type | Effect |
|---|---|---|
| Overcharge | P | once per battle: your next skill's damage and shield are doubled (per-stack damage included) |
| Echo | P | once per battle: repeat the damage and shield of your previous skill (status effects are not repeated) |
| Momentum | A | 4 damage; your next skill deals +8 damage |

Event-only skills (2, never in the reward pool):

| Skill | Type | Effect |
|---|---|---|
| Blood Blade | A | damage equal to your missing HP |
| Blood Ward | D | shield equal to your missing HP |

## Potions (22)

Potions are battle-only consumables. Drinking one is a free action and you may
drink as many as you like; there is no slot limit. A normal fight drops one 40%
of the time and 20% of those drops are rare. Elites always drop one, rare half
the time. The boss drops nothing.

Normal tier (10):

| Potion | Effect |
|---|---|
| Shield Potion | 10 shield |
| Damage Potion | 15 damage |
| Vulnerable Potion | +2 vulnerable |
| Weak Potion | +2 enemy weak |
| Mark Potion | +1 mark |
| Cleanse Potion | remove 2 stacks of each debuff you carry; also clears locked skills |
| Thorn Potion | this turn each hit you take deals 6 damage back |
| Focus Potion | your next skill deals +6 damage |
| Healing Potion | heal 12 HP |
| Smoke Potion | the target's next action is defend |

Rare tier (12):

| Potion | Effect |
|---|---|
| Rare Shield Potion | 20 shield |
| Rare Damage Potion | 30 damage |
| Rare Vulnerable Potion | +4 vulnerable |
| Rare Weak Potion | +3 enemy weak |
| Rare Mark Potion | +2 marks |
| Rare Cleanse Potion | remove all debuffs you carry and clear locked skills |
| Rare Thorn Potion | this turn each hit you take deals 10 damage back |
| Rare Focus Potion | your next skill deals +10 damage |
| Rare Healing Potion | heal 25 HP |
| Rare Extra Action Potion | use one more skill this turn before the monsters act |
| Rare Doubling Potion | double every debuff stack on the target |
| Rare Refresh Potion | reset all of your once-per-battle abilities |

## Monsters (21)

Every monster rolls its action from the same four-way weighted table:
**ability / debuff / attack / defend**. The row it reads depends on whether its
ability is active, whether you still carry the debuff it applies, and (for the
boss) its current phase.

### Weak pool (4) — first three floors only

| Monster | HP | Attack | Defend | Ability | Debuff |
|---|---|---|---|---|---|
| Gaunt Rat | 29 | 8 | 6 shield | +3 attack each turn once active | Gnaw |
| Cave Bat | 27 | 6, two hits once active | 5 shield | its attacks become two hits | Screech |
| Rot Wisp | 26 | 8 | 5 shield | gives you +1 vulnerable each turn once active | Vulnerable |
| Stone Crawler | 34 | 6 | 8 shield | armor 3 once active | Sunder |

### Normal pool (10 + 1 pair)

| Monster | HP | Attack | Defend | Ability | Debuff |
|---|---|---|---|---|---|
| Slime | 44 | 13 (80%) / 18 (20%) | 8 shield | locks 2 of your skills once active | Lock |
| Goblin Scrapper | 46 | 11 | 6 shield | +3 attack each turn once active | Weak |
| Cursed Acolyte | 42 | 9 | 7 shield | +1 vulnerable to you each turn once active | Vulnerable |
| Mud Golem | 58 | 10 | 10 shield | regenerates 4 HP each turn once active | Mire |
| Sword Wraith | 45 | 12 | 8 shield | riposte 4 once active | Bleed |
| Plague Hound | 43 | 11 | 5 shield | its attacks also apply Plague | Plague |
| Iron Sentinel | 55 | 9 | 12 shield | armor 3 once active | Sunder |
| Rift Stalker | 43 | 9, two hits once active | 6 shield | its attacks become two hits | Lock |
| Bone Collector | 48 | 10 | 9 shield | +2 attack permanently every time it defends | Bone Spur |
| Frost Warden | 47 | 12 | 7 shield | its attacks also apply Frostbite | Frostbite |
| Jailer | 26 | 7 | 8 shield | shields the other monster for 6 and itself for 3 while active | Lock |
| Chained Convict | 28 | 11 | 4 shield | +3 attack each turn once active | Bleed |

The Jailer and the Chained Convict only appear together, as the one designed
two-monster encounter. Together they add up to roughly one normal monster but
act twice, so group skills pay off there.

### Elite pool (4, no repeat until all have appeared)

| Monster | HP | Attack | Defend | Ability | Debuff |
|---|---|---|---|---|---|
| Greater Slime | 120 | 12 (80%) / 16 (20%) | 10 shield | locks 2 skills while active; splits at half HP, twice at most (up to 4 bodies) | Adhesion |
| Holy Statue | 100 | 18 | 12 shield | purifies 2 debuff stacks at the start of each of its turns once active | Retribution |
| Armored Warrior | 110 | 8; 18 after fortifying | 12 shield | fortifies once: +20 max HP, heals 10 and +10 attack | Sunder |
| Grudge Ghost | 70 | 24 | 6 shield | becomes intangible until its next action (takes no damage) | Haunt |

### Boss — Vault Warden (floor 15)

180 HP, attacks for 16 (80%) or 20 (20%), defends for 12 shield. Its action
weights change in three phases at 66% and 33% HP. Its ability grants one random
permanent buff from five: +2 attack, +2 armor, +2 regeneration, +3 riposte, or
+20% chance to attach a debuff. Its attacks and defends apply one stack of a
random debuff from a pool of ten when that roll succeeds, and its special
"curse" action applies one random debuff and grants itself one random buff at
the same time. Seal can shut its ability off for 2 turns. Beating it ends the
run in victory.

## Events (8)

Event rooms draw from a no-repeat bag, so all eight can appear once per run.
Outcomes happen immediately; skill offers use the same "replace a slot or skip"
prompt as battle rewards.

| Event | Options | Outcomes |
|---|---|---|
| Sealed Scroll | Leave / pay 8 max HP for Blood Blade / pay 8 max HP for Blood Ward | Learning the chosen event-only skill is certain; the 8 max HP price is paid up front, before you pick the slot to replace (or cancel) |
| Peddler | Leave / rest / pay 6 HP | Rest: heal 8 HP. Pay 6 HP: choose 1 of 5 random reward skills to replace a slot (or skip) |
| Old Dice | Leave / roll | 40% rare potion / 35% normal potion / 25% lose 6 HP |
| Blood Altar | Leave / offer 10 HP | 55%: pay 10 HP, then gain +10 max HP and heal 10 / 45%: pay 10 HP and get nothing |
| Abandoned Camp | Leave / rest | 70% heal 14 HP / 30% a monster attacks: a regular battle |
| Mimic Chest | Leave / open | 45% two rare potions / 35% one normal potion / 20% lose 15 HP |
| Gambler's Coin | Leave / call heads / call tails | 50% gain +8 max HP and heal 8 / 50% lose 8 HP. Up to 3 calls per visit |
| Ancient Library | Leave / study | 60% choose 1 of 3 random reward skills to replace a slot (or skip) / 40% lose 8 HP |

## Monster log

`bestiary.txt` is created next to the executable the first time you meet a
monster and keeps track of every monster you have seen across runs. Delete the
file to start with an empty log.

## License

MIT + NO CLAUDE License (MITNC-1.0). See [LICENSE](LICENSE).

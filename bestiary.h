#ifndef BESTIARY_H
#define BESTIARY_H

#include "enemies.h"

#define BESTIARY_FILE "bestiary.txt"

typedef struct
{
    unsigned char known[ENEMY_COUNT];
} Bestiary;

void bestiary_init(Bestiary *bestiary);

/* Returns 1 when a save file was read, 0 when the file is missing or invalid
 * (the bestiary is left empty in that case). */
int bestiary_load(Bestiary *bestiary, const char *path);
int bestiary_save(const Bestiary *bestiary, const char *path);

void bestiary_record(Bestiary *bestiary, int enemy_id);
int bestiary_is_known(const Bestiary *bestiary, int enemy_id);
int bestiary_count(const Bestiary *bestiary);

#endif

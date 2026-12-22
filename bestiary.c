#include <stdio.h>
#include <string.h>

#include "bestiary.h"

#define BESTIARY_HEADER "bestiary v1"

void bestiary_init(Bestiary *bestiary)
{
    for (int i = 0; i < ENEMY_COUNT; i++)
    {
        bestiary->known[i] = 0;
    }
}

int bestiary_is_known(const Bestiary *bestiary, int enemy_id)
{
    if (enemy_id < 0 || enemy_id >= ENEMY_COUNT)
    {
        return 0;
    }

    return bestiary->known[enemy_id] != 0;
}

int bestiary_count(const Bestiary *bestiary)
{
    int found = 0;

    for (int i = 0; i < ENEMY_COUNT; i++)
    {
        if (bestiary->known[i])
        {
            found++;
        }
    }

    return found;
}

void bestiary_record(Bestiary *bestiary, int enemy_id)
{
    if (enemy_id < 0 || enemy_id >= ENEMY_COUNT)
    {
        return;
    }

    bestiary->known[enemy_id] = 1;
}

int bestiary_save(const Bestiary *bestiary, const char *path)
{
    FILE *file = fopen(path, "w");

    if (file == NULL)
    {
        return 0;
    }

    fprintf(file, "%s\n", BESTIARY_HEADER);

    for (int i = 0; i < ENEMY_COUNT; i++)
    {
        fprintf(file, "%d %d\n", i, bestiary->known[i] ? 1 : 0);
    }

    fclose(file);
    return 1;
}

int bestiary_load(Bestiary *bestiary, const char *path)
{
    char line[64];
    int id;
    int flag;

    bestiary_init(bestiary);

    FILE *file = fopen(path, "r");

    if (file == NULL)
    {
        return 0;
    }

    if (fgets(line, sizeof line, file) == NULL ||
        strncmp(line, BESTIARY_HEADER, strlen(BESTIARY_HEADER)) != 0)
    {
        fclose(file);
        return 0;
    }

    while (fscanf(file, "%d %d", &id, &flag) == 2)
    {
        if (id >= 0 && id < ENEMY_COUNT && flag != 0)
        {
            bestiary->known[id] = 1;
        }
    }

    fclose(file);
    return 1;
}

#ifndef MAP_H
#define MAP_H

#include <stddef.h>

#define MAP_FLOORS 15
#define MAP_COLS 7
#define MAP_PATHS 6

typedef enum
{
    NODE_NONE = 0,
    NODE_BATTLE,
    NODE_ELITE,
    NODE_REST,
    NODE_EVENT,
    NODE_BOSS
} NodeType;

typedef struct
{
    unsigned char exists;
    unsigned char type;
    unsigned char edges; /* bit c set: edge to (floor + 1, c) */
} MapNode;

typedef struct
{
    MapNode nodes[MAP_FLOORS][MAP_COLS];
    unsigned int seed;
    int floor; /* -1 before the first move */
    int col;
} Map;

/* Deterministic generation: the same seed always builds the same map. */
void map_generate(Map *map, unsigned int seed);
void map_reset_position(Map *map);

/* Columns reachable on the next floor. Returns how many were written. */
int map_choices(const Map *map, int out_cols[MAP_COLS]);

/* Moves to `col` on the next floor. Returns 1 on success. */
int map_move(Map *map, int col);

NodeType map_current_type(const Map *map);
int map_at_boss(const Map *map);

const char *map_node_name(NodeType type);

/* Renders the whole map with route lines into buf. Returns characters written. */
int map_render(const Map *map, char *buf, size_t size);

#endif

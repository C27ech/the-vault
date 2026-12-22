#include <stdio.h>
#include <string.h>

#include "map.h"

#define BOSS_COL (MAP_COLS / 2)
#define CELL_W 6
#define LABEL_W 4

static unsigned int next_rand(unsigned int *state)
{
    unsigned int x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static int pick(unsigned int *state, int n)
{
    return (int)(next_rand(state) % (unsigned int)n);
}

static int edge_count(unsigned char edges)
{
    int n = 0;
    for (int c = 0; c < MAP_COLS; c++)
    {
        if (edges & (1u << c))
        {
            n++;
        }
    }
    return n;
}

static int has_edge(const Map *map, int floor, int from, int to)
{
    return (map->nodes[floor][from].edges & (1u << to)) != 0;
}

/* Would adding (floor, from) -> (floor + 1, to) cross an existing edge? */
static int crosses(const Map *map, int floor, int from, int to)
{
    for (int c = 0; c < MAP_COLS; c++)
    {
        if (c == from)
        {
            continue;
        }
        for (int t = 0; t < MAP_COLS; t++)
        {
            if (!has_edge(map, floor, c, t))
            {
                continue;
            }
            if ((from < c && to > t) || (from > c && to < t))
            {
                return 1;
            }
        }
    }
    return 0;
}

static NodeType random_type(unsigned int *state, int floor)
{
    /* Slay the Spire odds, minus the merchant (we have no shops):
     * normal 46%, elite 15%, rest 12%, event 27% (merchant folded in). */
    int roll = pick(state, 100);

    if (floor >= 5 && roll < 15)
    {
        return NODE_ELITE;
    }
    if (roll < 27)
    {
        return NODE_REST;
    }
    if (roll < 54)
    {
        return NODE_EVENT;
    }
    return NODE_BATTLE;
}

static int count_type(const Map *map, NodeType type, int *floors_out, int max)
{
    int n = 0;
    for (int f = 0; f < MAP_FLOORS; f++)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            if (map->nodes[f][c].exists && map->nodes[f][c].type == type)
            {
                if (floors_out != NULL && n < max)
                {
                    floors_out[n] = f;
                }
                n++;
            }
        }
    }
    return n;
}

static void mark_reachable(const Map *map, int reachable[MAP_FLOORS][MAP_COLS])
{
    for (int f = 0; f < MAP_FLOORS; f++)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            reachable[f][c] = 0;
        }
    }
    for (int c = 0; c < MAP_COLS; c++)
    {
        if (map->nodes[0][c].exists)
        {
            reachable[0][c] = 1;
        }
    }
    for (int f = 0; f < MAP_FLOORS - 1; f++)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            if (!reachable[f][c])
            {
                continue;
            }
            for (int t = 0; t < MAP_COLS; t++)
            {
                if (has_edge(map, f, c, t))
                {
                    reachable[f + 1][t] = 1;
                }
            }
        }
    }
}

static void mark_can_reach_boss(const Map *map, int can[MAP_FLOORS][MAP_COLS])
{
    for (int f = 0; f < MAP_FLOORS; f++)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            can[f][c] = 0;
        }
    }
    can[MAP_FLOORS - 1][BOSS_COL] = 1;

    for (int f = MAP_FLOORS - 2; f >= 0; f--)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            if (!map->nodes[f][c].exists)
            {
                continue;
            }
            for (int t = 0; t < MAP_COLS; t++)
            {
                if ((map->nodes[f][c].edges & (1u << t)) && can[f + 1][t])
                {
                    can[f][c] = 1;
                    break;
                }
            }
        }
    }
}

static void prune_map(Map *map)
{
    for (int pass = 0; pass < MAP_FLOORS; pass++)
    {
        int reachable[MAP_FLOORS][MAP_COLS];
        int can[MAP_FLOORS][MAP_COLS];
        int changed = 0;

        mark_reachable(map, reachable);
        mark_can_reach_boss(map, can);

        for (int f = 0; f < MAP_FLOORS; f++)
        {
            for (int c = 0; c < MAP_COLS; c++)
            {
                if (map->nodes[f][c].exists && (!reachable[f][c] || !can[f][c]))
                {
                    map->nodes[f][c].exists = 0;
                    map->nodes[f][c].type = NODE_NONE;
                    map->nodes[f][c].edges = 0;
                    changed = 1;
                }
            }
        }
        for (int f = 0; f < MAP_FLOORS - 1; f++)
        {
            for (int c = 0; c < MAP_COLS; c++)
            {
                if (!map->nodes[f][c].exists)
                {
                    continue;
                }
                unsigned char keep = 0;
                for (int t = 0; t < MAP_COLS; t++)
                {
                    if ((map->nodes[f][c].edges & (1u << t)) && map->nodes[f + 1][t].exists)
                    {
                        keep |= (unsigned char)(1u << t);
                    }
                }
                if (keep != map->nodes[f][c].edges)
                {
                    map->nodes[f][c].edges = keep;
                    changed = 1;
                }
            }
        }
        if (!changed)
        {
            break;
        }
    }
}

static void set_node(Map *map, int floor, int col, NodeType type)
{
    map->nodes[floor][col].exists = 1;
    map->nodes[floor][col].type = (unsigned char)type;
}

static void add_edge(Map *map, int floor, int from, int to)
{
    map->nodes[floor][from].edges |= (unsigned char)(1u << to);
}

static void convert_in_range(Map *map, NodeType from, NodeType to, int lo, int hi)
{
    for (int f = lo; f <= hi; f++)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            if (map->nodes[f][c].exists && map->nodes[f][c].type == from)
            {
                map->nodes[f][c].type = (unsigned char)to;
                return;
            }
        }
    }
}

static void build_map(Map *map, unsigned int seed)
{
    unsigned int state = seed ? seed : 0x9E3779B9u;
    const int top = 11; /* floors 0..top-1 are walked, the rest converge on the boss */

    memset(map, 0, sizeof *map);
    map->seed = seed;
    map->floor = -1;
    map->col = -1;

    int starts[4];
    int nstarts = 0;

    while (nstarts < 4)
    {
        int c = pick(&state, MAP_COLS);
        int duplicate = 0;
        for (int i = 0; i < nstarts; i++)
        {
            if (starts[i] == c)
            {
                duplicate = 1;
            }
        }
        if (!duplicate)
        {
            starts[nstarts++] = c;
            set_node(map, 0, c, NODE_BATTLE);
        }
    }

    for (int p = 0; p < MAP_PATHS; p++)
    {
        int col = starts[pick(&state, nstarts)];

        for (int f = 0; f < top; f++)
        {
            int limit = 12 - f;
            if (limit > 3) limit = 3;
            if (limit < 1) limit = 1;

            int candidates[3];
            int ncand = 0;

            for (int d = -1; d <= 1; d++)
            {
                int t = col + d;
                if (t < 0 || t >= MAP_COLS) continue;
                int dist = (t > BOSS_COL) ? (t - BOSS_COL) : (BOSS_COL - t);
                if (dist > limit) continue;
                if (edge_count(map->nodes[f][col].edges) >= 2) continue;
                if (crosses(map, f, col, t)) continue;
                candidates[ncand++] = t;
            }

            int target = (ncand > 0) ? candidates[pick(&state, ncand)] : col;
            set_node(map, f, col, NODE_BATTLE);
            set_node(map, f + 1, target, NODE_BATTLE);
            add_edge(map, f, col, target);
            col = target;
        }
    }

    /* Converging top: three lanes around the boss column. */
    for (int f = top; f < MAP_FLOORS - 1; f++)
    {
        for (int c = BOSS_COL - 1; c <= BOSS_COL + 1; c++)
        {
            set_node(map, f, c, NODE_BATTLE);
        }
    }

    for (int c = 0; c < MAP_COLS; c++)
    {
        if (!map->nodes[top - 1][c].exists) continue;

        int t = c;
        if (c < BOSS_COL - 1) t = c + 1;      /* step towards the boss lanes */
        else if (c > BOSS_COL + 1) t = c - 1;
        else t = c;

        if (t < 0 || t >= MAP_COLS || (t - c > 1) || (c - t > 1)) continue;
        add_edge(map, top - 1, c, t);
    }

    for (int f = top; f < MAP_FLOORS - 2; f++)
    {
        for (int c = BOSS_COL - 1; c <= BOSS_COL + 1; c++)
        {
            add_edge(map, f, c, c);
        }
    }

    for (int c = BOSS_COL - 1; c <= BOSS_COL + 1; c++)
    {
        add_edge(map, MAP_FLOORS - 2, c, BOSS_COL);
    }

    set_node(map, MAP_FLOORS - 1, BOSS_COL, NODE_BOSS);

    for (int f = 1; f < MAP_FLOORS - 2; f++)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            if (map->nodes[f][c].exists)
            {
                map->nodes[f][c].type = (unsigned char)random_type(&state, f);
            }
        }
    }


    while (count_type(map, NODE_ELITE, NULL, 0) > 5)
    {
        convert_in_range(map, NODE_ELITE, NODE_BATTLE, 6, MAP_FLOORS - 3);
    }
    while (count_type(map, NODE_REST, NULL, 0) < 2)
    {
        convert_in_range(map, NODE_BATTLE, NODE_REST, 6, MAP_FLOORS - 2);
    }
    while (count_type(map, NODE_EVENT, NULL, 0) < 2)
    {
        convert_in_range(map, NODE_BATTLE, NODE_EVENT, 2, MAP_FLOORS - 2);
    }
    /* One run carries at most 8 events so the no-repeat bag never has to reset. */
    while (count_type(map, NODE_EVENT, NULL, 0) > 8)
    {
        convert_in_range(map, NODE_EVENT, NODE_BATTLE, 2, MAP_FLOORS - 2);
    }

    int rest_near_boss = 0;
    for (int f = MAP_FLOORS - 4; f < MAP_FLOORS - 1; f++)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            if (map->nodes[f][c].exists && map->nodes[f][c].type == NODE_REST)
            {
                rest_near_boss = 1;
            }
        }
    }
    if (!rest_near_boss)
    {
        convert_in_range(map, NODE_BATTLE, NODE_REST, MAP_FLOORS - 4, MAP_FLOORS - 2);
    }

    for (int f = 1; f < MAP_FLOORS - 2; f++)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            if (!map->nodes[f][c].exists || map->nodes[f][c].type != NODE_REST) continue;
            for (int d = 0; d < MAP_COLS; d++)
            {
                if (map->nodes[f + 1][d].exists && map->nodes[f + 1][d].type == NODE_REST)
                {
                    map->nodes[f + 1][d].type = NODE_EVENT;
                }
            }
        }
    }

    /* Keep the lanes just below the boss from being event-heavy. */
    for (int f = MAP_FLOORS - 3; f < MAP_FLOORS - 1; f++)
    {
        int events = 0;
        for (int c = 0; c < MAP_COLS; c++)
        {
            if (map->nodes[f][c].exists && map->nodes[f][c].type == NODE_EVENT)
            {
                events++;
                if (events > 1)
                {
                    map->nodes[f][c].type = NODE_BATTLE;
                }
            }
        }
    }

    /* Guarantee somewhere to rest before the boss. */
    int rest_near_boss2 = 0;
    for (int f = MAP_FLOORS - 4; f < MAP_FLOORS - 1; f++)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            if (map->nodes[f][c].exists && map->nodes[f][c].type == NODE_REST)
            {
                rest_near_boss2 = 1;
            }
        }
    }
    if (!rest_near_boss2)
    {
        for (int f = MAP_FLOORS - 4; f < MAP_FLOORS - 1 && !rest_near_boss2; f++)
        {
            for (int c = 0; c < MAP_COLS && !rest_near_boss2; c++)
            {
                if (!map->nodes[f][c].exists) continue;
                if (map->nodes[f][c].type == NODE_BATTLE || map->nodes[f][c].type == NODE_EVENT)
                {
                    map->nodes[f][c].type = NODE_REST;
                    rest_near_boss2 = 1;
                }
            }
        }
    }

    /* Like the tower: the whole floor before the boss is a rest site. */
    for (int c = 0; c < MAP_COLS; c++)
    {
        if (map->nodes[MAP_FLOORS - 2][c].exists)
        {
            map->nodes[MAP_FLOORS - 2][c].type = NODE_REST;
        }
    }

    /* Final clamp: one run carries at most 8 event rooms so the no-repeat bag
     * never has to reset. Earlier passes can still turn battles into events. */
    while (count_type(map, NODE_EVENT, NULL, 0) > 8)
    {
        int converted = 0;

        for (int f = 1; f < MAP_FLOORS - 1 && !converted; f++)
        {
            for (int c = 0; c < MAP_COLS && !converted; c++)
            {
                if (map->nodes[f][c].exists &&
                    map->nodes[f][c].type == NODE_EVENT)
                {
                    map->nodes[f][c].type = NODE_BATTLE;
                    converted = 1;
                }
            }
        }
        if (!converted)
        {
            break;
        }
    }

    prune_map(map);
}

void map_generate(Map *map, unsigned int seed)
{
    for (int attempt = 0; attempt < 12; attempt++)
    {
        build_map(map, seed + (unsigned int)attempt * 7919u);

        int ok = 1;
        for (int f = 0; f < MAP_FLOORS && ok; f++)
        {
            int any = 0;
            for (int c = 0; c < MAP_COLS; c++)
            {
                if (map->nodes[f][c].exists) any = 1;
            }
            if (!any) ok = 0;
        }
        int choices[MAP_COLS];
        if (ok && map_choices(map, choices) < 1) ok = 0;
        if (ok)
        {
            map->seed = seed;
            return;
        }
    }
    map->seed = seed;
}

void map_reset_position(Map *map)
{
    map->floor = -1;
    map->col = -1;
}

int map_choices(const Map *map, int out_cols[MAP_COLS])
{
    int n = 0;

    if (map->floor < 0)
    {
        for (int c = 0; c < MAP_COLS; c++)
        {
            if (map->nodes[0][c].exists)
            {
                out_cols[n++] = c;
            }
        }
        return n;
    }

    if (map->floor >= MAP_FLOORS - 1)
    {
        return 0;
    }

    for (int c = 0; c < MAP_COLS; c++)
    {
        if (map->nodes[map->floor][map->col].edges & (1u << c))
        {
            out_cols[n++] = c;
        }
    }
    return n;
}

int map_move(Map *map, int col)
{
    int choices[MAP_COLS];
    int n = map_choices(map, choices);

    for (int i = 0; i < n; i++)
    {
        if (choices[i] == col)
        {
            map->floor++;
            map->col = col;
            return 1;
        }
    }
    return 0;
}

NodeType map_current_type(const Map *map)
{
    if (map->floor < 0 || map->floor >= MAP_FLOORS || map->col < 0)
    {
        return NODE_NONE;
    }
    return (NodeType)map->nodes[map->floor][map->col].type;
}

int map_at_boss(const Map *map)
{
    return map->floor == MAP_FLOORS - 1 && map_current_type(map) == NODE_BOSS;
}

const char *map_node_name(NodeType type)
{
    switch (type)
    {
        case NODE_BATTLE:
            return "battle";
        case NODE_ELITE:
            return "elite";
        case NODE_REST:
            return "rest";
        case NODE_EVENT:
            return "event";
        case NODE_BOSS:
            return "boss";
        case NODE_NONE:
        default:
            return "none";
    }
}

static char node_symbol(NodeType type)
{
    switch (type)
    {
        case NODE_BATTLE:
            return 'M';
        case NODE_ELITE:
            return 'E';
        case NODE_REST:
            return 'R';
        case NODE_EVENT:
            return '?';
        case NODE_BOSS:
            return 'B';
        case NODE_NONE:
        default:
            return '.';
    }
}

/* True when (col) on floor map->floor + 1 is a legal next step. */
static int is_choice(const Map *map, int floor, int col)
{
    int choices[MAP_COLS];
    if (floor != map->floor + 1)
    {
        return 0;
    }
    int n = map_choices(map, choices);
    for (int i = 0; i < n; i++)
    {
        if (choices[i] == col)
        {
            return 1;
        }
    }
    return 0;
}

int map_render(const Map *map, char *buf, size_t size)
{
    char lines[MAP_FLOORS * 2][96];
    int line_count = 0;

    for (int f = MAP_FLOORS - 1; f >= 0; f--)
    {
        char row[96];
        int len = 0;

        snprintf(row, sizeof row, "F%02d ", f + 1);
        len = 4;

        for (int c = 0; c < MAP_COLS; c++)
        {
            if (map->nodes[f][c].exists)
            {
                int here = (f == map->floor && c == map->col);
                int choice = is_choice(map, f, c);

                row[len++] = '[';
                row[len++] = here ? '@'
                                  : (choice ? '*'
                                            : node_symbol((NodeType)map->nodes[f][c].type));
                row[len++] = ']';
            }
            else
            {
                row[len++] = ' ';
                row[len++] = ' ';
                row[len++] = ' ';
            }
            row[len++] = ' ';
        }
        row[len] = '\0';
        strncpy(lines[line_count], row, sizeof lines[line_count] - 1);
        lines[line_count][sizeof lines[line_count] - 1] = '\0';
        line_count++;

        if (f > 0)
        {
            char link[96];
            memset(link, ' ', sizeof link);

            for (int c = 0; c < MAP_COLS; c++)
            {
                if (!map->nodes[f - 1][c].exists)
                {
                    continue;
                }
                int base = 4 + c * 4;
                unsigned char edges = map->nodes[f - 1][c].edges;

                for (int t = 0; t < MAP_COLS; t++)
                {
                    if (!(edges & (1u << t)))
                    {
                        continue;
                    }
                    if (t == c)
                    {
                        link[base + 1] = '|';
                    }
                    else if (t == c + 1)
                    {
                        link[base + 2] = '/';
                    }
                    else if (t == c - 1)
                    {
                        link[base] = '\\';
                    }
                }
            }
            link[len] = '\0';
            strncpy(lines[line_count], link, sizeof lines[line_count] - 1);
            lines[line_count][sizeof lines[line_count] - 1] = '\0';
            line_count++;
        }
    }

    /* Column ruler so the letters in the choice list line up with the map. */
    {
        char ruler[96];
        int width = 4 + MAP_COLS * 4;

        memset(ruler, ' ', sizeof ruler);
        ruler[0] = ' ';
        for (int c = 0; c < MAP_COLS; c++)
        {
            ruler[4 + c * 4 + 1] = (char)('A' + c);
        }
        ruler[width] = '\0';
        strncpy(lines[line_count], ruler, sizeof lines[line_count] - 1);
        lines[line_count][sizeof lines[line_count] - 1] = '\0';
        line_count++;
    }

    size_t used = 0;
    buf[0] = '\0';
    for (int i = 0; i < line_count; i++)
    {
        size_t len2 = strlen(lines[i]);
        if (used + len2 + 2 >= size)
        {
            break;
        }
        memcpy(buf + used, lines[i], len2);
        used += len2;
        buf[used++] = '\n';
        buf[used] = '\0';
    }
    return (int)used;
}

#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "bestiary.h"
#include "game.h"

int main(int argc, char **argv)
{
    Game game;
    unsigned seed;

    if (argc > 1)
    {
        seed = (unsigned)strtoul(argv[1], NULL, 10);
    }
    else
    {
        /* Every launch gets a different vault. */
        seed = (unsigned)time(NULL) ^ ((unsigned)getpid() << 16);
    }

    game_init(&game, seed);

    /* The bestiary persists between runs; a missing file simply starts empty. */
    (void)bestiary_load(&game.bestiary, BESTIARY_FILE);

    return game_run(&game);
}

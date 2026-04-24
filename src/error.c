#include "wolf3d.h"
#include <stdio.h>
#include <stdlib.h>

int die(const char *msg)
{
    fprintf(stderr, "wolf3d: error: %s\n", msg ? msg : "unknown error");
    return EXIT_FAIL;
}

void die_and_cleanup(game_t *g, const char *msg)
{
    fprintf(stderr, "wolf3d: error: %s\n", msg ? msg : "unknown error");
    if (g)
        game_destroy(g);
    exit(EXIT_FAIL);
}

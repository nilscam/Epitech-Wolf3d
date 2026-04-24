#include "wolf3d.h"
#include <stdio.h>
#include <string.h>

static void print_usage(void)
{
    fprintf(stderr,
        "Usage: wolf3d [-h]\n"
        "  A first-person raycasting game.\n"
        "\n"
        "  Keys in menus: Up/Down to move, Enter to select, Esc to go back.\n"
        "  In game: ZQSD to move, Left/Right arrows to turn,\n"
        "           Left click / Space to fire, E to open doors,\n"
        "           F to toggle flashlight, M to toggle map,\n"
        "           Tab to save, Esc to pause.\n");
}

int main(int argc, char **argv)
{
    game_t g;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            print_usage();
            return EXIT_OK;
        }
        fprintf(stderr, "wolf3d: unknown argument: %s\n", argv[i]);
        return EXIT_FAIL;
    }

    if (game_init(&g) != 0)
        return EXIT_FAIL;
    game_run(&g);
    game_destroy(&g);
    return EXIT_OK;
}

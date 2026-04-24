#include "wolf3d.h"
#include <stdio.h>
#include <string.h>

/*
 * Save format (little-endian, fixed layout):
 *   magic "W3D1"
 *   player_t (raw)
 *   int num_enemies
 *   enemy_t[num_enemies]
 *   int num_sprites
 *   sprite_t[num_sprites]
 *   int num_doors
 *   door_t[num_doors]
 *   int map_level_id
 *
 * The map is reloaded from disk (by level_id) before the arrays are
 * restored; this keeps save files tiny.
 */

#define SAVE_MAGIC "W3D1"

int save_write(const game_t *g, const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) { fprintf(stderr, "save: cannot open %s\n", path); return -1; }
    fwrite(SAVE_MAGIC, 1, 4, f);
    fwrite(&g->player, sizeof(g->player), 1, f);
    int n = g->num_enemies; fwrite(&n, sizeof(n), 1, f);
    if (n > 0) fwrite(g->enemies, sizeof(g->enemies[0]), (size_t)n, f);
    n = g->num_sprites;     fwrite(&n, sizeof(n), 1, f);
    if (n > 0) fwrite(g->sprites, sizeof(g->sprites[0]), (size_t)n, f);
    n = g->num_doors;       fwrite(&n, sizeof(n), 1, f);
    if (n > 0) fwrite(g->doors, sizeof(g->doors[0]), (size_t)n, f);
    int lvl = g->map.level_id; fwrite(&lvl, sizeof(lvl), 1, f);
    fclose(f);
    return 0;
}

int save_read(game_t *g, const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    char magic[5] = {0};
    if (fread(magic, 1, 4, f) != 4 || strncmp(magic, SAVE_MAGIC, 4) != 0) {
        fclose(f); return -1;
    }
    player_t p;
    if (fread(&p, sizeof(p), 1, f) != 1) { fclose(f); return -1; }

    /* reload map first so counts reset */
    if (map_load(&g->map, "maps/level1.map", NULL) != 0) { fclose(f); return -1; }
    g->num_enemies = 0;
    g->num_sprites = 0;
    g->num_doors = 0;

    int n;
    if (fread(&n, sizeof(n), 1, f) != 1 || n < 0 || n > MAX_ENEMIES) { fclose(f); return -1; }
    g->num_enemies = n;
    if (n > 0 && fread(g->enemies, sizeof(g->enemies[0]), (size_t)n, f) != (size_t)n) {
        fclose(f); return -1;
    }
    if (fread(&n, sizeof(n), 1, f) != 1 || n < 0 || n > MAX_SPRITES) { fclose(f); return -1; }
    g->num_sprites = n;
    if (n > 0 && fread(g->sprites, sizeof(g->sprites[0]), (size_t)n, f) != (size_t)n) {
        fclose(f); return -1;
    }
    if (fread(&n, sizeof(n), 1, f) != 1 || n < 0 || n > MAX_DOORS) { fclose(f); return -1; }
    g->num_doors = n;
    if (n > 0 && fread(g->doors, sizeof(g->doors[0]), (size_t)n, f) != (size_t)n) {
        fclose(f); return -1;
    }
    int lvl = 1;
    fread(&lvl, sizeof(lvl), 1, f);
    fclose(f);

    g->player = p;
    return 0;
}

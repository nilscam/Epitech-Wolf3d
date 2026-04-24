#include "wolf3d.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

static int tile_from_char(char c)
{
    switch (c) {
        case ' ':
        case '.':  return TILE_EMPTY;
        case '1':
        case '#':  return TILE_WALL_BRICK;
        case '2':  return TILE_WALL_STONE;
        case '3':  return TILE_WALL_WOOD;
        case '4':  return TILE_WALL_METAL;
        case '!':  return TILE_WALL_BRICK_TALL;
        case '@':  return TILE_WALL_STONE_TALL;
        case '^':  return TILE_WALL_COLUMN;
        case 'D':
        case 'd':  return TILE_DOOR;   /* 'd' = locked door, handled separately */
        case 'X':  return TILE_EXIT;
        default:   return TILE_EMPTY;  /* sprites & spawns are placed on empty */
    }
}

static bool is_spawn_char(char c) { return c == 'P'; }
static bool is_enemy_grunt(char c) { return c == 'G'; }
static bool is_enemy_dog(char c)   { return c == 'g'; }
static bool is_sprite_char(char c, int *type)
{
    switch (c) {
        case 'B': *type = SPR_BARREL; return true;
        case 'L': *type = SPR_LAMP;   return true;
        case 'K': *type = SPR_KEY;    return true;
        case 'M': *type = SPR_MEDKIT; return true;
        default: return false;
    }
}

int map_load(map_t *m, const char *path, game_t *g)
{
    FILE *f = fopen(path, "r");
    if (!f) return die("cannot open map file");

    char line[512];
    if (!fgets(line, sizeof(line), f)) {
        fclose(f);
        return die("empty map file");
    }
    int w = 0, h = 0;
    if (sscanf(line, "%d %d", &w, &h) != 2 || w <= 0 || h <= 0 ||
        w >= MAX_MAP_SIZE || h >= MAX_MAP_SIZE) {
        fclose(f);
        return die("invalid map header");
    }
    m->width = w;
    m->height = h;
    m->start_x = 1.5f;
    m->start_y = 1.5f;
    m->start_angle = 0.0f;
    m->level_id = 1;

    if (g) {
        g->num_enemies = 0;
        g->num_sprites = 0;
        g->num_doors = 0;
    }

    for (int y = 0; y < h; y++) {
        if (!fgets(line, sizeof(line), f)) {
            fclose(f);
            return die("map: not enough rows");
        }
        /* strip newline */
        size_t ln = strlen(line);
        while (ln && (line[ln-1] == '\n' || line[ln-1] == '\r')) line[--ln] = 0;
        /* pad short rows with spaces, truncate long ones */
        for (int x = 0; x < w; x++) {
            char c = (x < (int)ln) ? line[x] : ' ';
            m->grid[y][x] = tile_from_char(c);
            if (is_spawn_char(c)) {
                m->start_x = (float)x + 0.5f;
                m->start_y = (float)y + 0.5f;
            } else if (g && is_enemy_grunt(c)) {
                enemy_add(g, (float)x + 0.5f, (float)y + 0.5f, 0);
            } else if (g && is_enemy_dog(c)) {
                enemy_add(g, (float)x + 0.5f, (float)y + 0.5f, 1);
            } else {
                int stype = 0;
                if (g && is_sprite_char(c, &stype)) {
                    sprite_add(g, (float)x + 0.5f, (float)y + 0.5f, stype);
                }
            }
            /* register door instances for the door system */
            if (g && m->grid[y][x] == TILE_DOOR && g->num_doors < MAX_DOORS) {
                door_t *d = &g->doors[g->num_doors++];
                d->tile_x = x;
                d->tile_y = y;
                d->openness = 0.0f;
                d->state = 0;
                d->timer = 0.0f;
                d->locked = (c == 'd');   /* lowercase 'd' = locked */
                d->active = true;
            }
        }
    }
    /* border check: walls around the map */
    for (int x = 0; x < w; x++) {
        if (m->grid[0][x] == TILE_EMPTY) m->grid[0][x] = TILE_WALL_BRICK;
        if (m->grid[h-1][x] == TILE_EMPTY) m->grid[h-1][x] = TILE_WALL_BRICK;
    }
    for (int y = 0; y < h; y++) {
        if (m->grid[y][0] == TILE_EMPTY) m->grid[y][0] = TILE_WALL_BRICK;
        if (m->grid[y][w-1] == TILE_EMPTY) m->grid[y][w-1] = TILE_WALL_BRICK;
    }
    fclose(f);
    return 0;
}

bool map_is_wall(const map_t *m, int x, int y)
{
    if (x < 0 || y < 0 || x >= m->width || y >= m->height)
        return true;
    int t = m->grid[y][x];
    return t == TILE_WALL_BRICK      || t == TILE_WALL_STONE ||
           t == TILE_WALL_WOOD       || t == TILE_WALL_METAL ||
           t == TILE_WALL_BRICK_TALL || t == TILE_WALL_STONE_TALL ||
           t == TILE_WALL_COLUMN;
}

bool map_is_blocking(const game_t *g, float fx, float fy)
{
    int x = (int)fx;
    int y = (int)fy;
    if (x < 0 || y < 0 || x >= g->map.width || y >= g->map.height)
        return true;
    int t = g->map.grid[y][x];
    if (t == TILE_EMPTY || t == TILE_EXIT) {
        /* Barrels block movement even though they live in the sprite list. */
        for (int i = 0; i < g->num_sprites; i++) {
            const sprite_t *s = &g->sprites[i];
            if (!s->active || s->texture != SPR_BARREL) continue;
            float dx = fx - s->pos.x;
            float dy = fy - s->pos.y;
            if (dx * dx + dy * dy < 0.16f)   /* 0.4 unit radius */
                return true;
        }
        return false;
    }
    if (t == TILE_DOOR) {
        for (int i = 0; i < g->num_doors; i++) {
            const door_t *d = &g->doors[i];
            if (d->tile_x == x && d->tile_y == y)
                return d->openness < 0.8f;
        }
        return true;
    }
    return true;   /* all wall tiles (regular or tall) block movement */
}

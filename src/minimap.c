#include "wolf3d.h"
#include <math.h>

static sfColor rgba_(int r, int g, int b, int a)
{
    sfColor c = { (sfUint8)r, (sfUint8)g, (sfUint8)b, (sfUint8)a };
    return c;
}
static sfColor rgb_(int r, int g, int b) { return rgba_(r, g, b, 255); }

static void draw_rect(sfRenderWindow *win, int x, int y, int w, int h, sfColor c)
{
    sfRectangleShape *r = sfRectangleShape_create();
    sfVector2f size = { (float)w, (float)h };
    sfVector2f pos  = { (float)x, (float)y };
    sfRectangleShape_setSize(r, size);
    sfRectangleShape_setPosition(r, pos);
    sfRectangleShape_setFillColor(r, c);
    sfRenderWindow_drawRectangleShape(win, r, NULL);
    sfRectangleShape_destroy(r);
}

void minimap_render(game_t *g)
{
    sfRenderWindow *win = g->gfx.window;
    int scale = 8;
    int margin = 16;
    int w = g->map.width  * scale;
    int h = g->map.height * scale;

    /* cap to reasonable size */
    int max_w = g->gfx.width  / 4;
    int max_h = g->gfx.height / 4;
    while (w > max_w || h > max_h) { scale--; if (scale < 2) { scale = 2; break; } w = g->map.width * scale; h = g->map.height * scale; }

    int x0 = g->gfx.width - w - margin;
    int y0 = margin;

    draw_rect(win, x0 - 2, y0 - 2, w + 4, h + 4, rgba_(20, 20, 25, 220));

    for (int y = 0; y < g->map.height; y++) {
        for (int x = 0; x < g->map.width; x++) {
            int t = g->map.grid[y][x];
            sfColor col = rgba_(25, 25, 30, 180);
            if (t == TILE_WALL_BRICK) col = rgb_(130, 60, 50);
            else if (t == TILE_WALL_STONE) col = rgb_(110, 110, 120);
            else if (t == TILE_WALL_WOOD) col = rgb_(110, 70, 30);
            else if (t == TILE_WALL_METAL) col = rgb_(150, 150, 160);
            else if (t == TILE_WALL_BRICK_TALL) col = rgb_(180, 80, 60);
            else if (t == TILE_WALL_STONE_TALL) col = rgb_(150, 150, 170);
            else if (t == TILE_WALL_COLUMN) col = rgb_(220, 180, 200);
            else if (t == TILE_DOOR) col = rgb_(200, 180, 60);
            else if (t == TILE_EXIT) col = rgb_(60, 200, 100);
            else col = rgba_(60, 60, 70, 180);
            draw_rect(win, x0 + x * scale, y0 + y * scale, scale, scale, col);
        }
    }

    /* enemies */
    for (int i = 0; i < g->num_enemies; i++) {
        const enemy_t *e = &g->enemies[i];
        if (!e->active || e->state == 4) continue;
        int px = x0 + (int)(e->pos.x * (float)scale) - scale / 4;
        int py = y0 + (int)(e->pos.y * (float)scale) - scale / 4;
        draw_rect(win, px, py, scale / 2, scale / 2, rgb_(220, 50, 50));
    }

    /* player + facing line */
    int pxp = x0 + (int)(g->player.pos.x * (float)scale);
    int pyp = y0 + (int)(g->player.pos.y * (float)scale);
    draw_rect(win, pxp - 2, pyp - 2, 4, 4, rgb_(240, 240, 60));
    int fx = pxp + (int)(g->player.dir.x * (float)(scale * 2));
    int fy = pyp + (int)(g->player.dir.y * (float)(scale * 2));
    int dx = fx - pxp, dy = fy - pyp;
    int steps = (abs(dx) > abs(dy)) ? abs(dx) : abs(dy);
    if (steps < 1) steps = 1;
    for (int s = 0; s <= steps; s++) {
        int lx = pxp + dx * s / steps;
        int ly = pyp + dy * s / steps;
        draw_rect(win, lx, ly, 1, 1, rgb_(255, 255, 80));
    }
}

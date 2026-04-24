#include "wolf3d.h"
#include "font.h"
#include <stdio.h>

static sfColor c_rgb(int r, int g, int b)
{
    sfColor c = { (sfUint8)r, (sfUint8)g, (sfUint8)b, 255 };
    return c;
}

static sfColor c_rgba(int r, int g, int b, int a)
{
    sfColor c = { (sfUint8)r, (sfUint8)g, (sfUint8)b, (sfUint8)a };
    return c;
}

static void draw_rect(sfRenderWindow *win, int x, int y, int w, int h, sfColor col)
{
    sfRectangleShape *r = sfRectangleShape_create();
    sfVector2f size = { (float)w, (float)h };
    sfVector2f pos  = { (float)x, (float)y };
    sfRectangleShape_setSize(r, size);
    sfRectangleShape_setPosition(r, pos);
    sfRectangleShape_setFillColor(r, col);
    sfRenderWindow_drawRectangleShape(win, r, NULL);
    sfRectangleShape_destroy(r);
}

static void draw_frame(sfRenderWindow *win, int x, int y, int w, int h, int th, sfColor col)
{
    draw_rect(win, x,           y,            w,  th, col);
    draw_rect(win, x,           y + h - th,   w,  th, col);
    draw_rect(win, x,           y,            th, h,  col);
    draw_rect(win, x + w - th,  y,            th, h,  col);
}

void hud_render(game_t *g)
{
    sfRenderWindow *win = g->gfx.window;
    int w = g->gfx.width;
    int h = g->gfx.height;

    /* bottom bar */
    int bar_h = 60;
    draw_rect(win, 0, h - bar_h, w, bar_h, c_rgba(10, 10, 14, 200));
    draw_rect(win, 0, h - bar_h, w, 2, c_rgba(110, 90, 60, 255));

    /* crosshair */
    int cx = w / 2, cy = h / 2;
    draw_rect(win, cx - 6, cy - 1, 12, 2, c_rgba(220, 220, 220, 180));
    draw_rect(win, cx - 1, cy - 6, 2, 12, c_rgba(220, 220, 220, 180));

    /* health label + bar */
    font_draw_text(win, "HEALTH", 16, h - bar_h + 10, 2, c_rgb(200, 200, 210));
    int hp_w = 220;
    int hp_fill = (int)(g->player.health * (float)hp_w / 100.0f);
    if (hp_fill < 0) hp_fill = 0;
    if (hp_fill > hp_w) hp_fill = hp_w;
    draw_rect(win, 16, h - bar_h + 30, hp_w, 16, c_rgba(30, 10, 10, 200));
    sfColor hp_col = g->player.health > 50.0f
        ? c_rgb(90, 200, 80)
        : (g->player.health > 25.0f ? c_rgb(230, 180, 40) : c_rgb(220, 50, 40));
    draw_rect(win, 16, h - bar_h + 30, hp_fill, 16, hp_col);
    draw_frame(win, 16, h - bar_h + 30, hp_w, 16, 2, c_rgb(130, 130, 140));

    /* ammo */
    char buf[64];
    snprintf(buf, sizeof(buf), "AMMO %d", g->player.ammo);
    font_draw_text(win, buf, 260, h - bar_h + 20, 2, c_rgb(230, 200, 120));

    /* score */
    snprintf(buf, sizeof(buf), "SCORE %d", g->player.score);
    font_draw_text(win, buf, 420, h - bar_h + 20, 2, c_rgb(200, 200, 210));

    /* keys */
    if (g->player.keys > 0) {
        snprintf(buf, sizeof(buf), "KEYS %d", g->player.keys);
        font_draw_text(win, buf, 600, h - bar_h + 20, 2, c_rgb(230, 190, 40));
    }

    /* flashlight indicator */
    if (g->player.flashlight)
        font_draw_text(win, "LIGHT ON", w - 180, h - bar_h + 20, 2, c_rgb(240, 230, 150));
    else
        font_draw_text(win, "LIGHT OFF", w - 200, h - bar_h + 20, 2, c_rgb(120, 120, 130));
}

#include "wolf3d.h"
#include "font.h"
#include <stdio.h>
#include <string.h>

static sfColor col_rgba(int r, int g, int b, int a)
{
    sfColor c = { (sfUint8)r, (sfUint8)g, (sfUint8)b, (sfUint8)a };
    return c;
}
static sfColor col_rgb(int r, int g, int b) { return col_rgba(r, g, b, 255); }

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

static const char *main_items[] = {
    "START NEW GAME",
    "CONTINUE",
    "SETTINGS",
    "QUIT",
};
#define MAIN_N ((int)(sizeof(main_items) / sizeof(main_items[0])))

static void confirm(game_t *g)
{
    audio_play(g->audio.menu, g->settings.volume_sfx);
}

void menu_update(game_t *g)
{
    if (input_just_pressed(g, sfKeyUp))   { g->menu_index = (g->menu_index - 1 + MAIN_N) % MAIN_N; confirm(g); }
    if (input_just_pressed(g, sfKeyDown)) { g->menu_index = (g->menu_index + 1) % MAIN_N;          confirm(g); }
    if (input_just_pressed(g, sfKeyEscape)) { g->state = STATE_QUIT; return; }
    if (input_just_pressed(g, sfKeyEnter) || input_just_pressed(g, sfKeySpace)) {
        confirm(g);
        switch (g->menu_index) {
            case 0: /* new game */
                game_reset(g);
                sfRenderWindow_setMouseCursorVisible(g->gfx.window, false);
                audio_music_play(&g->audio);
                break;
            case 1: /* continue */
                if (save_read(g, "saves/slot1.sav") == 0) {
                    g->state = STATE_PLAYING;
                    sfRenderWindow_setMouseCursorVisible(g->gfx.window, false);
                    audio_music_play(&g->audio);
                }
                break;
            case 2: g->state = STATE_SETTINGS; g->settings_index = 0; break;
            case 3: g->state = STATE_QUIT; break;
        }
    }
}

void menu_render(game_t *g)
{
    sfRenderWindow *win = g->gfx.window;
    int w = g->gfx.width, h = g->gfx.height;

    draw_rect(win, 0, 0, w, h, col_rgb(12, 10, 16));
    /* atmospheric vignette */
    for (int i = 0; i < 40; i++) {
        int a = 100 - i * 2;
        if (a < 0) a = 0;
        draw_rect(win, i, i, w - i*2, 1, col_rgba(0, 0, 0, a));
        draw_rect(win, i, h - i - 1, w - i*2, 1, col_rgba(0, 0, 0, a));
    }

    font_draw_text_centered(win, "WOLF 3D",          w / 2, 100, 8, col_rgb(220, 60, 40));
    font_draw_text_centered(win, "A RAYCASTED DESCENT", w / 2, 200, 3, col_rgb(160, 140, 120));

    for (int i = 0; i < MAIN_N; i++) {
        int y = 340 + i * 60;
        bool sel = (i == g->menu_index);
        sfColor c = sel ? col_rgb(240, 200, 120) : col_rgb(140, 140, 150);
        if (sel) {
            draw_rect(win, w / 2 - 220, y - 6, 440, 48, col_rgba(60, 20, 20, 160));
            font_draw_text(win, ">",  w / 2 - 220, y + 6, 4, col_rgb(220, 80, 40));
            font_draw_text(win, "<",  w / 2 + 180, y + 6, 4, col_rgb(220, 80, 40));
        }
        font_draw_text_centered(win, main_items[i], w / 2, y + 6, 4, c);
    }

    font_draw_text_centered(win, "UP DOWN TO MOVE  ENTER TO SELECT",
                            w / 2, h - 50, 2, col_rgb(80, 80, 90));
}

/* pause screen */
void pause_update(game_t *g)
{
    if (input_just_pressed(g, sfKeyEscape)) {
        g->state = STATE_PLAYING;
        sfRenderWindow_setMouseCursorVisible(g->gfx.window, false);
        return;
    }
    if (input_just_pressed(g, sfKeyEnter)) {
        g->state = STATE_PLAYING;
        sfRenderWindow_setMouseCursorVisible(g->gfx.window, false);
        return;
    }
    if (input_just_pressed(g, sfKeyM)) {
        g->state = STATE_MENU;
        g->menu_index = 0;
        audio_music_stop(&g->audio);
        sfRenderWindow_setMouseCursorVisible(g->gfx.window, true);
    }
    if (input_just_pressed(g, sfKeyS)) {
        save_write(g, "saves/slot1.sav");
    }
}

void pause_render(game_t *g)
{
    sfRenderWindow *win = g->gfx.window;
    int w = g->gfx.width, h = g->gfx.height;
    draw_rect(win, 0, 0, w, h, col_rgba(0, 0, 0, 160));
    font_draw_text_centered(win, "PAUSED", w / 2, h / 2 - 120, 8, col_rgb(240, 220, 160));
    font_draw_text_centered(win, "ESC OR ENTER TO RESUME",  w / 2, h / 2,          3, col_rgb(180, 180, 190));
    font_draw_text_centered(win, "PRESS S TO SAVE",         w / 2, h / 2 + 60,     3, col_rgb(180, 180, 190));
    font_draw_text_centered(win, "PRESS M FOR MAIN MENU",   w / 2, h / 2 + 120,    3, col_rgb(180, 180, 190));
}

/* game over */
void gameover_update(game_t *g)
{
    if (input_just_pressed(g, sfKeyEnter) || input_just_pressed(g, sfKeySpace)) {
        game_reset(g);
        sfRenderWindow_setMouseCursorVisible(g->gfx.window, false);
    }
    if (input_just_pressed(g, sfKeyEscape)) {
        g->state = STATE_MENU;
        sfRenderWindow_setMouseCursorVisible(g->gfx.window, true);
        audio_music_stop(&g->audio);
    }
}

void gameover_render(game_t *g)
{
    sfRenderWindow *win = g->gfx.window;
    int w = g->gfx.width, h = g->gfx.height;
    draw_rect(win, 0, 0, w, h, col_rgba(60, 0, 0, 180));
    font_draw_text_centered(win, "YOU DIED",          w / 2, h / 2 - 100, 10, col_rgb(240, 40, 40));
    font_draw_text_centered(win, "ENTER TO RESTART",  w / 2, h / 2 + 50,  3,  col_rgb(200, 200, 210));
    font_draw_text_centered(win, "ESC FOR MAIN MENU", w / 2, h / 2 + 100, 3,  col_rgb(200, 200, 210));
}

/* win */
void win_update(game_t *g)
{
    if (input_just_pressed(g, sfKeyEnter) || input_just_pressed(g, sfKeyEscape)) {
        g->state = STATE_MENU;
        sfRenderWindow_setMouseCursorVisible(g->gfx.window, true);
        audio_music_stop(&g->audio);
    }
}

void win_render(game_t *g)
{
    sfRenderWindow *win = g->gfx.window;
    int w = g->gfx.width, h = g->gfx.height;
    draw_rect(win, 0, 0, w, h, col_rgba(10, 30, 20, 180));
    font_draw_text_centered(win, "YOU ESCAPED",      w / 2, h / 2 - 120, 8, col_rgb(120, 240, 160));
    char buf[64];
    snprintf(buf, sizeof(buf), "SCORE %d", g->player.score);
    font_draw_text_centered(win, buf,                w / 2, h / 2,       4, col_rgb(240, 230, 160));
    font_draw_text_centered(win, "ENTER TO CONTINUE", w / 2, h / 2 + 80, 3, col_rgb(200, 200, 210));
}

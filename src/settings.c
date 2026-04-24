#include "wolf3d.h"
#include "font.h"
#include <stdio.h>
#include <string.h>

static const struct { int w, h; const char *label; } RES[] = {
    {  960,  540, "960 X 540"  },
    { 1280,  720, "1280 X 720" },
    { 1600,  900, "1600 X 900" },
    { 1920, 1080, "1920 X 1080"},
};
#define RES_N ((int)(sizeof(RES) / sizeof(RES[0])))

#define ITEM_SFX        0
#define ITEM_MUSIC      1
#define ITEM_RES        2
#define ITEM_FULLSCREEN 3
#define ITEM_MOUSELOOK  4
#define ITEM_BACK       5
#define ITEM_N          6

static sfColor rgb_(int r, int g, int b) { sfColor c={(sfUint8)r,(sfUint8)g,(sfUint8)b,255}; return c; }
static sfColor rgba_(int r,int g,int b,int a){sfColor c={(sfUint8)r,(sfUint8)g,(sfUint8)b,(sfUint8)a};return c;}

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

void settings_init(settings_t *s)
{
    s->volume_sfx         = 0.6f;
    s->volume_music       = 0.4f;
    s->width              = DEFAULT_WIDTH;
    s->height             = DEFAULT_HEIGHT;
    s->fullscreen         = false;
    s->show_minimap       = true;
    /* Mouse look is off by default: on macOS (especially with trackpads),
       warping the cursor back to the centre every frame is unreliable, which
       causes the camera to spin. Keyboard rotation (Left / Right) works in
       all cases; players with a real mouse can opt in from the settings. */
    s->mouse_look         = false;
    s->mouse_sensitivity  = 0.0025f;
}

void settings_apply(game_t *g)
{
    audio_apply_volume(&g->audio, &g->settings);
    /* Note: resolution/fullscreen changes take effect after restarting the game.
       We surface that expectation in the UI. */
}

static int res_index(const settings_t *s)
{
    for (int i = 0; i < RES_N; i++)
        if (RES[i].w == s->width && RES[i].h == s->height) return i;
    return 1;
}

static void change_value(game_t *g, int item, int delta)
{
    settings_t *s = &g->settings;
    switch (item) {
        case ITEM_SFX:
            s->volume_sfx += (float)delta * 0.05f;
            if (s->volume_sfx < 0.0f) s->volume_sfx = 0.0f;
            if (s->volume_sfx > 1.0f) s->volume_sfx = 1.0f;
            settings_apply(g);
            break;
        case ITEM_MUSIC:
            s->volume_music += (float)delta * 0.05f;
            if (s->volume_music < 0.0f) s->volume_music = 0.0f;
            if (s->volume_music > 1.0f) s->volume_music = 1.0f;
            settings_apply(g);
            break;
        case ITEM_RES: {
            int i = res_index(s);
            i = (i + delta + RES_N) % RES_N;
            s->width  = RES[i].w;
            s->height = RES[i].h;
            break;
        }
        case ITEM_FULLSCREEN:
            s->fullscreen = !s->fullscreen;
            break;
        case ITEM_MOUSELOOK:
            s->mouse_look = !s->mouse_look;
            break;
    }
}

void settings_update(game_t *g)
{
    if (input_just_pressed(g, sfKeyUp))    { g->settings_index = (g->settings_index - 1 + ITEM_N) % ITEM_N; }
    if (input_just_pressed(g, sfKeyDown))  { g->settings_index = (g->settings_index + 1) % ITEM_N; }
    if (input_just_pressed(g, sfKeyLeft))  { change_value(g, g->settings_index, -1); }
    if (input_just_pressed(g, sfKeyRight)) { change_value(g, g->settings_index, +1); }
    if (input_just_pressed(g, sfKeyEscape)) { g->state = STATE_MENU; g->menu_index = 2; return; }
    if (input_just_pressed(g, sfKeyEnter)) {
        if (g->settings_index == ITEM_BACK) { g->state = STATE_MENU; g->menu_index = 2; return; }
        if (g->settings_index == ITEM_FULLSCREEN) change_value(g, ITEM_FULLSCREEN, 0);
        if (g->settings_index == ITEM_MOUSELOOK)  change_value(g, ITEM_MOUSELOOK,  0);
    }
}

static void draw_slider(sfRenderWindow *win, int x, int y, float value, bool sel)
{
    int w = 300, h = 20;
    draw_rect(win, x, y, w, h, rgba_(30, 30, 40, 200));
    draw_rect(win, x, y, (int)(value * (float)w), h, sel ? rgb_(220, 180, 80) : rgb_(120, 110, 90));
    draw_rect(win, x, y, w, 2, rgb_(80, 80, 90));
    draw_rect(win, x, y + h - 2, w, 2, rgb_(80, 80, 90));
    draw_rect(win, x, y, 2, h, rgb_(80, 80, 90));
    draw_rect(win, x + w - 2, y, 2, h, rgb_(80, 80, 90));
}

void settings_render(game_t *g)
{
    sfRenderWindow *win = g->gfx.window;
    int w = g->gfx.width, h = g->gfx.height;
    draw_rect(win, 0, 0, w, h, rgb_(12, 10, 16));
    font_draw_text_centered(win, "SETTINGS", w / 2, 80, 6, rgb_(220, 200, 140));

    int base_y = 220;
    int step   = 80;

    const char *labels[] = {
        "SFX VOLUME", "MUSIC VOLUME", "RESOLUTION", "FULLSCREEN", "MOUSE LOOK", "BACK"
    };

    for (int i = 0; i < ITEM_N; i++) {
        int y = base_y + i * step;
        bool sel = (i == g->settings_index);
        sfColor c = sel ? rgb_(240, 200, 120) : rgb_(140, 140, 150);

        font_draw_text(win, labels[i], 180, y + 4, 3, c);

        if (i == ITEM_SFX)   draw_slider(win, 620, y + 4, g->settings.volume_sfx,   sel);
        if (i == ITEM_MUSIC) draw_slider(win, 620, y + 4, g->settings.volume_music, sel);
        if (i == ITEM_RES) {
            int idx = res_index(&g->settings);
            font_draw_text(win, RES[idx].label, 620, y + 4, 3, c);
            font_draw_text(win, "< >", 860, y + 4, 3, sel ? rgb_(220, 130, 40) : rgb_(90, 90, 95));
        }
        if (i == ITEM_FULLSCREEN) {
            font_draw_text(win, g->settings.fullscreen ? "ON" : "OFF", 620, y + 4, 3, c);
        }
        if (i == ITEM_MOUSELOOK) {
            font_draw_text(win, g->settings.mouse_look ? "ON" : "OFF", 620, y + 4, 3, c);
        }

        if (sel) {
            font_draw_text(win, ">", 140, y + 4, 3, rgb_(220, 80, 40));
        }
    }

    font_draw_text_centered(win, "RESOLUTION AND FULLSCREEN APPLY NEXT LAUNCH",
                            w / 2, h - 90, 2, rgb_(100, 100, 110));
    font_draw_text_centered(win, "LEFT RIGHT TO CHANGE  ESC TO GO BACK",
                            w / 2, h - 60, 2, rgb_(100, 100, 110));
}

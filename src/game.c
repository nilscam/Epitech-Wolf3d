#include "wolf3d.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int gfx_create_framebuffer(gfx_t *gfx, int w, int h)
{
    gfx->width = w;
    gfx->height = h;
    gfx->frame_pixels = calloc((size_t)w * (size_t)h * 4, 1);
    if (!gfx->frame_pixels)
        return die("out of memory (frame pixels)");
    gfx->z_buffer = calloc((size_t)w, sizeof(float));
    if (!gfx->z_buffer)
        return die("out of memory (z buffer)");
    sfVector2u tex_size = { (unsigned)w, (unsigned)h };
    gfx->frame_texture = sfTexture_create(tex_size);
    if (!gfx->frame_texture)
        return die("failed to create frame texture");
    gfx->frame_sprite = sfSprite_create(gfx->frame_texture);
    if (!gfx->frame_sprite)
        return die("failed to create frame sprite");
    return 0;
}

static void gfx_destroy_framebuffer(gfx_t *gfx)
{
    if (gfx->frame_sprite)   sfSprite_destroy(gfx->frame_sprite);
    if (gfx->frame_texture)  sfTexture_destroy(gfx->frame_texture);
    free(gfx->frame_pixels);
    free(gfx->z_buffer);
    gfx->frame_sprite = NULL;
    gfx->frame_texture = NULL;
    gfx->frame_pixels = NULL;
    gfx->z_buffer = NULL;
}

static int gfx_create_window(game_t *g)
{
    sfVideoMode mode = {
        { (unsigned)g->settings.width, (unsigned)g->settings.height },
        32
    };
    uint32_t       style = g->settings.fullscreen ? (uint32_t)sfNone
                                                  : (sfTitlebar | sfClose);
    sfWindowState  state = g->settings.fullscreen ? sfFullscreen : sfWindowed;
    sfContextSettings ctx = {0};
    g->gfx.window = sfRenderWindow_create(mode, "wolf3d", style, state, &ctx);
    if (!g->gfx.window)
        return die("failed to create window");
    sfRenderWindow_setFramerateLimit(g->gfx.window, 60);
    sfRenderWindow_setMouseCursorVisible(g->gfx.window, false);
    return gfx_create_framebuffer(&g->gfx, g->settings.width, g->settings.height);
}

static void gfx_destroy_window(game_t *g)
{
    gfx_destroy_framebuffer(&g->gfx);
    if (g->gfx.window) {
        sfRenderWindow_close(g->gfx.window);
        sfRenderWindow_destroy(g->gfx.window);
        g->gfx.window = NULL;
    }
}

int game_init(game_t *g)
{
    memset(g, 0, sizeof(*g));
    settings_init(&g->settings);

    if (gfx_create_window(g) != 0)
        return EXIT_FAIL;

    /* TTF font is optional — our bitmap font covers all text. Only try loading
       if the file actually exists, to avoid noisy CSFML error messages. */
    {
        FILE *ff = fopen("assets/font.ttf", "rb");
        if (ff) {
            fclose(ff);
            g->gfx.font = sfFont_createFromFile("assets/font.ttf");
        } else {
            g->gfx.font = NULL;
        }
    }

    if (textures_load(&g->tex) != 0)
        return die("failed to load textures");
    audio_load(&g->audio, &g->settings);

    if (map_load(&g->map, "maps/level1.map", g) != 0)
        return die("failed to load map 'maps/level1.map'");

    player_init(&g->player, g->map.start_x, g->map.start_y, g->map.start_angle);
    g->state = STATE_MENU;
    sfRenderWindow_setMouseCursorVisible(g->gfx.window, true);
    g->clock = sfClock_create();
    g->dt = 0.0f;
    g->total_time = 0.0f;
    return 0;
}

void game_destroy(game_t *g)
{
    audio_destroy(&g->audio);
    textures_destroy(&g->tex);
    if (g->gfx.font) { sfFont_destroy(g->gfx.font); g->gfx.font = NULL; }
    if (g->clock)    { sfClock_destroy(g->clock);  g->clock = NULL; }
    gfx_destroy_window(g);
}

void game_reset(game_t *g)
{
    /* reload map and reset enemies/sprites/doors */
    if (map_load(&g->map, "maps/level1.map", g) != 0) {
        die("failed to reload map");
        return;
    }
    player_init(&g->player, g->map.start_x, g->map.start_y, g->map.start_angle);
    g->state = STATE_PLAYING;
}

static void update_dt(game_t *g)
{
    sfTime t = sfClock_restart(g->clock);
    g->dt = sfTime_asSeconds(t);
    if (g->dt > 0.1f) g->dt = 0.1f;   /* avoid huge dt after pause */
    g->total_time += g->dt;
}

static void play_update(game_t *g)
{
    player_update(g, g->dt);
    doors_update(g, g->dt);
    enemies_update(g, g->dt);
    weapon_update(g, g->dt);

    if (input_just_pressed(g, sfKeyEscape)) {
        g->state = STATE_PAUSED;
        sfRenderWindow_setMouseCursorVisible(g->gfx.window, true);
        return;
    }
    if (input_just_pressed(g, sfKeyTab)) {
        save_write(g, "saves/slot1.sav");
    }
    if (input_just_pressed(g, sfKeyM)) {
        g->settings.show_minimap = !g->settings.show_minimap;
    }
    if (g->player.health <= 0.0f) {
        g->state = STATE_GAMEOVER;
        sfRenderWindow_setMouseCursorVisible(g->gfx.window, true);
    }
    /* reaching exit tile = win */
    int tx = (int)g->player.pos.x;
    int ty = (int)g->player.pos.y;
    if (tx >= 0 && ty >= 0 && tx < g->map.width && ty < g->map.height) {
        if (g->map.grid[ty][tx] == TILE_EXIT) {
            g->state = STATE_WIN;
            sfRenderWindow_setMouseCursorVisible(g->gfx.window, true);
        }
    }
}

static void play_render(game_t *g)
{
    render_clear(&g->gfx);
    raycast_frame(g);
    sprite_render_all(g);
    render_flashlight(g);
    render_hurt_flash(g);
    render_present(&g->gfx);
    weapon_render(g);
    hud_render(g);
    if (g->settings.show_minimap)
        minimap_render(g);
}

void game_run(game_t *g)
{
    while (g->state != STATE_QUIT && sfRenderWindow_isOpen(g->gfx.window)) {
        update_dt(g);
        input_poll(g);

        switch (g->state) {
            case STATE_MENU:     menu_update(g);     break;
            case STATE_PLAYING:  play_update(g);     break;
            case STATE_PAUSED:   pause_update(g);    break;
            case STATE_SETTINGS: settings_update(g); break;
            case STATE_GAMEOVER: gameover_update(g); break;
            case STATE_WIN:      win_update(g);      break;
            default: break;
        }

        sfRenderWindow_clear(g->gfx.window, sfBlack);
        switch (g->state) {
            case STATE_MENU:     menu_render(g);     break;
            case STATE_PLAYING:  play_render(g);     break;
            case STATE_PAUSED:   play_render(g); pause_render(g);    break;
            case STATE_SETTINGS: settings_render(g); break;
            case STATE_GAMEOVER: play_render(g); gameover_render(g); break;
            case STATE_WIN:      play_render(g); win_render(g);      break;
            default: break;
        }
        sfRenderWindow_display(g->gfx.window);
    }
}

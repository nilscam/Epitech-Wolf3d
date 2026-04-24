#include "wolf3d.h"
#include <math.h>

#define WEAPON_COOLDOWN 0.28f
#define WEAPON_RANGE    10.0f

void weapon_update(game_t *g, float dt)
{
    (void)dt;
    (void)g;
    /* cooldown is decremented in player_update */
}

void weapon_fire(game_t *g)
{
    player_t *p = &g->player;
    if (p->weapon_cooldown > 0.0f) return;
    if (p->ammo <= 0) return;
    p->ammo--;
    p->weapon_cooldown = WEAPON_COOLDOWN;

    audio_play(g->audio.shoot, g->settings.volume_sfx);

    /* hitscan: find nearest enemy in the center ray's path */
    int best = -1;
    float best_t = WEAPON_RANGE;
    for (int i = 0; i < g->num_enemies; i++) {
        enemy_t *e = &g->enemies[i];
        if (!e->active) continue;
        if (e->state == 3 || e->state == 4) continue;
        float dx = e->pos.x - p->pos.x;
        float dy = e->pos.y - p->pos.y;
        /* project on dir */
        float t = dx * p->dir.x + dy * p->dir.y;
        if (t <= 0.0f || t > WEAPON_RANGE) continue;
        float px = p->pos.x + p->dir.x * t;
        float py = p->pos.y + p->dir.y * t;
        float perp = sqrtf((px - e->pos.x)*(px - e->pos.x) +
                           (py - e->pos.y)*(py - e->pos.y));
        if (perp > 0.4f) continue;
        /* LOS check: walk a few steps along the ray */
        bool blocked = false;
        int steps = (int)(t * 4.0f);
        for (int s = 1; s < steps; s++) {
            float fx = p->pos.x + p->dir.x * (float)s * 0.25f;
            float fy = p->pos.y + p->dir.y * (float)s * 0.25f;
            if (map_is_blocking(g, fx, fy)) { blocked = true; break; }
        }
        if (blocked) continue;
        if (t < best_t) { best_t = t; best = i; }
    }
    if (best >= 0)
        enemy_damage(g, best, 35.0f);
}

void weapon_render(game_t *g)
{
    player_t *p = &g->player;
    gfx_t *gfx = &g->gfx;
    /* choose frame based on cooldown */
    int frame = (p->weapon_cooldown > WEAPON_COOLDOWN * 0.6f) ? 1 : 0;
    sfTexture *tex = g->tex.weapon_textures[frame];
    if (!tex) return;

    sfSprite *sp = sfSprite_create(tex);
    sfVector2u sz = sfTexture_getSize(tex);

    float scale = (float)gfx->height / (float)sz.y * 0.55f;
    float bob_x = sinf(p->bob_phase)       * 6.0f;
    float bob_y = fabsf(cosf(p->bob_phase)) * 3.0f;
    float px = (float)gfx->width  * 0.5f - (float)sz.x * 0.5f * scale + bob_x;
    float py = (float)gfx->height - (float)sz.y * scale + bob_y;

    sfVector2f position = { px, py };
    sfVector2f sc       = { scale, scale };
    sfSprite_setPosition(sp, position);
    sfSprite_setScale(sp, sc);
    sfRenderWindow_drawSprite(gfx->window, sp, NULL);
    sfSprite_destroy(sp);
}

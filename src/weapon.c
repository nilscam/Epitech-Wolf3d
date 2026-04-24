#include "wolf3d.h"
#include <math.h>

#define WEAPON_COOLDOWN   0.28f
#define WEAPON_RANGE      10.0f
#define EXPLOSION_RADIUS  2.0f
#define EXPLOSION_DAMAGE  80.0f

void weapon_update(game_t *g, float dt)
{
    (void)dt;
    (void)g;
    /* cooldown is decremented in player_update */
}

/* LOS raywalk between two world points; true if anything blocks. */
static bool ray_blocked(const game_t *g, float x0, float y0, float x1, float y1)
{
    float dx = x1 - x0, dy = y1 - y0;
    float dist = sqrtf(dx * dx + dy * dy);
    int steps = (int)(dist * 4.0f);
    for (int s = 1; s < steps; s++) {
        float t = (float)s / (float)steps;
        float fx = x0 + dx * t;
        float fy = y0 + dy * t;
        if (s == steps - 1) break;       /* ignore the endpoint itself */
        int ix = (int)fx, iy = (int)fy;
        if (ix < 0 || iy < 0 || ix >= g->map.width || iy >= g->map.height)
            return true;
        int tile = g->map.grid[iy][ix];
        if (tile == TILE_EMPTY || tile == TILE_EXIT) continue;
        if (tile == TILE_DOOR) {
            bool closed = true;
            for (int i = 0; i < g->num_doors; i++) {
                if (g->doors[i].tile_x == ix && g->doors[i].tile_y == iy) {
                    closed = g->doors[i].openness < 0.8f;
                    break;
                }
            }
            if (closed) return true;
            continue;
        }
        return true;
    }
    return false;
}

/* Barrel goes boom: disappear, splash damage to nearby enemies and the
   player if they're standing too close. */
static void barrel_explode(game_t *g, int sprite_idx)
{
    sprite_t *b = &g->sprites[sprite_idx];
    float bx = b->pos.x, by = b->pos.y;
    b->active = false;

    audio_play(g->audio.shoot, g->settings.volume_sfx);
    audio_play(g->audio.hurt,  g->settings.volume_sfx * 0.8f);

    /* enemy splash */
    for (int i = 0; i < g->num_enemies; i++) {
        enemy_t *e = &g->enemies[i];
        if (!e->active || e->state == 3 || e->state == 4) continue;
        float dx = e->pos.x - bx;
        float dy = e->pos.y - by;
        float d  = sqrtf(dx * dx + dy * dy);
        if (d > EXPLOSION_RADIUS) continue;
        if (ray_blocked(g, bx, by, e->pos.x, e->pos.y)) continue;
        float falloff = 1.0f - (d / EXPLOSION_RADIUS);
        enemy_damage(g, i, EXPLOSION_DAMAGE * falloff);
    }

    /* player splash (cover close-range self-damage) */
    float pdx = g->player.pos.x - bx;
    float pdy = g->player.pos.y - by;
    float pd  = sqrtf(pdx * pdx + pdy * pdy);
    if (pd < EXPLOSION_RADIUS && !ray_blocked(g, bx, by, g->player.pos.x, g->player.pos.y)) {
        float falloff = 1.0f - (pd / EXPLOSION_RADIUS);
        g->player.health     -= EXPLOSION_DAMAGE * 0.5f * falloff;
        g->player.hurt_flash  = 0.8f;
    }

    /* chain-react: other barrels in range detonate too */
    for (int i = 0; i < g->num_sprites; i++) {
        if (i == sprite_idx) continue;
        sprite_t *other = &g->sprites[i];
        if (!other->active || other->texture != SPR_BARREL) continue;
        float dx = other->pos.x - bx;
        float dy = other->pos.y - by;
        if (dx * dx + dy * dy < EXPLOSION_RADIUS * EXPLOSION_RADIUS) {
            barrel_explode(g, i);
        }
    }
}

void weapon_fire(game_t *g)
{
    player_t *p = &g->player;
    if (p->weapon_cooldown > 0.0f) return;
    if (p->ammo <= 0) return;
    p->ammo--;
    p->weapon_cooldown = WEAPON_COOLDOWN;

    audio_play(g->audio.shoot, g->settings.volume_sfx);

    /* hitscan: find nearest enemy OR barrel intersected by the aim ray. */
    int   best_kind = -1;   /* 0 = enemy, 1 = barrel */
    int   best_idx  = -1;
    float best_t    = WEAPON_RANGE;

    for (int i = 0; i < g->num_enemies; i++) {
        enemy_t *e = &g->enemies[i];
        if (!e->active || e->state == 3 || e->state == 4) continue;
        float dx = e->pos.x - p->pos.x;
        float dy = e->pos.y - p->pos.y;
        float t = dx * p->dir.x + dy * p->dir.y;
        if (t <= 0.0f || t > WEAPON_RANGE) continue;
        float hx = p->pos.x + p->dir.x * t;
        float hy = p->pos.y + p->dir.y * t;
        float perp = sqrtf((hx - e->pos.x)*(hx - e->pos.x) +
                           (hy - e->pos.y)*(hy - e->pos.y));
        if (perp > 0.4f) continue;
        if (ray_blocked(g, p->pos.x, p->pos.y, hx, hy)) continue;
        if (t < best_t) { best_t = t; best_idx = i; best_kind = 0; }
    }

    for (int i = 0; i < g->num_sprites; i++) {
        sprite_t *s = &g->sprites[i];
        if (!s->active || s->texture != SPR_BARREL) continue;
        float dx = s->pos.x - p->pos.x;
        float dy = s->pos.y - p->pos.y;
        float t = dx * p->dir.x + dy * p->dir.y;
        if (t <= 0.0f || t > WEAPON_RANGE) continue;
        float hx = p->pos.x + p->dir.x * t;
        float hy = p->pos.y + p->dir.y * t;
        float perp = sqrtf((hx - s->pos.x)*(hx - s->pos.x) +
                           (hy - s->pos.y)*(hy - s->pos.y));
        if (perp > 0.35f) continue;
        if (ray_blocked(g, p->pos.x, p->pos.y, hx, hy)) continue;
        if (t < best_t) { best_t = t; best_idx = i; best_kind = 1; }
    }

    if (best_kind == 0) {
        enemy_damage(g, best_idx, 35.0f);
    } else if (best_kind == 1) {
        barrel_explode(g, best_idx);
        g->player.score += 20;
    }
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

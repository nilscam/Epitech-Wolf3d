#include "wolf3d.h"
#include <math.h>
#include <string.h>

#define ENEMY_AGGRO_RANGE   12.0f
#define ENEMY_ATTACK_RANGE  1.2f
#define ENEMY_DAMAGE        12.0f
#define ENEMY_ATTACK_CD     1.2f

void enemy_add(game_t *g, float x, float y, int type)
{
    if (g->num_enemies >= MAX_ENEMIES) return;
    enemy_t *e = &g->enemies[g->num_enemies++];
    memset(e, 0, sizeof(*e));
    e->pos.x = x;
    e->pos.y = y;
    e->facing.x = 0.0f;
    e->facing.y = 1.0f;    /* face "south" until they start moving */
    e->type  = type;
    e->active = true;
    e->state  = 0;
    e->health = (type == 0) ? 70.0f : 40.0f;
    e->speed  = (type == 0) ? 1.5f  : 2.6f;
    e->anim_frame = 0;
    e->attack_cooldown = 0.0f;
    e->state_timer = 0.0f;
}

void enemy_damage(game_t *g, int idx, float dmg)
{
    if (idx < 0 || idx >= g->num_enemies) return;
    enemy_t *e = &g->enemies[idx];
    if (!e->active || e->state == 4) return;
    e->health -= dmg;
    if (e->health <= 0.0f) {
        e->state = 3;               /* dying — plays a short fade before removal */
        e->state_timer = 0.35f;
        g->player.score += (e->type == 0) ? 100 : 50;
        audio_play(g->audio.hurt, g->settings.volume_sfx * 0.9f);
    } else {
        if (e->state == 0) e->state = 1;   /* aggro on hit */
    }
}

static bool has_los(const game_t *g, float ax, float ay, float bx, float by)
{
    float dx = bx - ax, dy = by - ay;
    float dist = sqrtf(dx*dx + dy*dy);
    int steps = (int)(dist * 4.0f);
    if (steps <= 0) return true;
    for (int i = 1; i < steps; i++) {
        float t = (float)i / (float)steps;
        float x = ax + dx * t;
        float y = ay + dy * t;
        if (map_is_blocking(g, x, y)) return false;
    }
    return true;
}

static void move_towards(const game_t *g, enemy_t *e, float tx, float ty, float dt)
{
    float dx = tx - e->pos.x;
    float dy = ty - e->pos.y;
    float d = sqrtf(dx*dx + dy*dy);
    if (d < 0.001f) return;
    e->facing.x = dx / d;
    e->facing.y = dy / d;
    float nx = e->pos.x + e->facing.x * e->speed * dt;
    float ny = e->pos.y + e->facing.y * e->speed * dt;
    if (!map_is_blocking(g, nx, e->pos.y)) e->pos.x = nx;
    if (!map_is_blocking(g, e->pos.x, ny)) e->pos.y = ny;
}

void enemies_update(game_t *g, float dt)
{
    float px = g->player.pos.x, py = g->player.pos.y;
    for (int i = 0; i < g->num_enemies; i++) {
        enemy_t *e = &g->enemies[i];
        if (!e->active) continue;
        if (e->attack_cooldown > 0.0f) e->attack_cooldown -= dt;

        float dx = px - e->pos.x;
        float dy = py - e->pos.y;
        float dist = sqrtf(dx*dx + dy*dy);

        switch (e->state) {
            case 0: /* idle */
                if (dist < ENEMY_AGGRO_RANGE && has_los(g, e->pos.x, e->pos.y, px, py)) {
                    e->state = 1;
                }
                break;
            case 1: /* chase */
                if (dist < ENEMY_ATTACK_RANGE) {
                    e->state = 2;
                } else {
                    /* only chase when we have LOS; otherwise wander slightly */
                    if (has_los(g, e->pos.x, e->pos.y, px, py))
                        move_towards(g, e, px, py, dt);
                }
                break;
            case 2: /* attack */
                if (dist > ENEMY_ATTACK_RANGE * 1.5f) {
                    e->state = 1;
                    break;
                }
                /* face the target while attacking */
                if (dist > 0.001f) {
                    e->facing.x = dx / dist;
                    e->facing.y = dy / dist;
                }
                if (e->attack_cooldown <= 0.0f) {
                    g->player.health -= ENEMY_DAMAGE;
                    g->player.hurt_flash = 0.5f;
                    e->attack_cooldown = ENEMY_ATTACK_CD;
                    audio_play(g->audio.hurt, g->settings.volume_sfx);
                }
                break;
            case 3: /* dying — linger briefly then vanish */
                e->state_timer -= dt;
                if (e->state_timer <= 0.0f) {
                    e->state = 4;
                    e->active = false;   /* stop rendering + block nothing */
                }
                break;
            case 4: /* dead — removed from the world */
                break;
            default: break;
        }

        /* animation only while alive and moving */
        if (e->state == 1 || e->state == 2) {
            e->state_timer += dt;
            if (e->state_timer > 0.25f) {
                e->state_timer -= 0.25f;
                e->anim_frame = (e->anim_frame + 1) & 3;
            }
        }
    }
}

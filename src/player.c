#include "wolf3d.h"
#include <math.h>

#define PICKUP_RADIUS2 0.36f   /* 0.6 units squared */

static void check_pickups(game_t *g)
{
    float px = g->player.pos.x;
    float py = g->player.pos.y;
    for (int i = 0; i < g->num_sprites; i++) {
        sprite_t *s = &g->sprites[i];
        if (!s->active) continue;
        float dx = s->pos.x - px;
        float dy = s->pos.y - py;
        float d2 = dx * dx + dy * dy;
        if (d2 > PICKUP_RADIUS2) continue;
        if (s->texture == SPR_KEY) {
            g->player.keys++;
            g->player.score += 25;
            s->active = false;
            audio_play(g->audio.pickup, g->settings.volume_sfx);
        } else if (s->texture == SPR_MEDKIT) {
            if (g->player.health < 100.0f) {
                g->player.health += 30.0f;
                if (g->player.health > 100.0f) g->player.health = 100.0f;
                g->player.score += 10;
                s->active = false;
                audio_play(g->audio.pickup, g->settings.volume_sfx);
            }
        }
    }
}

void player_init(player_t *p, float x, float y, float angle)
{
    p->pos.x = x;
    p->pos.y = y;
    p->dir.x = cosf(angle);
    p->dir.y = sinf(angle);
    /* camera plane is perpendicular to direction, length determines FOV */
    float plane_len = tanf(FOV * 0.5f);
    p->plane.x = -p->dir.y * plane_len;
    p->plane.y =  p->dir.x * plane_len;
    p->health = 100.0f;
    p->ammo = 24;
    p->score = 0;
    p->keys = 0;
    p->flashlight = true;
    p->bob_phase = 0.0f;
    p->weapon_cooldown = 0.0f;
    p->hurt_flash = 0.0f;
    p->pitch = 0.0f;
    p->is_moving = false;
}

void player_rotate(player_t *p, float angle)
{
    float c = cosf(angle);
    float s = sinf(angle);
    float dx = p->dir.x * c - p->dir.y * s;
    float dy = p->dir.x * s + p->dir.y * c;
    p->dir.x = dx; p->dir.y = dy;
    float px = p->plane.x * c - p->plane.y * s;
    float py = p->plane.x * s + p->plane.y * c;
    p->plane.x = px; p->plane.y = py;
}

void player_move(game_t *g, float forward, float strafe, float dt)
{
    player_t *p = &g->player;
    float fx = p->dir.x * forward + (-p->dir.y) * strafe;
    float fy = p->dir.y * forward + ( p->dir.x) * strafe;
    float nx = p->pos.x + fx * MOVE_SPEED * dt;
    float ny = p->pos.y + fy * MOVE_SPEED * dt;
    /* slide along walls: try x and y separately */
    if (!map_is_blocking(g, nx, p->pos.y)) p->pos.x = nx;
    if (!map_is_blocking(g, p->pos.x, ny)) p->pos.y = ny;
}

void player_update(game_t *g, float dt)
{
    player_t *p = &g->player;

    float forward = 0.0f, strafe = 0.0f;
    if (input_pressed(g, sfKeyZ) || input_pressed(g, sfKeyUp))    forward += 1.0f;
    if (input_pressed(g, sfKeyS) || input_pressed(g, sfKeyDown))  forward -= 1.0f;
    if (input_pressed(g, sfKeyQ))                                 strafe  -= 1.0f;
    if (input_pressed(g, sfKeyD))                                 strafe  += 1.0f;

    p->is_moving = (forward != 0.0f || strafe != 0.0f);
    if (p->is_moving) {
        float len = sqrtf(forward*forward + strafe*strafe);
        forward /= len;
        strafe  /= len;
        player_move(g, forward, strafe, dt);
        p->bob_phase += dt * 8.0f;
    }

    /* pitch (vertical look): PageUp / PageDown to tilt, returns toward
       the horizon when no pitch key is held. Clamped so the horizon stays
       on-screen. */
    if (input_pressed(g, sfKeyPageUp))   p->pitch += 450.0f * dt;
    if (input_pressed(g, sfKeyPageDown)) p->pitch -= 450.0f * dt;
    if (!input_pressed(g, sfKeyPageUp) && !input_pressed(g, sfKeyPageDown)) {
        /* gentle auto-recenter */
        if (p->pitch >  1.0f) p->pitch -= 180.0f * dt;
        else if (p->pitch < -1.0f) p->pitch += 180.0f * dt;
        else p->pitch = 0.0f;
    }
    float max_pitch = (float)(g->gfx.height / 2 - 60);
    if (p->pitch >  max_pitch) p->pitch =  max_pitch;
    if (p->pitch < -max_pitch) p->pitch = -max_pitch;

    /* keyboard rotation */
    if (input_pressed(g, sfKeyLeft))  player_rotate(p, -ROT_SPEED * dt);
    if (input_pressed(g, sfKeyRight)) player_rotate(p,  ROT_SPEED * dt);

    /* mouse look (opt-in from settings) */
    if (g->settings.mouse_look && g->mouse_dx != 0.0f)
        player_rotate(p, g->mouse_dx * g->settings.mouse_sensitivity);

    /* flashlight toggle */
    if (input_just_pressed(g, sfKeyF))
        p->flashlight = !p->flashlight;

    /* open doors */
    if (input_just_pressed(g, sfKeyE))
        door_try_open(g);

    /* fire */
    if (p->weapon_cooldown > 0.0f) p->weapon_cooldown -= dt;
    if (p->hurt_flash > 0.0f)      p->hurt_flash     -= dt;
    if ((g->mouse_left && !g->mouse_left_prev) ||
        input_just_pressed(g, sfKeySpace))
        weapon_fire(g);

    check_pickups(g);
}

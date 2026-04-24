#include "wolf3d.h"
#include <math.h>

#define DOOR_OPEN_SPEED  1.5f
#define DOOR_STAY_TIME   3.0f

door_t *door_at(game_t *g, int tx, int ty)
{
    for (int i = 0; i < g->num_doors; i++) {
        door_t *d = &g->doors[i];
        if (d->active && d->tile_x == tx && d->tile_y == ty)
            return d;
    }
    return NULL;
}

void doors_update(game_t *g, float dt)
{
    for (int i = 0; i < g->num_doors; i++) {
        door_t *d = &g->doors[i];
        if (!d->active) continue;
        switch (d->state) {
            case 1: /* opening */
                d->openness += DOOR_OPEN_SPEED * dt;
                if (d->openness >= 1.0f) {
                    d->openness = 1.0f;
                    d->state = 2;
                    d->timer = 0.0f;
                }
                break;
            case 2: /* open - hold, then close if no one standing on it */
                d->timer += dt;
                if (d->timer > DOOR_STAY_TIME) {
                    int ptx = (int)g->player.pos.x;
                    int pty = (int)g->player.pos.y;
                    if (ptx == d->tile_x && pty == d->tile_y) {
                        /* player standing in doorway — keep waiting */
                        d->timer = DOOR_STAY_TIME - 0.5f;
                    } else {
                        d->state = 3;
                    }
                }
                break;
            case 3: /* closing */
                d->openness -= DOOR_OPEN_SPEED * dt;
                if (d->openness <= 0.0f) {
                    d->openness = 0.0f;
                    d->state = 0;
                }
                break;
            default:
                break;
        }
    }
}

/* Try to open the door directly in front of the player */
void door_try_open(game_t *g)
{
    float fx = g->player.pos.x + g->player.dir.x * 1.1f;
    float fy = g->player.pos.y + g->player.dir.y * 1.1f;
    int tx = (int)fx, ty = (int)fy;
    if (tx < 0 || ty < 0 || tx >= g->map.width || ty >= g->map.height) return;
    if (g->map.grid[ty][tx] != TILE_DOOR) return;
    door_t *d = door_at(g, tx, ty);
    if (!d) return;
    if (d->locked) {
        if (g->player.keys > 0) {
            d->locked = false;
            g->player.keys--;
        } else {
            audio_play(g->audio.menu, g->settings.volume_sfx * 0.5f);
            return;
        }
    }
    if (d->state == 0 || d->state == 3) {
        d->state = 1;
        audio_play(g->audio.door, g->settings.volume_sfx);
    }
}

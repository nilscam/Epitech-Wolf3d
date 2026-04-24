#include "wolf3d.h"
#include <math.h>
#include <stdlib.h>

typedef struct {
    float   x, y;
    int     tex;
    float   dist;
    bool    flip_x;      /* horizontal mirror (used for the "other" side) */
} render_sprite_t;

static void put_pixel(gfx_t *gfx, int x, int y, sfUint8 r, sfUint8 gc, sfUint8 b, sfUint8 a)
{
    if ((unsigned)x >= (unsigned)gfx->width || (unsigned)y >= (unsigned)gfx->height)
        return;
    size_t i = ((size_t)y * (size_t)gfx->width + (size_t)x) * 4;
    if (a >= 250) {
        gfx->frame_pixels[i+0] = r;
        gfx->frame_pixels[i+1] = gc;
        gfx->frame_pixels[i+2] = b;
        gfx->frame_pixels[i+3] = 255;
    } else if (a > 0) {
        int inv = 255 - a;
        gfx->frame_pixels[i+0] = (sfUint8)(((int)r * a + (int)gfx->frame_pixels[i+0] * inv) / 255);
        gfx->frame_pixels[i+1] = (sfUint8)(((int)gc * a + (int)gfx->frame_pixels[i+1] * inv) / 255);
        gfx->frame_pixels[i+2] = (sfUint8)(((int)b * a + (int)gfx->frame_pixels[i+2] * inv) / 255);
        gfx->frame_pixels[i+3] = 255;
    }
}

static int cmp_sprite_far_to_near(const void *a, const void *b)
{
    const render_sprite_t *sa = a;
    const render_sprite_t *sb = b;
    if (sa->dist < sb->dist) return  1;
    if (sa->dist > sb->dist) return -1;
    return 0;
}

static float dist2(float ax, float ay, float bx, float by)
{
    float dx = ax - bx, dy = ay - by;
    return dx*dx + dy*dy;
}

void sprite_add(game_t *g, float x, float y, int type)
{
    if (g->num_sprites >= MAX_SPRITES) return;
    sprite_t *s = &g->sprites[g->num_sprites++];
    s->pos.x = x;
    s->pos.y = y;
    s->texture = type;
    s->active = true;
    s->anim_timer = 0.0f;
    s->anim_frame = 0;
}

void sprite_render_all(game_t *g)
{
    render_sprite_t list[MAX_SPRITES + MAX_ENEMIES];
    int n = 0;

    for (int i = 0; i < g->num_sprites; i++) {
        if (!g->sprites[i].active) continue;
        list[n].x = g->sprites[i].pos.x;
        list[n].y = g->sprites[i].pos.y;
        list[n].tex = g->sprites[i].texture;
        list[n].dist = dist2(list[n].x, list[n].y, g->player.pos.x, g->player.pos.y);
        list[n].flip_x = false;
        n++;
    }
    for (int i = 0; i < g->num_enemies; i++) {
        const enemy_t *e = &g->enemies[i];
        if (!e->active) continue;
        /* Pick the enemy's current facing sprite relative to the viewer.
             dot  = facing . (player_from_enemy);
                 > 0.5  → enemy is looking toward the player  → FRONT
                 < -0.5 → enemy has its back to the player    → BACK
                 else   → side profile
             For sides, a horizontal flip picks left vs. right silhouette via
             the sign of the 2D cross product. */
        float ex = g->player.pos.x - e->pos.x;
        float ey = g->player.pos.y - e->pos.y;
        float elen = sqrtf(ex*ex + ey*ey);
        float fx = e->facing.x, fy = e->facing.y;
        float dot = 0.0f;
        float cross = 0.0f;
        if (elen > 0.001f) {
            ex /= elen; ey /= elen;
            dot   = fx * ex + fy * ey;
            cross = fx * ey - fy * ex;
        }
        int base_front = (e->type == 0) ? SPR_ENEMY_GRUNT      : SPR_ENEMY_DOG;
        int base_side  = (e->type == 0) ? SPR_ENEMY_GRUNT_SIDE : SPR_ENEMY_DOG_SIDE;
        int base_back  = (e->type == 0) ? SPR_ENEMY_GRUNT_BACK : SPR_ENEMY_DOG_BACK;
        int tex_pick;
        bool flip = false;
        if (dot > 0.5f)         tex_pick = base_front;
        else if (dot < -0.5f)   tex_pick = base_back;
        else                    { tex_pick = base_side; flip = (cross > 0.0f); }
        list[n].x = e->pos.x;
        list[n].y = e->pos.y;
        list[n].tex = tex_pick;
        list[n].dist = dist2(list[n].x, list[n].y, g->player.pos.x, g->player.pos.y);
        list[n].flip_x = flip;
        n++;
    }
    qsort(list, (size_t)n, sizeof(list[0]), cmp_sprite_far_to_near);

    const player_t *p = &g->player;
    gfx_t *gfx = &g->gfx;
    int w = gfx->width, h = gfx->height;
    int horizon_y = view_horizon_y(g);
    float invDet = 1.0f / (p->plane.x * p->dir.y - p->dir.x * p->plane.y);

    for (int si = 0; si < n; si++) {
        render_sprite_t *s = &list[si];
        const sfImage *img = g->tex.sprite_images[s->tex];
        if (!img) continue;
        sfVector2u sz = sfImage_getSize(img);
        int tw = (int)sz.x, th = (int)sz.y;

        float spriteX = s->x - p->pos.x;
        float spriteY = s->y - p->pos.y;
        float tX = invDet * ( p->dir.y   * spriteX - p->dir.x   * spriteY);
        float tY = invDet * (-p->plane.y * spriteX + p->plane.x * spriteY);
        if (tY <= 0.05f) continue;   /* behind camera */
        float shadef = 1.0f - tY * 0.06f;
        if (shadef < 0.15f) shadef = 0.15f;

        int screenX = (int)((float)(w / 2) * (1.0f + tX / tY));
        int spriteH = (int)fabsf((float)h / tY);
        if (spriteH < 1) continue;
        int spriteW = spriteH;
        int drawStartY = -spriteH / 2 + horizon_y;
        int drawEndY   =  spriteH / 2 + horizon_y;
        int clipStartY = drawStartY < 0 ? 0 : drawStartY;
        int clipEndY   = drawEndY >= h ? h - 1 : drawEndY;

        int drawStartX = -spriteW / 2 + screenX;
        int drawEndX   =  spriteW / 2 + screenX;
        int clipStartX = drawStartX < 0 ? 0 : drawStartX;
        int clipEndX   = drawEndX >= w ? w - 1 : drawEndX;

        for (int stripe = clipStartX; stripe < clipEndX; stripe++) {
            if (tY >= gfx->z_buffer[stripe]) continue;
            int texX = (int)(256 * (stripe - (-spriteW / 2 + screenX)) * tw / spriteW) / 256;
            if (s->flip_x) texX = tw - 1 - texX;
            if (texX < 0 || texX >= tw) continue;
            for (int y = clipStartY; y < clipEndY; y++) {
                int d = y * 256 - horizon_y * 256 + spriteH * 128;
                int texY = ((d * th) / spriteH) / 256;
                if (texY < 0 || texY >= th) continue;
                sfColor c = img_get(img, (unsigned)texX, (unsigned)texY);
                if (c.a == 0) continue;
                int r = (int)((float)c.r * shadef);
                int gc = (int)((float)c.g * shadef);
                int b = (int)((float)c.b * shadef);
                put_pixel(gfx, stripe, y, (sfUint8)r, (sfUint8)gc, (sfUint8)b, c.a);
            }
        }
    }
}

void sprites_sort(game_t *g) { (void)g; /* sorted per-frame in sprite_render_all */ }

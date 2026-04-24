#include "wolf3d.h"
#include <math.h>
#include <string.h>

static int tile_at(const game_t *g, int x, int y)
{
    if (x < 0 || y < 0 || x >= g->map.width || y >= g->map.height)
        return TILE_WALL_BRICK;
    return g->map.grid[y][x];
}

static bool is_ray_blocker(const game_t *g, int x, int y, float *door_openness)
{
    int t = tile_at(g, x, y);
    if (t == TILE_EMPTY || t == TILE_EXIT) return false;
    if (t == TILE_DOOR) {
        for (int i = 0; i < g->num_doors; i++) {
            const door_t *d = &g->doors[i];
            if (d->tile_x == x && d->tile_y == y) {
                if (door_openness) *door_openness = d->openness;
                return d->openness < 0.95f;
            }
        }
        if (door_openness) *door_openness = 0.0f;
        return true;
    }
    return true;
}

static inline const sfImage *wall_image_for(const textures_t *t, int tile)
{
    int idx = 0;
    switch (tile) {
        case TILE_WALL_BRICK:
        case TILE_WALL_BRICK_TALL: idx = 0; break;
        case TILE_WALL_STONE:
        case TILE_WALL_STONE_TALL: idx = 1; break;
        case TILE_WALL_WOOD:       idx = 2; break;
        case TILE_WALL_METAL:      idx = 3; break;
        case TILE_WALL_COLUMN:     idx = 3; break; /* metal column */
        case TILE_DOOR:            idx = 3; break;
        default:                   idx = 0; break;
    }
    if (idx < 0 || idx >= NUM_WALL_TEX) idx = 0;
    return t->wall_images[idx];
}

static inline float tile_height(int tile)
{
    switch (tile) {
        case TILE_WALL_BRICK_TALL:
        case TILE_WALL_STONE_TALL: return 2.0f;
        case TILE_WALL_COLUMN:     return 3.0f;
        default:                   return 1.0f;
    }
}

static void put_pixel(gfx_t *gfx, int x, int y, sfUint8 r, sfUint8 gc, sfUint8 b)
{
    if ((unsigned)x >= (unsigned)gfx->width || (unsigned)y >= (unsigned)gfx->height)
        return;
    size_t i = ((size_t)y * (size_t)gfx->width + (size_t)x) * 4;
    gfx->frame_pixels[i+0] = r;
    gfx->frame_pixels[i+1] = gc;
    gfx->frame_pixels[i+2] = b;
    gfx->frame_pixels[i+3] = 255;
}

static inline void shade(sfUint8 *r, sfUint8 *gc, sfUint8 *b, float f)
{
    if (f < 0.0f) f = 0.0f;
    if (f > 1.0f) f = 1.0f;
    *r = (sfUint8)((float)*r * f);
    *gc = (sfUint8)((float)*gc * f);
    *b = (sfUint8)((float)*b * f);
}

static float distance_shade(float d)
{
    /* brightness falls off with distance */
    float s = 1.0f - d * 0.07f;
    if (s < 0.12f) s = 0.12f;
    return s;
}

/* Current horizon row in screen space — shifted by the player's pitch and a
   small head-bob while moving. All projection math is centred on this value
   instead of h/2 so the whole camera can look up/down. */
int view_horizon_y(const game_t *g)
{
    int h = g->gfx.height;
    float head_bob = 0.0f;
    if (g->player.is_moving)
        head_bob = sinf(g->player.bob_phase * 2.0f) * 3.0f;
    int y = h / 2 + (int)g->player.pitch + (int)head_bob;
    /* soft clamp so we still get floors / ceilings on-screen */
    int margin = 40;
    if (y < margin)     y = margin;
    if (y > h - margin) y = h - margin;
    return y;
}

/* Cast floor & ceiling per row (Lode approach), centred on the current
   view horizon. Floor is drawn below horizon, ceiling above, with their
   own independent per-row row-distance computation so pitch behaves
   symmetrically in both directions. */
static void draw_floor_ceiling(game_t *g)
{
    const player_t *p = &g->player;
    gfx_t *gfx = &g->gfx;
    int w = gfx->width, h = gfx->height;
    int horizon_y = view_horizon_y(g);
    const sfImage *fimg = g->tex.floor_image;
    const sfImage *cimg = g->tex.ceiling_image;
    if (!fimg || !cimg) return;
    sfVector2u fsize = sfImage_getSize(fimg);
    sfVector2u csize = sfImage_getSize(cimg);
    int fw = (int)fsize.x, fh = (int)fsize.y;
    int cw = (int)csize.x, ch = (int)csize.y;
    if (fw <= 0 || fh <= 0 || cw <= 0 || ch <= 0) return;

    float rayDirX0 = p->dir.x - p->plane.x;
    float rayDirY0 = p->dir.y - p->plane.y;
    float rayDirX1 = p->dir.x + p->plane.x;
    float rayDirY1 = p->dir.y + p->plane.y;
    float posZ = 0.5f * (float)h;

    /* floor: rows below horizon */
    for (int y = horizon_y + 1; y < h; y++) {
        int pp = y - horizon_y;
        float rowDistance = posZ / (float)pp;
        float floorStepX = rowDistance * (rayDirX1 - rayDirX0) / (float)w;
        float floorStepY = rowDistance * (rayDirY1 - rayDirY0) / (float)w;
        float floorX = p->pos.x + rowDistance * rayDirX0;
        float floorY = p->pos.y + rowDistance * rayDirY0;
        float shadef = distance_shade(rowDistance);

        for (int x = 0; x < w; x++) {
            int cellX = (int)floorf(floorX);
            int cellY = (int)floorf(floorY);
            int tx = (int)(fw * (floorX - (float)cellX)) & (fw - 1);
            int ty = (int)(fh * (floorY - (float)cellY)) & (fh - 1);
            if (tx < 0) tx += fw;
            if (ty < 0) ty += fh;
            sfColor fc = img_get(fimg, (unsigned)tx, (unsigned)ty);
            sfUint8 fr = fc.r, fgc = fc.g, fb = fc.b;
            shade(&fr, &fgc, &fb, shadef);
            put_pixel(gfx, x, y, fr, fgc, fb);
            floorX += floorStepX;
            floorY += floorStepY;
        }
    }

    /* ceiling: rows above horizon */
    for (int y = 0; y < horizon_y; y++) {
        int pp = horizon_y - y;
        float rowDistance = posZ / (float)pp;
        float stepX = rowDistance * (rayDirX1 - rayDirX0) / (float)w;
        float stepY = rowDistance * (rayDirY1 - rayDirY0) / (float)w;
        float fx = p->pos.x + rowDistance * rayDirX0;
        float fy = p->pos.y + rowDistance * rayDirY0;
        float shadef = distance_shade(rowDistance) * 0.7f;

        for (int x = 0; x < w; x++) {
            int cellX = (int)floorf(fx);
            int cellY = (int)floorf(fy);
            int tx = (int)(cw * (fx - (float)cellX)) & (cw - 1);
            int ty = (int)(ch * (fy - (float)cellY)) & (ch - 1);
            if (tx < 0) tx += cw;
            if (ty < 0) ty += ch;
            sfColor cc = img_get(cimg, (unsigned)tx, (unsigned)ty);
            sfUint8 cr = cc.r, cg = cc.g, cb = cc.b;
            shade(&cr, &cg, &cb, shadef);
            put_pixel(gfx, x, y, cr, cg, cb);
            fx += stepX;
            fy += stepY;
        }
    }
}

static void draw_wall_column(game_t *g, int x, int tile,
                             float perpDist, int side,
                             float wallX, bool door_shifted, float door_open,
                             float wall_height)
{
    gfx_t *gfx = &g->gfx;
    int h = gfx->height;
    int horizon_y = view_horizon_y(g);
    float lineHeight = (float)h / perpDist;
    if (lineHeight < 1.0f) lineHeight = 1.0f;

    /* eye at z=0.5; wall from z=0 to z=wall_height.
       Screen y of a world z is: horizon_y - (z - 0.5) * lineHeight. */
    int draw_start = (int)((float)horizon_y - (wall_height - 0.5f) * lineHeight);
    int draw_end   = (int)((float)horizon_y + 0.5f * lineHeight);
    int unclipped_start = draw_start;
    if (draw_start < 0) draw_start = 0;
    if (draw_end >= h)  draw_end = h - 1;

    const sfImage *img = wall_image_for(&g->tex, tile);
    if (!img) return;
    sfVector2u sz = sfImage_getSize(img);
    int tw = (int)sz.x, th = (int)sz.y;
    if (tw <= 0 || th <= 0) return;

    int texX = (int)(wallX * (float)tw);
    if (side == 0 && g->player.dir.x > 0) texX = tw - texX - 1;
    if (side == 1 && g->player.dir.y < 0) texX = tw - texX - 1;
    if (texX < 0) texX = 0;
    if (texX >= tw) texX = tw - 1;

    /* One texture covers `wall_height` world units tiled vertically, so tall
       walls show multiple texture repeats rather than stretching the art. */
    float pixels_per_unit = lineHeight;
    float tex_per_pixel   = (float)th / pixels_per_unit;
    /* texY at the clipped draw_start, measured in texels from the top of the
       wall (z = wall_height). */
    float texPos = (float)(draw_start - unclipped_start) * tex_per_pixel;

    float shadef = distance_shade(perpDist);
    if (side == 1) shadef *= 0.78f;

    /* door: slides up as it opens. We simply start rendering lower. */
    int door_top = draw_start;
    if (door_shifted) {
        int off = (int)((float)lineHeight * door_open);
        door_top = draw_start + off;
        if (door_top > draw_end) door_top = draw_end;
        /* advance texture to match the shift */
        texPos += (float)off * tex_per_pixel;
    }

    int render_start = door_shifted ? door_top : draw_start;
    for (int y = render_start; y <= draw_end; y++) {
        int texY = (int)texPos;
        /* tile via modulo of power-of-two texture height (th is always 64) */
        texY &= (th - 1);
        if (texY < 0) texY += th;
        texPos += tex_per_pixel;
        sfColor c = img_get(img, (unsigned)texX, (unsigned)texY);
        sfUint8 r = c.r, gc = c.g, b = c.b;
        shade(&r, &gc, &b, shadef);
        put_pixel(gfx, x, y, r, gc, b);
    }
    gfx->z_buffer[x] = perpDist;
}

void raycast_frame(game_t *g)
{
    const player_t *p = &g->player;
    gfx_t *gfx = &g->gfx;
    int w = gfx->width;

    /* floor & ceiling first */
    draw_floor_ceiling(g);

    for (int x = 0; x < w; x++) {
        float cameraX = 2.0f * (float)x / (float)w - 1.0f;
        float rayDirX = p->dir.x + p->plane.x * cameraX;
        float rayDirY = p->dir.y + p->plane.y * cameraX;

        int mapX = (int)p->pos.x;
        int mapY = (int)p->pos.y;

        float deltaDistX = (rayDirX == 0.0f) ? 1e30f : fabsf(1.0f / rayDirX);
        float deltaDistY = (rayDirY == 0.0f) ? 1e30f : fabsf(1.0f / rayDirY);

        int stepX, stepY;
        float sideDistX, sideDistY;
        if (rayDirX < 0) {
            stepX = -1; sideDistX = (p->pos.x - (float)mapX) * deltaDistX;
        } else {
            stepX =  1; sideDistX = ((float)mapX + 1.0f - p->pos.x) * deltaDistX;
        }
        if (rayDirY < 0) {
            stepY = -1; sideDistY = (p->pos.y - (float)mapY) * deltaDistY;
        } else {
            stepY =  1; sideDistY = ((float)mapY + 1.0f - p->pos.y) * deltaDistY;
        }

        int hit = 0;
        int side = 0;
        int tile = 0;
        float door_open = 0.0f;
        bool door_hit = false;
        for (int guard = 0; guard < 256 && !hit; guard++) {
            if (sideDistX < sideDistY) {
                sideDistX += deltaDistX;
                mapX += stepX;
                side = 0;
            } else {
                sideDistY += deltaDistY;
                mapY += stepY;
                side = 1;
            }
            float d_open = 0.0f;
            if (is_ray_blocker(g, mapX, mapY, &d_open)) {
                hit = 1;
                tile = tile_at(g, mapX, mapY);
                if (tile == TILE_DOOR) {
                    door_hit = true;
                    door_open = d_open;
                }
            }
        }
        if (!hit) {
            gfx->z_buffer[x] = 1e30f;
            continue;
        }
        float perpDist;
        if (side == 0) perpDist = (sideDistX - deltaDistX);
        else           perpDist = (sideDistY - deltaDistY);
        if (perpDist < 0.01f) perpDist = 0.01f;

        float wallX;
        if (side == 0) wallX = p->pos.y + perpDist * rayDirY;
        else           wallX = p->pos.x + perpDist * rayDirX;
        wallX -= floorf(wallX);

        draw_wall_column(g, x, tile, perpDist, side, wallX, door_hit, door_open,
                         tile_height(tile));
    }
}

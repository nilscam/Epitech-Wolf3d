#include "wolf3d.h"
#include <string.h>
#include <math.h>

void render_clear(gfx_t *gfx)
{
    memset(gfx->frame_pixels, 0, (size_t)gfx->width * (size_t)gfx->height * 4);
    for (int x = 0; x < gfx->width; x++)
        gfx->z_buffer[x] = 1e30f;
}

void render_present(gfx_t *gfx)
{
    sfVector2u size   = { (unsigned)gfx->width, (unsigned)gfx->height };
    sfVector2u offset = { 0, 0 };
    sfTexture_updateFromPixels(gfx->frame_texture, gfx->frame_pixels, size, offset);
    sfRenderWindow_drawSprite(gfx->window, gfx->frame_sprite, NULL);
}

void render_pixel(gfx_t *gfx, int x, int y, sfUint8 r, sfUint8 gc, sfUint8 b)
{
    if ((unsigned)x >= (unsigned)gfx->width || (unsigned)y >= (unsigned)gfx->height)
        return;
    size_t i = ((size_t)y * (size_t)gfx->width + (size_t)x) * 4;
    gfx->frame_pixels[i+0] = r;
    gfx->frame_pixels[i+1] = gc;
    gfx->frame_pixels[i+2] = b;
    gfx->frame_pixels[i+3] = 255;
}

void render_vline(gfx_t *gfx, int x, int y0, int y1, sfUint8 r, sfUint8 gc, sfUint8 b)
{
    if (y0 > y1) { int t = y0; y0 = y1; y1 = t; }
    for (int y = y0; y <= y1; y++)
        render_pixel(gfx, x, y, r, gc, b);
}

/* Darken pixels outside a radial cone in front of the player.
   When player->flashlight is true, a brighter cone; else ambient darkness. */
void render_flashlight(game_t *g)
{
    gfx_t *gfx = &g->gfx;
    int w = gfx->width, h = gfx->height;
    float cx = (float)w * 0.5f;
    float cy = (float)h * 0.5f;
    float max_r = sqrtf(cx*cx + cy*cy);

    float ambient = g->player.flashlight ? 0.45f : 0.20f;
    float inner   = g->player.flashlight ? 1.00f : 0.55f;
    float cone_r  = g->player.flashlight ? 0.60f * max_r : 0.30f * max_r;

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            float dx = (float)x - cx;
            float dy = (float)y - cy;
            float r = sqrtf(dx*dx + dy*dy);
            float t = r / cone_r;
            if (t > 1.0f) t = 1.0f;
            float brightness = inner * (1.0f - t) + ambient * t;
            size_t i = ((size_t)y * (size_t)w + (size_t)x) * 4;
            gfx->frame_pixels[i+0] = (sfUint8)((float)gfx->frame_pixels[i+0] * brightness);
            gfx->frame_pixels[i+1] = (sfUint8)((float)gfx->frame_pixels[i+1] * brightness);
            gfx->frame_pixels[i+2] = (sfUint8)((float)gfx->frame_pixels[i+2] * brightness);
        }
    }
}

void render_hurt_flash(game_t *g)
{
    if (g->player.hurt_flash <= 0.0f) return;
    float f = g->player.hurt_flash;
    if (f > 1.0f) f = 1.0f;
    gfx_t *gfx = &g->gfx;
    int w = gfx->width, h = gfx->height;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t i = ((size_t)y * (size_t)w + (size_t)x) * 4;
            sfUint8 r = gfx->frame_pixels[i+0];
            sfUint8 g_ = gfx->frame_pixels[i+1];
            sfUint8 b = gfx->frame_pixels[i+2];
            int rr = (int)((float)r * (1.0f - f * 0.4f) + 200.0f * f);
            int gg = (int)((float)g_ * (1.0f - f * 0.7f));
            int bb = (int)((float)b * (1.0f - f * 0.7f));
            if (rr > 255) rr = 255;
            if (gg < 0) gg = 0;
            if (bb < 0) bb = 0;
            gfx->frame_pixels[i+0] = (sfUint8)rr;
            gfx->frame_pixels[i+1] = (sfUint8)gg;
            gfx->frame_pixels[i+2] = (sfUint8)bb;
        }
    }
}

#include "wolf3d.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* deterministic PRNG for reproducible textures */
static unsigned int prng_state = 1234567u;
static unsigned int prng(void)
{
    prng_state = prng_state * 1664525u + 1013904223u;
    return prng_state;
}
static void prng_seed(unsigned int s) { prng_state = s; }
static int prng_range(int lo, int hi) { return lo + (int)(prng() % (unsigned)(hi - lo + 1)); }

static sfImage *new_image(int w, int h, sfColor bg)
{
    sfImage *img = img_new_color((unsigned)w, (unsigned)h, bg);
    return img;
}

static sfColor rgba(int r, int g, int b, int a)
{
    if (r < 0) r = 0; if (r > 255) r = 255;
    if (g < 0) g = 0; if (g > 255) g = 255;
    if (b < 0) b = 0; if (b > 255) b = 255;
    if (a < 0) a = 0; if (a > 255) a = 255;
    sfColor c = { (sfUint8)r, (sfUint8)g, (sfUint8)b, (sfUint8)a };
    return c;
}

static sfColor rgb(int r, int g, int b) { return rgba(r, g, b, 255); }

static void set_pix(sfImage *img, int x, int y, sfColor c)
{
    sfVector2u s = sfImage_getSize(img);
    if ((unsigned)x < s.x && (unsigned)y < s.y)
        img_set(img, (unsigned)x, (unsigned)y, c);
}

static void fill_rect(sfImage *img, int x0, int y0, int w, int h, sfColor c)
{
    for (int y = y0; y < y0 + h; y++)
        for (int x = x0; x < x0 + w; x++)
            set_pix(img, x, y, c);
}

/* Textures: 64x64 walls */

static sfImage *tex_brick(void)
{
    prng_seed(42);
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgb(22, 20, 22));
    int brick_h = 16;
    int brick_w = 32;
    for (int by = 0; by < TEX_SIZE; by += brick_h) {
        int offset = ((by / brick_h) & 1) ? brick_w / 2 : 0;
        for (int bx = -brick_w; bx < TEX_SIZE + brick_w; bx += brick_w) {
            int x0 = bx + offset;
            int r = 130 + prng_range(-20, 25);
            int g = 50  + prng_range(-15, 15);
            int b = 50  + prng_range(-15, 15);
            for (int y = by + 1; y < by + brick_h - 1; y++) {
                for (int x = x0 + 1; x < x0 + brick_w - 1; x++) {
                    int jitter = prng_range(-12, 12);
                    set_pix(img, x, y, rgb(r + jitter, g + jitter, b + jitter));
                }
            }
        }
    }
    return img;
}

static sfImage *tex_stone(void)
{
    prng_seed(7);
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgb(80, 80, 90));
    for (int y = 0; y < TEX_SIZE; y++) {
        for (int x = 0; x < TEX_SIZE; x++) {
            int v = 90 + prng_range(-30, 30);
            int d = (x % 16 == 0 || y % 16 == 0) ? -30 : 0;
            set_pix(img, x, y, rgb(v + d, v + d, v + d + 8));
        }
    }
    return img;
}

static sfImage *tex_wood(void)
{
    prng_seed(13);
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgb(90, 55, 28));
    for (int x = 0; x < TEX_SIZE; x++) {
        int base_r = 100 + prng_range(-15, 15);
        int base_g = 60  + prng_range(-10, 10);
        int base_b = 30  + prng_range(-5, 5);
        for (int y = 0; y < TEX_SIZE; y++) {
            int grain = (int)(sinf((float)(x + y * 3) * 0.35f) * 10.0f);
            int r = base_r + grain + prng_range(-8, 8);
            int g = base_g + grain + prng_range(-6, 6);
            int b = base_b + grain / 2 + prng_range(-4, 4);
            set_pix(img, x, y, rgb(r, g, b));
        }
    }
    /* horizontal plank separations */
    for (int y = 0; y < TEX_SIZE; y += 16)
        for (int x = 0; x < TEX_SIZE; x++)
            set_pix(img, x, y, rgb(40, 22, 10));
    return img;
}

static sfImage *tex_metal(void)
{
    prng_seed(99);
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgb(110, 110, 115));
    for (int y = 0; y < TEX_SIZE; y++) {
        for (int x = 0; x < TEX_SIZE; x++) {
            int v = 130 + prng_range(-20, 18);
            set_pix(img, x, y, rgb(v, v, v + 5));
        }
    }
    /* panel lines */
    for (int x = 0; x < TEX_SIZE; x++) {
        set_pix(img, x, 0,           rgb(50, 50, 55));
        set_pix(img, x, TEX_SIZE-1,  rgb(50, 50, 55));
        set_pix(img, x, TEX_SIZE/2,  rgb(60, 60, 65));
    }
    for (int y = 0; y < TEX_SIZE; y++) {
        set_pix(img, 0,           y, rgb(50, 50, 55));
        set_pix(img, TEX_SIZE-1,  y, rgb(50, 50, 55));
        set_pix(img, TEX_SIZE/2,  y, rgb(60, 60, 65));
    }
    /* rivets */
    int rivets[][2] = {{8,8},{56,8},{8,56},{56,56},{32,32}};
    for (int i = 0; i < 5; i++) {
        int cx = rivets[i][0], cy = rivets[i][1];
        for (int dy = -2; dy <= 2; dy++)
            for (int dx = -2; dx <= 2; dx++)
                if (dx*dx + dy*dy <= 4)
                    set_pix(img, cx + dx, cy + dy, rgb(70, 70, 75));
    }
    return img;
}

static sfImage *tex_floor(void)
{
    prng_seed(21);
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgb(45, 40, 35));
    for (int y = 0; y < TEX_SIZE; y++) {
        for (int x = 0; x < TEX_SIZE; x++) {
            int cell = ((x / 16) + (y / 16)) & 1;
            int base = cell ? 60 : 40;
            int n = base + prng_range(-8, 8);
            set_pix(img, x, y, rgb(n, n - 5, n - 12));
        }
    }
    return img;
}

static sfImage *tex_ceiling(void)
{
    prng_seed(31);
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgb(25, 25, 30));
    for (int y = 0; y < TEX_SIZE; y++) {
        for (int x = 0; x < TEX_SIZE; x++) {
            int v = 30 + prng_range(-8, 8);
            set_pix(img, x, y, rgb(v, v, v + 5));
        }
    }
    return img;
}

/* Sprites */

static sfImage *spr_grunt(void)
{
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgba(0, 0, 0, 0));
    /* head */
    for (int y = 8; y < 22; y++)
        for (int x = 22; x < 42; x++) {
            int dx = x - 32, dy = y - 15;
            if (dx*dx + dy*dy <= 80)
                img_set(img, (unsigned)x, (unsigned)y, rgb(210, 175, 140));
        }
    /* eyes */
    fill_rect(img, 25, 14, 2, 2, rgb(20, 20, 20));
    fill_rect(img, 37, 14, 2, 2, rgb(20, 20, 20));
    /* body */
    fill_rect(img, 20, 22, 24, 22, rgb(70, 70, 95));
    /* belt */
    fill_rect(img, 20, 40, 24, 3, rgb(40, 30, 20));
    /* legs */
    fill_rect(img, 22, 43, 8, 18, rgb(40, 40, 60));
    fill_rect(img, 34, 43, 8, 18, rgb(40, 40, 60));
    /* arms */
    fill_rect(img, 14, 24, 6, 18, rgb(65, 65, 90));
    fill_rect(img, 44, 24, 6, 18, rgb(65, 65, 90));
    /* gun */
    fill_rect(img, 46, 28, 8, 4, rgb(50, 50, 55));
    return img;
}

static sfImage *spr_grunt_side(void)
{
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgba(0, 0, 0, 0));
    /* head profile — nose pointing right */
    for (int y = 8; y < 22; y++)
        for (int x = 24; x < 44; x++) {
            int dx = x - 34, dy = y - 15;
            if (dx*dx + dy*dy <= 70)
                img_set(img, (unsigned)x, (unsigned)y, rgb(210, 175, 140));
        }
    /* nose */
    fill_rect(img, 42, 14, 3, 2, rgb(190, 150, 115));
    /* single eye */
    fill_rect(img, 37, 13, 2, 2, rgb(20, 20, 20));
    /* body (narrower from the side) */
    fill_rect(img, 24, 22, 18, 22, rgb(65, 65, 90));
    /* belt */
    fill_rect(img, 24, 40, 18, 3, rgb(40, 30, 20));
    /* forward leg + rear leg */
    fill_rect(img, 26, 43, 7, 18, rgb(40, 40, 60));
    fill_rect(img, 34, 43, 7, 18, rgb(35, 35, 55));
    /* gun-arm pointing forward */
    fill_rect(img, 42, 26, 12, 4, rgb(65, 65, 90));
    fill_rect(img, 52, 27, 5, 3, rgb(50, 50, 55));
    return img;
}

static sfImage *spr_grunt_back(void)
{
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgba(0, 0, 0, 0));
    /* head — no face features, just the back of it */
    for (int y = 8; y < 22; y++)
        for (int x = 22; x < 42; x++) {
            int dx = x - 32, dy = y - 15;
            if (dx*dx + dy*dy <= 80)
                img_set(img, (unsigned)x, (unsigned)y, rgb(175, 140, 110));
        }
    /* collar / neck hair */
    fill_rect(img, 25, 18, 14, 3, rgb(60, 45, 30));
    /* back body */
    fill_rect(img, 20, 22, 24, 22, rgb(55, 55, 80));
    /* belt from behind */
    fill_rect(img, 20, 40, 24, 3, rgb(30, 22, 15));
    /* legs */
    fill_rect(img, 22, 43, 8, 18, rgb(30, 30, 50));
    fill_rect(img, 34, 43, 8, 18, rgb(30, 30, 50));
    /* arms hanging at sides */
    fill_rect(img, 14, 24, 6, 18, rgb(50, 50, 75));
    fill_rect(img, 44, 24, 6, 18, rgb(50, 50, 75));
    return img;
}

static sfImage *spr_dog(void)
{
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgba(0, 0, 0, 0));
    fill_rect(img, 10, 34, 40, 14, rgb(90, 55, 30));          /* body */
    fill_rect(img, 42, 26, 14, 14, rgb(100, 60, 35));         /* head */
    fill_rect(img, 54, 28, 4, 4, rgb(200, 30, 30));           /* glowing eye */
    fill_rect(img, 13, 48, 6, 10, rgb(60, 35, 20));           /* leg */
    fill_rect(img, 23, 48, 6, 10, rgb(60, 35, 20));
    fill_rect(img, 33, 48, 6, 10, rgb(60, 35, 20));
    fill_rect(img, 43, 48, 6, 10, rgb(60, 35, 20));
    fill_rect(img, 4, 38, 10, 4, rgb(80, 50, 25));            /* tail */
    return img;
}

static sfImage *spr_dog_side(void)
{
    /* spr_dog is already a side view; make a mirrored/tinted variant so the
       side vs. side-toward-viewer reads differently. */
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgba(0, 0, 0, 0));
    fill_rect(img, 10, 34, 40, 14, rgb(80, 48, 26));
    fill_rect(img, 8,  26, 14, 14, rgb(90, 55, 30));          /* head (facing left) */
    fill_rect(img, 10, 28, 4, 4, rgb(200, 30, 30));            /* eye */
    fill_rect(img, 15, 48, 6, 10, rgb(55, 32, 18));
    fill_rect(img, 25, 48, 6, 10, rgb(55, 32, 18));
    fill_rect(img, 35, 48, 6, 10, rgb(55, 32, 18));
    fill_rect(img, 45, 48, 6, 10, rgb(55, 32, 18));
    fill_rect(img, 50, 38, 10, 4, rgb(75, 45, 22));
    return img;
}

static sfImage *spr_dog_back(void)
{
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgba(0, 0, 0, 0));
    /* viewed from behind: rump and tail, no head */
    fill_rect(img, 18, 30, 28, 18, rgb(85, 52, 28));
    fill_rect(img, 22, 30, 20, 6,  rgb(100, 62, 34));
    fill_rect(img, 30, 24, 4, 10,  rgb(70, 42, 22));            /* tail sticking up */
    fill_rect(img, 20, 48, 6, 10, rgb(55, 32, 18));
    fill_rect(img, 28, 48, 6, 10, rgb(55, 32, 18));
    fill_rect(img, 38, 48, 6, 10, rgb(55, 32, 18));
    return img;
}

static sfImage *spr_barrel(void)
{
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgba(0, 0, 0, 0));
    for (int y = 14; y < 58; y++) {
        for (int x = 18; x < 46; x++) {
            int dx = x - 32;
            int t = (y - 14) * 255 / 44;
            int r = 100 - (dx*dx) / 4 - t / 5;
            int g = 55  - (dx*dx) / 5 - t / 6;
            int b = 25;
            img_set(img, (unsigned)x, (unsigned)y, rgb(r, g, b));
        }
    }
    /* metal bands */
    fill_rect(img, 18, 22, 28, 2, rgb(130, 130, 135));
    fill_rect(img, 18, 48, 28, 2, rgb(130, 130, 135));
    /* top ellipse */
    fill_rect(img, 20, 12, 24, 4, rgb(70, 50, 25));
    return img;
}

static sfImage *spr_lamp(void)
{
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgba(0, 0, 0, 0));
    /* pole */
    fill_rect(img, 31, 30, 2, 32, rgb(50, 50, 55));
    /* glow circle */
    for (int y = 0; y < TEX_SIZE; y++) {
        for (int x = 0; x < TEX_SIZE; x++) {
            int dx = x - 32, dy = y - 22;
            int d2 = dx*dx + dy*dy;
            if (d2 < 220) {
                int t = 255 - d2;
                if (t < 0) t = 0;
                int r = 255, g = 230, b = 140 - t / 4;
                int a = 220 - d2 / 3;
                if (a < 0) a = 0;
                img_set(img, (unsigned)x, (unsigned)y, rgba(r, g, b, a));
            }
        }
    }
    return img;
}

static sfImage *spr_key(void)
{
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgba(0, 0, 0, 0));
    /* ring */
    for (int y = 0; y < TEX_SIZE; y++) {
        for (int x = 0; x < TEX_SIZE; x++) {
            int dx = x - 20, dy = y - 32;
            int d2 = dx*dx + dy*dy;
            if (d2 >= 30 && d2 <= 80)
                img_set(img, (unsigned)x, (unsigned)y, rgb(230, 190, 40));
        }
    }
    /* shaft */
    fill_rect(img, 26, 30, 22, 4, rgb(230, 190, 40));
    fill_rect(img, 42, 34, 4, 6,  rgb(230, 190, 40));
    fill_rect(img, 46, 34, 3, 3,  rgb(230, 190, 40));
    return img;
}

static sfImage *spr_medkit(void)
{
    sfImage *img = new_image(TEX_SIZE, TEX_SIZE, rgba(0, 0, 0, 0));
    fill_rect(img, 14, 22, 36, 28, rgb(245, 245, 245));
    /* red cross */
    fill_rect(img, 20, 32, 24, 8, rgb(220, 40, 40));
    fill_rect(img, 28, 24, 8, 24, rgb(220, 40, 40));
    /* border */
    for (int x = 14; x < 50; x++) {
        img_set(img, (unsigned)x, 22, rgb(20, 20, 20));
        img_set(img, (unsigned)x, 49, rgb(20, 20, 20));
    }
    for (int y = 22; y < 50; y++) {
        img_set(img, 14, (unsigned)y, rgb(20, 20, 20));
        img_set(img, 49, (unsigned)y, rgb(20, 20, 20));
    }
    return img;
}

static sfImage *weapon_pistol(int frame)
{
    sfImage *img = new_image(TEX_SIZE * 2, TEX_SIZE * 2, rgba(0, 0, 0, 0));
    int cx = TEX_SIZE;        /* center x (inside a 128x128 canvas) */
    int base_y = TEX_SIZE + 20;
    /* hand */
    fill_rect(img, cx - 16, base_y + 20, 32, 36, rgb(220, 180, 140));
    /* slide */
    fill_rect(img, cx - 8,  base_y + 2, 16, 22, rgb(60, 60, 65));
    /* barrel */
    fill_rect(img, cx - 4,  base_y - 8, 8, 12, rgb(30, 30, 35));
    /* muzzle flash */
    if (frame == 1) {
        for (int y = 0; y < 24; y++) {
            for (int x = 0; x < 24; x++) {
                int dx = x - 12, dy = y - 12;
                int d2 = dx*dx + dy*dy;
                if (d2 < 120) {
                    int r = 255, g = 220 - d2, b = 80 - d2;
                    int px = cx + dx;
                    int py = base_y - 14 + dy;
                    if (px >= 0 && px < TEX_SIZE * 2 && py >= 0 && py < TEX_SIZE * 2)
                        img_set(img, (unsigned)px, (unsigned)py, rgba(r, g, b, 230));
                }
            }
        }
    }
    return img;
}

int textures_load(textures_t *t)
{
    t->wall_images[0] = tex_brick();
    t->wall_images[1] = tex_stone();
    t->wall_images[2] = tex_wood();
    t->wall_images[3] = tex_metal();
    for (int i = 0; i < NUM_WALL_TEX; i++) {
        if (!t->wall_images[i]) return die("wall image alloc failed");
        t->wall_textures[i] = sfTexture_createFromImage(t->wall_images[i], NULL);
        if (!t->wall_textures[i]) return die("wall texture create failed");
    }
    t->sprite_images[SPR_ENEMY_GRUNT]      = spr_grunt();
    t->sprite_images[SPR_ENEMY_GRUNT_SIDE] = spr_grunt_side();
    t->sprite_images[SPR_ENEMY_GRUNT_BACK] = spr_grunt_back();
    t->sprite_images[SPR_ENEMY_DOG]        = spr_dog();
    t->sprite_images[SPR_ENEMY_DOG_SIDE]   = spr_dog_side();
    t->sprite_images[SPR_ENEMY_DOG_BACK]   = spr_dog_back();
    t->sprite_images[SPR_BARREL]           = spr_barrel();
    t->sprite_images[SPR_LAMP]             = spr_lamp();
    t->sprite_images[SPR_KEY]              = spr_key();
    t->sprite_images[SPR_MEDKIT]           = spr_medkit();
    for (int i = 0; i < NUM_SPRITE_TEX; i++) {
        if (!t->sprite_images[i]) return die("sprite image alloc failed");
        t->sprite_textures[i] = sfTexture_createFromImage(t->sprite_images[i], NULL);
    }
    t->weapon_textures[0] = sfTexture_createFromImage(weapon_pistol(0), NULL);
    t->weapon_textures[1] = sfTexture_createFromImage(weapon_pistol(1), NULL);
    t->weapon_textures[2] = NULL;
    t->weapon_textures[3] = NULL;
    t->floor_image   = tex_floor();
    t->ceiling_image = tex_ceiling();
    t->floor_texture   = sfTexture_createFromImage(t->floor_image, NULL);
    t->ceiling_texture = sfTexture_createFromImage(t->ceiling_image, NULL);
    return 0;
}

void textures_destroy(textures_t *t)
{
    for (int i = 0; i < NUM_WALL_TEX; i++) {
        if (t->wall_textures[i]) sfTexture_destroy(t->wall_textures[i]);
        if (t->wall_images[i])   sfImage_destroy(t->wall_images[i]);
        t->wall_textures[i] = NULL;
        t->wall_images[i] = NULL;
    }
    for (int i = 0; i < NUM_SPRITE_TEX; i++) {
        if (t->sprite_textures[i]) sfTexture_destroy(t->sprite_textures[i]);
        if (t->sprite_images[i])   sfImage_destroy(t->sprite_images[i]);
        t->sprite_textures[i] = NULL;
        t->sprite_images[i] = NULL;
    }
    for (int i = 0; i < 4; i++) {
        if (t->weapon_textures[i]) sfTexture_destroy(t->weapon_textures[i]);
        t->weapon_textures[i] = NULL;
    }
    if (t->floor_texture)   sfTexture_destroy(t->floor_texture);
    if (t->ceiling_texture) sfTexture_destroy(t->ceiling_texture);
    if (t->floor_image)     sfImage_destroy(t->floor_image);
    if (t->ceiling_image)   sfImage_destroy(t->ceiling_image);
    t->floor_texture = t->ceiling_texture = NULL;
    t->floor_image = t->ceiling_image = NULL;
}

sfUint8 texture_sample_r(const sfImage *img, int x, int y)
{
    sfVector2u s = sfImage_getSize(img);
    if ((unsigned)x >= s.x || (unsigned)y >= s.y) return 0;
    sfColor c = img_get(img, (unsigned)x, (unsigned)y);
    return c.r;
}

void texture_sample(const sfImage *img, int x, int y,
                    sfUint8 *r, sfUint8 *gc, sfUint8 *b)
{
    sfVector2u s = sfImage_getSize(img);
    if ((unsigned)x >= s.x || (unsigned)y >= s.y) {
        *r = *gc = *b = 0;
        return;
    }
    sfColor c = img_get(img, (unsigned)x, (unsigned)y);
    *r = c.r; *gc = c.g; *b = c.b;
}

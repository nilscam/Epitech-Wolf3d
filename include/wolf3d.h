#ifndef WOLF3D_H
#define WOLF3D_H

#include <CSFML/Graphics.h>
#include <CSFML/Window.h>
#include <CSFML/System.h>
#include <CSFML/Audio.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* CSFML 3 dropped the sfUint8 / sfBool / sfTrue / sfFalse aliases.
   Keep thin compatibility shims so the rest of the code reads naturally. */
typedef uint8_t sfUint8;

/* Small (x, y)-taking wrappers around the CSFML 3 functions that now take
   sfVector2u structs — keeps call sites concise. */
static inline sfImage *img_new_color(unsigned w, unsigned h, sfColor c)
{
    sfVector2u s = { w, h };
    return sfImage_createFromColor(s, c);
}

static inline void img_set(sfImage *img, unsigned x, unsigned y, sfColor c)
{
    sfVector2u p = { x, y };
    sfImage_setPixel(img, p, c);
}

static inline sfColor img_get(const sfImage *img, unsigned x, unsigned y)
{
    sfVector2u p = { x, y };
    return sfImage_getPixel(img, p);
}

#define EXIT_OK     0
#define EXIT_FAIL   84

#define DEFAULT_WIDTH   1280
#define DEFAULT_HEIGHT  720
#define MAX_WIDTH       1920
#define MAX_HEIGHT      1080

#define MAX_MAP_SIZE    128
#define MAX_SPRITES     256
#define MAX_ENEMIES     64
#define MAX_DOORS       64
#define TEX_SIZE        64
#define NUM_WALL_TEX    4
#define NUM_SPRITE_TEX  10

#define FOV             1.0472f   /* ~60 degrees in radians */
#define MOVE_SPEED      3.0f
#define ROT_SPEED       2.5f

#define STATE_MENU      0
#define STATE_PLAYING   1
#define STATE_PAUSED    2
#define STATE_SETTINGS  3
#define STATE_GAMEOVER  4
#define STATE_WIN       5
#define STATE_QUIT      6

#define TILE_EMPTY            0
#define TILE_WALL_BRICK       1
#define TILE_WALL_STONE       2
#define TILE_WALL_WOOD        3
#define TILE_WALL_METAL       4
#define TILE_DOOR             5
#define TILE_EXIT             6
#define TILE_WALL_BRICK_TALL  7
#define TILE_WALL_STONE_TALL  8
#define TILE_WALL_COLUMN      9    /* extra-tall pillar, h=3 */

#define SPR_ENEMY_GRUNT       0  /* front view */
#define SPR_ENEMY_DOG         1
#define SPR_BARREL            2
#define SPR_LAMP              3
#define SPR_KEY               4
#define SPR_MEDKIT            5
#define SPR_ENEMY_GRUNT_SIDE  6
#define SPR_ENEMY_GRUNT_BACK  7
#define SPR_ENEMY_DOG_SIDE    8
#define SPR_ENEMY_DOG_BACK    9

typedef struct {
    float x;
    float y;
} vec2f_t;

typedef struct {
    vec2f_t pos;
    vec2f_t dir;
    vec2f_t plane;
    float   health;
    int     ammo;
    int     score;
    int     keys;
    bool    flashlight;
    float   bob_phase;
    float   weapon_cooldown;
    float   hurt_flash;
    float   pitch;           /* horizon shift in pixels; +up, -down */
    bool    is_moving;
} player_t;

typedef struct {
    int   grid[MAX_MAP_SIZE][MAX_MAP_SIZE];
    int   width;
    int   height;
    float start_x;
    float start_y;
    float start_angle;
    int   level_id;
} map_t;

typedef struct {
    vec2f_t pos;
    int     texture;
    bool    active;
    float   anim_timer;
    int     anim_frame;
} sprite_t;

typedef struct {
    vec2f_t pos;
    vec2f_t facing;        /* unit vector; direction the enemy last moved */
    float   health;
    float   speed;
    float   attack_cooldown;
    float   state_timer;
    int     type;          /* 0 grunt, 1 dog */
    int     state;         /* 0 idle, 1 chase, 2 attack, 3 dying, 4 dead */
    int     anim_frame;
    bool    active;
} enemy_t;

typedef struct {
    int   tile_x;
    int   tile_y;
    float openness;         /* 0.0 = closed, 1.0 = fully open */
    int   state;            /* 0 closed, 1 opening, 2 open, 3 closing */
    float timer;
    bool  locked;
    bool  active;
} door_t;

typedef struct {
    float volume_sfx;
    float volume_music;
    int   width;
    int   height;
    bool  fullscreen;
    bool  show_minimap;
    bool  mouse_look;
    float mouse_sensitivity;
} settings_t;

typedef struct {
    sfTexture *wall_textures[NUM_WALL_TEX];
    sfTexture *sprite_textures[NUM_SPRITE_TEX];
    sfTexture *weapon_textures[4];
    sfTexture *floor_texture;
    sfTexture *ceiling_texture;
    sfImage   *wall_images[NUM_WALL_TEX];
    sfImage   *sprite_images[NUM_SPRITE_TEX];
    sfImage   *floor_image;
    sfImage   *ceiling_image;
} textures_t;

typedef struct {
    sfSoundBuffer *shoot_buf;
    sfSoundBuffer *hurt_buf;
    sfSoundBuffer *pickup_buf;
    sfSoundBuffer *door_buf;
    sfSoundBuffer *menu_buf;
    sfSound       *shoot;
    sfSound       *hurt;
    sfSound       *pickup;
    sfSound       *door;
    sfSound       *menu;
    sfMusic       *music;
    sfSoundBuffer *music_buf;       /* used when no ogg is available */
    sfSound       *music_sound;
    bool           music_loaded;
} audio_t;

typedef struct {
    sfRenderWindow *window;
    sfFont         *font;
    sfImage        *frame_image;
    sfTexture      *frame_texture;
    sfSprite       *frame_sprite;
    sfUint8        *frame_pixels;
    float          *z_buffer;
    int             width;
    int             height;
} gfx_t;

typedef struct {
    gfx_t       gfx;
    textures_t  tex;
    audio_t     audio;
    player_t    player;
    map_t       map;
    enemy_t     enemies[MAX_ENEMIES];
    sprite_t    sprites[MAX_SPRITES];
    door_t      doors[MAX_DOORS];
    settings_t  settings;
    sfClock    *clock;
    float       dt;
    float       total_time;
    int         state;
    int         menu_index;
    int         settings_index;
    bool        keys[512];
    bool        keys_prev[512];
    bool        mouse_left;
    bool        mouse_left_prev;
    float       mouse_dx;
    int         num_enemies;
    int         num_sprites;
    int         num_doors;
} game_t;

/* error.c */
int die(const char *msg);
void die_and_cleanup(game_t *g, const char *msg);

/* game.c */
int game_init(game_t *g);
void game_destroy(game_t *g);
void game_run(game_t *g);
void game_reset(game_t *g);

/* map.c */
int map_load(map_t *m, const char *path, game_t *g);
bool map_is_wall(const map_t *m, int x, int y);
bool map_is_blocking(const game_t *g, float fx, float fy);

/* player.c */
void player_init(player_t *p, float x, float y, float angle);
void player_update(game_t *g, float dt);
void player_rotate(player_t *p, float angle);
void player_move(game_t *g, float forward, float strafe, float dt);

/* input.c */
void input_poll(game_t *g);
bool input_pressed(const game_t *g, sfKeyCode key);
bool input_just_pressed(const game_t *g, sfKeyCode key);

/* raycast.c */
void raycast_frame(game_t *g);
int  view_horizon_y(const game_t *g);

/* render.c */
void render_clear(gfx_t *gfx);
void render_present(gfx_t *gfx);
void render_pixel(gfx_t *gfx, int x, int y, sfUint8 r, sfUint8 gc, sfUint8 b);
void render_vline(gfx_t *gfx, int x, int y0, int y1, sfUint8 r, sfUint8 gc, sfUint8 b);
void render_flashlight(game_t *g);
void render_hurt_flash(game_t *g);

/* texture.c */
int textures_load(textures_t *t);
void textures_destroy(textures_t *t);
sfUint8 texture_sample_r(const sfImage *img, int x, int y);
void texture_sample(const sfImage *img, int x, int y, sfUint8 *r, sfUint8 *gc, sfUint8 *b);

/* sprite.c */
void sprites_sort(game_t *g);
void sprite_render_all(game_t *g);
void sprite_add(game_t *g, float x, float y, int type);

/* weapon.c */
void weapon_update(game_t *g, float dt);
void weapon_render(game_t *g);
void weapon_fire(game_t *g);

/* hud.c */
void hud_render(game_t *g);

/* menu.c */
void menu_update(game_t *g);
void menu_render(game_t *g);
void pause_update(game_t *g);
void pause_render(game_t *g);
void gameover_update(game_t *g);
void gameover_render(game_t *g);
void win_update(game_t *g);
void win_render(game_t *g);

/* settings.c */
void settings_init(settings_t *s);
void settings_update(game_t *g);
void settings_render(game_t *g);
void settings_apply(game_t *g);

/* save.c */
int save_write(const game_t *g, const char *path);
int save_read(game_t *g, const char *path);

/* sound.c */
int audio_load(audio_t *a, const settings_t *s);
void audio_destroy(audio_t *a);
void audio_play(sfSound *snd, float volume);
void audio_apply_volume(audio_t *a, const settings_t *s);
void audio_music_play(audio_t *a);
void audio_music_stop(audio_t *a);

/* minimap.c */
void minimap_render(game_t *g);

/* door.c */
void doors_update(game_t *g, float dt);
door_t *door_at(game_t *g, int tx, int ty);
void door_try_open(game_t *g);

/* enemy.c */
void enemies_update(game_t *g, float dt);
void enemy_add(game_t *g, float x, float y, int type);
void enemy_damage(game_t *g, int idx, float dmg);

#endif

#include "wolf3d.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

/*
 * Audio is procedural: we synthesise short PCM buffers at startup so the game
 * has SFX without shipping any .wav files. Real asset files at the documented
 * paths override the synthesised ones when present.
 */

#define SR      22050
#define TWOPI   6.2831853f

static int16_t clamp16(float v)
{
    if (v >  32767.0f) return  32767;
    if (v < -32768.0f) return -32768;
    return (int16_t)v;
}

static float frand(void)
{
    return ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
}

static sfSoundBuffer *buffer_from(const int16_t *samples, unsigned n)
{
    sfSoundChannel map[1] = { sfSoundChannelMono };
    return sfSoundBuffer_createFromSamples(samples, n, 1, SR, map, 1);
}

/* noise-burst gun shot */
static sfSoundBuffer *synth_shoot(void)
{
    unsigned n = SR / 6;
    int16_t *s = malloc((size_t)n * sizeof(int16_t));
    if (!s) return NULL;
    float low = 0.0f;
    for (unsigned i = 0; i < n; i++) {
        float t = (float)i / (float)n;
        float env = expf(-t * 9.0f);
        float noise = frand();
        low = low * 0.6f + noise * 0.4f;
        float body = low * 0.9f + noise * 0.25f;
        float click = (i < 300) ? expf(-(float)i / 120.0f) * frand() * 0.6f : 0.0f;
        s[i] = clamp16((body + click) * env * 18000.0f);
    }
    sfSoundBuffer *buf = buffer_from(s, n);
    free(s);
    return buf;
}

/* descending square-wave growl */
static sfSoundBuffer *synth_hurt(void)
{
    unsigned n = SR / 3;
    int16_t *s = malloc((size_t)n * sizeof(int16_t));
    if (!s) return NULL;
    float phase = 0.0f;
    for (unsigned i = 0; i < n; i++) {
        float t = (float)i / (float)n;
        float env = expf(-t * 3.0f);
        float freq = 320.0f - 180.0f * t;
        phase += freq / (float)SR;
        if (phase > 1.0f) phase -= 1.0f;
        float sq = (phase < 0.5f) ? 1.0f : -1.0f;
        float noise = frand() * 0.25f;
        s[i] = clamp16((sq + noise) * env * 12000.0f);
    }
    sfSoundBuffer *buf = buffer_from(s, n);
    free(s);
    return buf;
}

/* two-tone chime */
static sfSoundBuffer *synth_pickup(void)
{
    unsigned n = SR / 6;
    int16_t *s = malloc((size_t)n * sizeof(int16_t));
    if (!s) return NULL;
    for (unsigned i = 0; i < n; i++) {
        float t = (float)i / (float)n;
        float env = expf(-t * 5.0f);
        float p1 = TWOPI * 880.0f  * (float)i / (float)SR;
        float p2 = TWOPI * 1320.0f * (float)i / (float)SR;
        float v = sinf(p1) * 0.6f + sinf(p2) * 0.4f;
        s[i] = clamp16(v * env * 14000.0f);
    }
    sfSoundBuffer *buf = buffer_from(s, n);
    free(s);
    return buf;
}

/* creaking door */
static sfSoundBuffer *synth_door(void)
{
    unsigned n = SR / 2;
    int16_t *s = malloc((size_t)n * sizeof(int16_t));
    if (!s) return NULL;
    float low = 0.0f;
    for (unsigned i = 0; i < n; i++) {
        float t = (float)i / (float)n;
        float env = (t < 0.1f) ? t * 10.0f : expf(-(t - 0.1f) * 3.5f);
        float noise = frand();
        low = low * 0.92f + noise * 0.08f;
        float tone = sinf(TWOPI * (120.0f + 30.0f * sinf(t * 14.0f))
                          * (float)i / (float)SR);
        s[i] = clamp16((low * 0.7f + tone * 0.3f) * env * 10000.0f);
    }
    sfSoundBuffer *buf = buffer_from(s, n);
    free(s);
    return buf;
}

/* short menu blip */
static sfSoundBuffer *synth_menu(void)
{
    unsigned n = SR / 20;
    int16_t *s = malloc((size_t)n * sizeof(int16_t));
    if (!s) return NULL;
    for (unsigned i = 0; i < n; i++) {
        float t = (float)i / (float)n;
        float env = expf(-t * 18.0f);
        float v = sinf(TWOPI * 1200.0f * (float)i / (float)SR);
        s[i] = clamp16(v * env * 10000.0f);
    }
    sfSoundBuffer *buf = buffer_from(s, n);
    free(s);
    return buf;
}

/* seamless 4s dark drone, 55Hz fundamental with harmonics + slow tremolo */
static sfSoundBuffer *synth_music(void)
{
    unsigned n = SR * 4;
    int16_t *s = malloc((size_t)n * sizeof(int16_t));
    if (!s) return NULL;
    for (unsigned i = 0; i < n; i++) {
        float t = (float)i / (float)n;
        float a = sinf(TWOPI * 55.0f  * (float)i / (float)SR);
        float b = sinf(TWOPI * 110.0f * (float)i / (float)SR) * 0.5f;
        float c = sinf(TWOPI * 165.0f * (float)i / (float)SR) * 0.25f;
        float lfo = 0.7f + 0.3f * sinf(TWOPI * 2.0f * t);
        float noise = frand() * 0.05f;
        s[i] = clamp16((a + b + c + noise) * lfo * 4500.0f);
    }
    sfSoundBuffer *buf = buffer_from(s, n);
    free(s);
    return buf;
}

static sfSoundBuffer *try_load_buffer(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fclose(f);
    return sfSoundBuffer_createFromFile(path);
}

static sfSound *make_sound(sfSoundBuffer *buf)
{
    if (!buf) return NULL;
    return sfSound_create(buf);
}

int audio_load(audio_t *a, const settings_t *s)
{
    a->shoot_buf  = try_load_buffer("assets/sounds/shoot.wav");
    if (!a->shoot_buf)  a->shoot_buf  = synth_shoot();
    a->hurt_buf   = try_load_buffer("assets/sounds/hurt.wav");
    if (!a->hurt_buf)   a->hurt_buf   = synth_hurt();
    a->pickup_buf = try_load_buffer("assets/sounds/pickup.wav");
    if (!a->pickup_buf) a->pickup_buf = synth_pickup();
    a->door_buf   = try_load_buffer("assets/sounds/door.wav");
    if (!a->door_buf)   a->door_buf   = synth_door();
    a->menu_buf   = try_load_buffer("assets/sounds/menu.wav");
    if (!a->menu_buf)   a->menu_buf   = synth_menu();

    a->shoot  = make_sound(a->shoot_buf);
    a->hurt   = make_sound(a->hurt_buf);
    a->pickup = make_sound(a->pickup_buf);
    a->door   = make_sound(a->door_buf);
    a->menu   = make_sound(a->menu_buf);

    FILE *f = fopen("assets/music/theme.ogg", "rb");
    if (f) {
        fclose(f);
        a->music = sfMusic_createFromFile("assets/music/theme.ogg");
        if (a->music) {
            sfMusic_setLooping(a->music, true);
            a->music_loaded = true;
        }
    }
    if (!a->music_loaded) {
        a->music_buf = synth_music();
        if (a->music_buf) {
            a->music_sound = sfSound_create(a->music_buf);
            if (a->music_sound) {
                sfSound_setLooping(a->music_sound, true);
                a->music_loaded = true;
            }
        }
    }

    audio_apply_volume(a, s);
    return 0;
}

void audio_destroy(audio_t *a)
{
    if (a->music) { sfMusic_stop(a->music); sfMusic_destroy(a->music); a->music = NULL; }
    if (a->music_sound) { sfSound_stop(a->music_sound); sfSound_destroy(a->music_sound); a->music_sound = NULL; }
    if (a->music_buf)   { sfSoundBuffer_destroy(a->music_buf); a->music_buf = NULL; }
    if (a->shoot)  sfSound_destroy(a->shoot);
    if (a->hurt)   sfSound_destroy(a->hurt);
    if (a->pickup) sfSound_destroy(a->pickup);
    if (a->door)   sfSound_destroy(a->door);
    if (a->menu)   sfSound_destroy(a->menu);
    if (a->shoot_buf)  sfSoundBuffer_destroy(a->shoot_buf);
    if (a->hurt_buf)   sfSoundBuffer_destroy(a->hurt_buf);
    if (a->pickup_buf) sfSoundBuffer_destroy(a->pickup_buf);
    if (a->door_buf)   sfSoundBuffer_destroy(a->door_buf);
    if (a->menu_buf)   sfSoundBuffer_destroy(a->menu_buf);
    a->shoot = a->hurt = a->pickup = a->door = a->menu = NULL;
    a->shoot_buf = a->hurt_buf = a->pickup_buf = a->door_buf = a->menu_buf = NULL;
    a->music_loaded = false;
}

void audio_apply_volume(audio_t *a, const settings_t *s)
{
    float sfx = s->volume_sfx * 100.0f;
    if (a->shoot)  sfSound_setVolume(a->shoot,  sfx);
    if (a->hurt)   sfSound_setVolume(a->hurt,   sfx);
    if (a->pickup) sfSound_setVolume(a->pickup, sfx);
    if (a->door)   sfSound_setVolume(a->door,   sfx);
    if (a->menu)   sfSound_setVolume(a->menu,   sfx * 0.7f);
    float mus = s->volume_music * 100.0f;
    if (a->music)       sfMusic_setVolume(a->music, mus);
    if (a->music_sound) sfSound_setVolume(a->music_sound, mus);
}

void audio_play(sfSound *snd, float volume)
{
    if (!snd) return;
    sfSound_setVolume(snd, volume * 100.0f);
    sfSound_play(snd);
}

void audio_music_play(audio_t *a)
{
    if (a->music)            sfMusic_play(a->music);
    else if (a->music_sound) sfSound_play(a->music_sound);
}

void audio_music_stop(audio_t *a)
{
    if (a->music)            sfMusic_stop(a->music);
    if (a->music_sound)      sfSound_stop(a->music_sound);
}

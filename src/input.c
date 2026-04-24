#include "wolf3d.h"
#include <string.h>

static int sanitize_key(int k)
{
    if (k < 0) return -1;
    if (k >= 512) return -1;
    return k;
}

void input_poll(game_t *g)
{
    memcpy(g->keys_prev, g->keys, sizeof(g->keys));
    g->mouse_left_prev = g->mouse_left;
    g->mouse_dx = 0.0f;

    sfEvent e;
    while (sfRenderWindow_pollEvent(g->gfx.window, &e)) {
        switch (e.type) {
            case sfEvtClosed:
                g->state = STATE_QUIT;
                break;
            case sfEvtKeyPressed: {
                int k = sanitize_key(e.key.code);
                if (k >= 0) g->keys[k] = true;
                break;
            }
            case sfEvtKeyReleased: {
                int k = sanitize_key(e.key.code);
                if (k >= 0) g->keys[k] = false;
                break;
            }
            case sfEvtMouseButtonPressed:
                if (e.mouseButton.button == sfMouseLeft)
                    g->mouse_left = true;
                break;
            case sfEvtMouseButtonReleased:
                if (e.mouseButton.button == sfMouseLeft)
                    g->mouse_left = false;
                break;
            default: break;
        }
    }
    /* Relative mouse look: sample the current position once per frame and
       compute the delta from the window centre, then snap the cursor back.
       This is opt-in via settings: on macOS (trackpads especially), cursor
       warping is unreliable and a residual offset produces a fixed dx per
       frame, which spins the camera. Players with a real mouse can turn it
       on from the settings menu. */
    if (g->state == STATE_PLAYING && g->settings.mouse_look) {
        int cx = g->gfx.width / 2;
        int cy = g->gfx.height / 2;
        sfVector2i pos = sfMouse_getPositionRenderWindow(g->gfx.window);
        g->mouse_dx = (float)(pos.x - cx);
        sfVector2i center = { cx, cy };
        sfMouse_setPositionRenderWindow(center, g->gfx.window);
    }
}

bool input_pressed(const game_t *g, sfKeyCode key)
{
    int k = sanitize_key(key);
    return k >= 0 ? g->keys[k] : false;
}

bool input_just_pressed(const game_t *g, sfKeyCode key)
{
    int k = sanitize_key(key);
    if (k < 0) return false;
    return g->keys[k] && !g->keys_prev[k];
}

#ifndef WOLF3D_FONT_H
#define WOLF3D_FONT_H
#include "wolf3d.h"

int  font_char_width(char c, int scale);
int  font_string_width(const char *s, int scale);
void font_draw_char(sfRenderWindow *win, char c, int x, int y, int scale, sfColor col);
void font_draw_text(sfRenderWindow *win, const char *s, int x, int y, int scale, sfColor col);
void font_draw_text_centered(sfRenderWindow *win, const char *s, int cx, int y, int scale, sfColor col);

#endif

/* map overlay (SDL frontend only), see mapov.c */
#ifndef MAPOV_H
#define MAPOV_H
#include <SDL.h>
void mapov_init(SDL_Renderer *ren, const char *base);
void mapov_quit(void);
int  mapov_key(SDL_Scancode sc, int down);   /* 1 = key used by the overlay (not sent to the Amiga) */
int  mapov_visible(void);
void mapov_show(int on);
void mapov_tick(void);
void mapov_draw(SDL_Renderer *ren, int ww, int wh);
/* menus.c: Esc pause menu (Resume / Cheats / Exit to Windows), Insert cheats menu */
int  menus_key(SDL_Scancode sc, int down);   /* 1 = used */
void menus_mouse(int x, int y, int click);   /* window pixels (renderer output) */
int  menus_open(void);
int  menus_exit_wanted(void);
void menus_show_pause(void);
void menus_show_cheats(void);
void menus_draw(SDL_Renderer *ren, int ww, int wh);
#endif

/* In-game pause menu (Esc) shared by the Amiga ports when started from the Ruff 'n' Snooker launcher.
   The master copy lives in E:\Amiga\launcher\src; each game keeps an identical copy in its frontend folder.
   The launcher sets RNS_ASSETS (its assets folder) and RNS_FULLSCREEN=1. Without RNS_ASSETS the menu
   is off and Esc goes to the game as before. */
#ifndef PAUSEMENU_H
#define PAUSEMENU_H
#include <SDL.h>

enum { PM_RESUME, PM_MENU, PM_QUIT };
#define PM_EXIT_QUIT 42          /* exit code that tells the launcher to close too */

int pm_init(SDL_Renderer *ren);  /* 1 if the menu is available */
int pm_available(void);
/* runs the menu until a choice; draw_game draws the current game picture without presenting */
int pm_run(SDL_Window *win, void (*draw_game)(void));
/* act on a choice: PM_MENU / PM_QUIT end the process, PM_RESUME returns */
void pm_finish(int choice);
int pm_want_fullscreen(void);
/* debug: RNS_PM_AUTO=ms opens the menu once after that many ms (with RNS_PM_SHOT=file.bmp to capture it) */
int pm_auto_due(void);
#endif

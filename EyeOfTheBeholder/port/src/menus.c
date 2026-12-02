/* Menus over the game (SDL frontend): Esc = pause menu (Resume / Cheats / Exit to Windows),
   Insert = cheats menu. While either is open the game is paused (fe_sdl.c runs a modal loop)
   and they take every key; the mouse works too (hover + left click). Drawn with the map
   overlay's font (mapov.c). */
#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "mapov.h"
#include "cheats.h"

void ui_col(int r, int g, int b, int a);                        /* mapov.c drawing helpers */
void ui_frect(float x, float y, float w, float h);
void ui_orect(float x, float y, float w, float h, float t);
float ui_text(float x, float y, float px, const char *s, int r, int g, int b);
void ui_begin(SDL_Renderer *ren);

enum { M_NONE, M_PAUSE, M_CHEATS };
static int open_menu, sel_pause, sel_cheat, want_exit;
static char msg[160];
typedef struct { float x, y, w, h; } Box;
static Box rows[16]; static int nrows;              /* item rows as last drawn, for the mouse */

/* started from the Eye of the Beholder launcher (EOB_LAUNCHER set): Main Menu goes back to
   it (exit 0), Quit closes it too (exit 42) */
static const char *pause_alone[] = {"Resume", "Cheats", "Exit to Windows"};
static const char *pause_launched[] = {"Resume", "Cheats", "Main Menu", "Quit"};
static int launched(void) { return getenv("EOB_LAUNCHER") != NULL; }
#define NPAUSE (launched() ? 4 : 3)
#define pause_items (launched() ? pause_launched : pause_alone)

int menus_open(void) { return open_menu != M_NONE; }
int menus_exit_wanted(void) { return want_exit; }   /* 1 exit / back to the launcher, 2 quit the launcher too */
void menus_show_pause(void) { open_menu = M_PAUSE; sel_pause = 0; msg[0] = 0; }
void menus_show_cheats(void) { open_menu = M_CHEATS; msg[0] = 0; }

static void cheat_do(int n)
{
    if (!cheat_available()) { snprintf(msg, sizeof msg, "Load a game first - no party yet."); return; }
    if (cheat_is_toggle[n]) {
        cheat_on[n] = !cheat_on[n];
        snprintf(msg, sizeof msg, "%s: %s", cheat_name[n], cheat_on[n] ? "ON" : "off");
    } else {
        int k = cheat_apply(n);
        snprintf(msg, sizeof msg, k ? "%s - done." : "%s - nothing to change.", cheat_name[n]);
    }
}
static void pause_do(int i)
{
    if (i == 0) open_menu = M_NONE;
    else if (i == 1) menus_show_cheats();
    else want_exit = (i == 3) ? 2 : 1;
}

/* keys: returns 1 when used (always, while a menu is open) */
int menus_key(SDL_Scancode sc, int down)
{
    if (open_menu == M_NONE) {
        if (!down) return 0;
        if (sc == SDL_SCANCODE_ESCAPE) { menus_show_pause(); return 1; }
        if (sc == SDL_SCANCODE_INSERT) { menus_show_cheats(); return 1; }
        return 0;
    }
    if (!down) return 1;
    if (open_menu == M_PAUSE) {
        if (sc == SDL_SCANCODE_ESCAPE) open_menu = M_NONE;
        else if (sc == SDL_SCANCODE_UP) sel_pause = (sel_pause + NPAUSE - 1) % NPAUSE;
        else if (sc == SDL_SCANCODE_DOWN) sel_pause = (sel_pause + 1) % NPAUSE;
        else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_SPACE || sc == SDL_SCANCODE_KP_ENTER) pause_do(sel_pause);
        else if (sc == SDL_SCANCODE_INSERT) menus_show_cheats();
        return 1;
    }
    /* cheats */
    if (sc == SDL_SCANCODE_ESCAPE || sc == SDL_SCANCODE_INSERT) open_menu = M_NONE;
    else if (sc == SDL_SCANCODE_UP) sel_cheat = (sel_cheat + CHEAT_COUNT - 1) % CHEAT_COUNT;
    else if (sc == SDL_SCANCODE_DOWN) sel_cheat = (sel_cheat + 1) % CHEAT_COUNT;
    else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_SPACE || sc == SDL_SCANCODE_KP_ENTER) cheat_do(sel_cheat);
    else if (sc >= SDL_SCANCODE_1 && sc < SDL_SCANCODE_1 + (CHEAT_COUNT < 10 ? CHEAT_COUNT : 10)) { sel_cheat = sc - SDL_SCANCODE_1; cheat_do(sel_cheat); }
    else if (sc == SDL_SCANCODE_BACKSPACE) menus_show_pause();
    return 1;
}

/* mouse in window pixels: hover selects, left click activates */
void menus_mouse(int x, int y, int click)
{
    for (int i = 0; i < nrows; i++) {
        Box *b = &rows[i];
        if (x < b->x || x >= b->x + b->w || y < b->y || y >= b->y + b->h) continue;
        if (open_menu == M_PAUSE) { sel_pause = i; if (click) pause_do(i); }
        else if (open_menu == M_CHEATS) {
            if (i == CHEAT_COUNT) { if (click) menus_show_pause(); }        /* "Back" row */
            else { sel_cheat = i; if (click) cheat_do(i); }
        }
        return;
    }
}

static void panel(float x, float y, float w, float h, int ww, int wh)
{
    ui_col(0, 0, 0, 150); ui_frect(0, 0, (float)ww, (float)wh);
    ui_col(22, 26, 33, 245); ui_frect(x, y, w, h);
    ui_col(70, 80, 95, 255); ui_orect(x, y, w, h, 2);
}

void menus_draw(SDL_Renderer *ren, int ww, int wh)
{
    if (open_menu == M_NONE) return;
    ui_begin(ren);
    float ui = wh / 1080.0f; if (ui < 0.6f) ui = 0.6f;
    nrows = 0;
    if (open_menu == M_PAUSE) {
        float w = 620 * ui, h = (130 + NPAUSE * 70 + 60) * ui, x = (ww - w) / 2, y = (wh - h) / 2;
        panel(x, y, w, h, ww, wh);
        ui_text(x + 40 * ui, y + 30 * ui, 38 * ui, "Paused", 240, 242, 245);
        float py = y + 110 * ui;
        for (int i = 0; i < NPAUSE; i++) {
            Box b = {x + 24 * ui, py - 6 * ui, w - 48 * ui, 60 * ui};
            rows[nrows++] = b;
            if (i == sel_pause) { ui_col(47, 111, 176, 255); ui_frect(b.x, b.y, b.w, b.h); }
            ui_text(x + 50 * ui, py, 32 * ui, pause_items[i], 235, 238, 242);
            py += 70 * ui;
        }
        ui_text(x + 40 * ui, y + h - 46 * ui, 19 * ui, launched() ? "Esc resume   Leaving doesn't save - use the game's Camp menu first"
                                                           : "Esc resume   Exit to Windows doesn't save - use the game's Camp menu first", 130, 140, 155);
        return;
    }
    float w = 920 * ui, h = (110 + (CHEAT_COUNT + 1) * 52 + 140) * ui, x = (ww - w) / 2, y = (wh - h) / 2;
    panel(x, y, w, h, ww, wh);
    float px = x + 40 * ui, py = y + 30 * ui;
    ui_text(px, py, 36 * ui, "Cheats", 240, 242, 245); py += 64 * ui;
    for (int i = 0; i <= CHEAT_COUNT; i++) {
        Box b = {x + 20 * ui, py - 4 * ui, w - 40 * ui, 46 * ui};
        rows[nrows++] = b;
        if (i == CHEAT_COUNT) { ui_text(px, py, 26 * ui, "<  Back", 170, 180, 195); py += 52 * ui; break; }
        if (i == sel_cheat) { ui_col(47, 111, 176, 255); ui_frect(b.x, b.y, b.w, b.h); }
        char s[120]; int on = cheat_is_toggle[i] && cheat_on[i];
        if (cheat_is_toggle[i]) snprintf(s, sizeof s, "%d   %s   [%s]", i + 1, cheat_name[i], on ? "ON" : "off");
        else snprintf(s, sizeof s, "%d   %s", i + 1, cheat_name[i]);
        ui_text(px, py, 28 * ui, s, on ? 140 : 230, 235, on ? 140 : 240);
        py += 52 * ui;
    }
    py += 10 * ui;
    char nm[12]; int hp, mx, fd; char line[200] = ""; int any = 0;
    for (int i = 0; i < 6; i++) if (cheat_member(i, nm, &hp, &mx, &fd)) {
        char t[60]; snprintf(t, sizeof t, "%s%s %d/%d", any ? "   " : "", nm, hp, mx); strncat(line, t, sizeof line - strlen(line) - 1); any = 1;
    }
    ui_text(px, py, 22 * ui, any ? line : "No party loaded yet.", 160, 170, 185); py += 38 * ui;
    if (msg[0]) ui_text(px, py, 24 * ui, msg, 255, 214, 120);
    char hint[160];
    snprintf(hint, sizeof hint, "Click, or Up/Down + Enter, or %s   Insert / Esc close   Changes stay in your save if you save after.",
             CHEAT_COUNT > 9 ? "1-9, 0" : CHEAT_COUNT == 9 ? "1-9" : "1-8");
    ui_text(px, y + h - 44 * ui, 19 * ui, hint, 130, 140, 155);
}

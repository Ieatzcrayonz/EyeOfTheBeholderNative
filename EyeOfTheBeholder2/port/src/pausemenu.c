/* In-game pause menu: RESUME / MAIN MENU / QUIT over the dimmed game picture. See pausemenu.h. */
#include "pausemenu.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* layout at a 1080-line screen, mirrored in launcher/tools/gen_assets.py */
#define REF_H 1080.0f
#define ITEM_STEP 86
#define PAD_TOP 26
#define PAD_BOT 22
#define HINT_H 40
#define TITLE_H 100
#define NITEMS 3

typedef struct { SDL_Texture *t; int w, h; } Spr;
static SDL_Renderer *R;
static Spr panel, title, hint, item[NITEMS][2];
static int ok;

static Spr load(const char *dir, const char *name)
{
    Spr s = {0};
    char p[1200];
    snprintf(p, sizeof p, "%s\\%s.raw", dir, name);
    FILE *f = fopen(p, "rb");
    if (!f) return s;
    unsigned hdr[2];
    if (fread(hdr, 4, 2, f) == 2 && hdr[0] && hdr[1] && hdr[0] < 8192 && hdr[1] < 8192) {
        size_t n = (size_t)hdr[0] * hdr[1] * 4;
        void *px = malloc(n);
        if (px && fread(px, 1, n, f) == n) {
            s.t = SDL_CreateTexture(R, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, hdr[0], hdr[1]);
            if (s.t) {
                SDL_UpdateTexture(s.t, NULL, px, hdr[0] * 4);
                SDL_SetTextureBlendMode(s.t, SDL_BLENDMODE_BLEND);
                SDL_SetTextureScaleMode(s.t, SDL_ScaleModeLinear);
                s.w = hdr[0]; s.h = hdr[1];
            }
        }
        free(px);
    }
    fclose(f);
    return s;
}

int pm_want_fullscreen(void)
{
    const char *v = getenv("RNS_FULLSCREEN");
    return v && atoi(v) != 0;
}

int pm_init(SDL_Renderer *ren)
{
    const char *dir = getenv("RNS_ASSETS");
    R = ren;
    if (!dir || !*dir) return ok = 0;
    panel = load(dir, "pm_panel"); title = load(dir, "pm_title"); hint = load(dir, "pm_hint");
    ok = panel.t && title.t && hint.t;
    for (int i = 0; i < NITEMS; i++) {
        char n[16];
        snprintf(n, sizeof n, "pm%d_n", i); item[i][0] = load(dir, n);
        snprintf(n, sizeof n, "pm%d_s", i); item[i][1] = load(dir, n);
        ok = ok && item[i][0].t && item[i][1].t;
    }
    return ok;
}

int pm_available(void) { return ok; }

int pm_auto_due(void)
{
    static int done;
    const char *v = getenv("RNS_PM_AUTO");
    if (!ok || done || !v || SDL_GetTicks() < (Uint32)atoi(v)) return 0;
    return done = 1;
}

void pm_finish(int choice)
{
    if (choice == PM_RESUME) return;
    SDL_Quit();
    exit(choice == PM_QUIT ? PM_EXIT_QUIT : 0);
}

int pm_run(SDL_Window *win, void (*draw_game)(void))
{
    int sel = 0, axis_held = 0;
    SDL_bool rel = SDL_GetRelativeMouseMode();
    SDL_SetRelativeMouseMode(SDL_FALSE);
    int cursor = SDL_ShowCursor(SDL_QUERY);
    SDL_ShowCursor(SDL_ENABLE);
    SDL_Rect hit[NITEMS] = {{0}};
    for (;;) {
        int go = -1, move = 0;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
            case SDL_QUIT: go = PM_MENU; break;
            case SDL_KEYDOWN:
                if (e.key.repeat) break;
                switch (e.key.keysym.scancode) {
                case SDL_SCANCODE_UP: move = -1; break;
                case SDL_SCANCODE_DOWN: move = 1; break;
                case SDL_SCANCODE_ESCAPE: go = PM_RESUME; break;
                case SDL_SCANCODE_RETURN:
                    if (e.key.keysym.mod & KMOD_ALT) {
                        int fs = SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN;
                        SDL_SetWindowFullscreen(win, fs ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
                        break;
                    }
                    /* fall through */
                case SDL_SCANCODE_KP_ENTER: case SDL_SCANCODE_SPACE: case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_Z:
                    go = sel; break;
                default: break;
                }
                break;
            case SDL_CONTROLLERBUTTONDOWN:
                switch (e.cbutton.button) {
                case SDL_CONTROLLER_BUTTON_DPAD_UP: move = -1; break;
                case SDL_CONTROLLER_BUTTON_DPAD_DOWN: move = 1; break;
                case SDL_CONTROLLER_BUTTON_A: go = sel; break;
                case SDL_CONTROLLER_BUTTON_B: case SDL_CONTROLLER_BUTTON_GUIDE: case SDL_CONTROLLER_BUTTON_START: go = PM_RESUME; break;
                }
                break;
            case SDL_CONTROLLERAXISMOTION:
                if (e.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) {
                    int d = e.caxis.value < -16000 ? -1 : e.caxis.value > 16000 ? 1 : 0;
                    if (d && !axis_held) move = d;
                    axis_held = d;
                }
                break;
            case SDL_MOUSEMOTION:
            case SDL_MOUSEBUTTONDOWN: {
                int x = e.type == SDL_MOUSEMOTION ? e.motion.x : e.button.x;
                int y = e.type == SDL_MOUSEMOTION ? e.motion.y : e.button.y;
                int lw, lh, ow, oh;
                SDL_GetWindowSize(win, &lw, &lh);
                SDL_GetRendererOutputSize(R, &ow, &oh);
                SDL_Point pt = { x * ow / (lw ? lw : 1), y * oh / (lh ? lh : 1) };
                for (int i = 0; i < NITEMS; i++)
                    if (SDL_PointInRect(&pt, &hit[i])) {
                        sel = i;
                        if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) go = i;
                    }
                break; }
            }
        }
        if (move) sel = (sel + move + NITEMS) % NITEMS;
        if (go >= 0) {
            SDL_ShowCursor(cursor);
            SDL_SetRelativeMouseMode(rel);
            SDL_FlushEvents(SDL_KEYUP, SDL_KEYUP);
            return go;
        }

        draw_game();
        int W, H;
        SDL_GetRendererOutputSize(R, &W, &H);
        SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(R, 0, 0, 0, 150);
        SDL_RenderFillRect(R, NULL);
        float sc = H / REF_H;
        if (panel.w * sc > W * 0.95f) sc = W * 0.95f / panel.w;
        SDL_Rect pr = { (int)(W - panel.w * sc) / 2, (int)(H - panel.h * sc) / 2, (int)(panel.w * sc), (int)(panel.h * sc) };
        SDL_RenderCopy(R, panel.t, NULL, &pr);
        float ty = pr.y + (PAD_TOP + TITLE_H / 2.0f) * sc;
        SDL_Rect tr = { (int)(W / 2 - title.w * sc / 2), (int)(ty - title.h * sc / 2), (int)(title.w * sc), (int)(title.h * sc) };
        SDL_RenderCopy(R, title.t, NULL, &tr);
        float t = SDL_GetTicks() / 1000.0f;
        for (int i = 0; i < NITEMS; i++) {
            float cy = pr.y + (PAD_TOP + TITLE_H + ITEM_STEP * (i + 0.5f)) * sc;
            Spr *sp = &item[i][i == sel];
            float z = sc * (i == sel ? 1.04f + 0.025f * sinf(t * 5) : 1.0f);
            hit[i] = (SDL_Rect){ pr.x, (int)(cy - ITEM_STEP * sc / 2), pr.w, (int)(ITEM_STEP * sc) };
            if (i == sel) {
                SDL_SetRenderDrawColor(R, 160, 80, 255, 70);
                SDL_Rect bar = { pr.x + (int)(14 * sc), (int)(cy - 36 * sc), pr.w - (int)(28 * sc), (int)(72 * sc) };
                SDL_RenderFillRect(R, &bar);
            }
            SDL_Rect ir = { (int)(W / 2 - sp->w * z / 2), (int)(cy - sp->h * z / 2), (int)(sp->w * z), (int)(sp->h * z) };
            SDL_RenderCopy(R, sp->t, NULL, &ir);
        }
        float hy = pr.y + (panel.h - PAD_BOT - HINT_H / 2.0f) * sc;
        SDL_Rect hr = { (int)(W / 2 - hint.w * sc / 2), (int)(hy - hint.h * sc / 2), (int)(hint.w * sc), (int)(hint.h * sc) };
        SDL_RenderCopy(R, hint.t, NULL, &hr);
        const char *shot = getenv("RNS_PM_SHOT");     /* debug: save the menu as BMP and quit */
        if (shot) {
            SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
            SDL_RenderReadPixels(R, NULL, SDL_PIXELFORMAT_ARGB8888, sf->pixels, sf->pitch);
            SDL_SaveBMP(sf, shot);
            return PM_QUIT;
        }
        SDL_RenderPresent(R);
        SDL_Delay(15);
    }
}

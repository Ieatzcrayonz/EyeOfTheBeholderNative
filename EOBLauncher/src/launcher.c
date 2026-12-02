/* Eye of the Beholder launcher: background picture, menu, starts the EOB1 and EOB2 native ports.
   Made from the Ruff 'n' Snooker launcher (E:\Amiga\launcher). The games get EOB_LAUNCHER=1:
   their Esc menu then offers Main Menu (exit 0, back here) and Quit (exit 42, this quits too). */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <SDL.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* layout, 1080-line reference; mirrored in tools/gen_assets.py */
#define REF_H 1080.0f
#define ITEM_STEP 86
#define PAD_TOP 26
#define PAD_BOT 22
#define HINT_H 40
#define MARGIN_BOT 34
#define NITEMS 3

static SDL_Renderer *ren;
static SDL_Window *win;
static char base_dir[MAX_PATH];
static char game_path[2][MAX_PATH];
static int fullscreen = 1;

typedef struct { SDL_Texture *t; int w, h; } Spr;

static Spr load(const char *name)
{
    Spr s = {0};
    char p[MAX_PATH];
    snprintf(p, sizeof p, "%sassets\\%s.raw", base_dir, name);
    FILE *f = fopen(p, "rb");
    if (!f) return s;
    unsigned hdr[2];
    if (fread(hdr, 4, 2, f) == 2 && hdr[0] && hdr[1] && hdr[0] < 8192 && hdr[1] < 8192) {
        size_t n = (size_t)hdr[0] * hdr[1] * 4;
        void *px = malloc(n);
        if (px && fread(px, 1, n, f) == n) {
            s.t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, hdr[0], hdr[1]);
            SDL_UpdateTexture(s.t, NULL, px, hdr[0] * 4);
            SDL_SetTextureBlendMode(s.t, SDL_BLENDMODE_BLEND);
            s.w = hdr[0]; s.h = hdr[1];
        }
        free(px);
    }
    fclose(f);
    return s;
}

static void ini_path(char *out) { snprintf(out, MAX_PATH, "%slauncher.ini", base_dir); }

static void load_ini(void)
{
    strcpy(game_path[0], "games\\EOB1\\eyeofthebeholder.exe");     /* the release bundle's layout; */
    strcpy(game_path[1], "games\\EOB2\\eyeofthebeholder2.exe");    /* launcher.ini can point elsewhere */
    char p[MAX_PATH], line[MAX_PATH + 32];
    ini_path(p);
    FILE *f = fopen(p, "r");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = 0;
        if (!strcmp(line, "eob1")) strncpy(game_path[0], eq + 1, MAX_PATH - 1);
        else if (!strcmp(line, "eob2")) strncpy(game_path[1], eq + 1, MAX_PATH - 1);
        else if (!strcmp(line, "fullscreen")) fullscreen = atoi(eq + 1) != 0;
    }
    fclose(f);
}

static void save_ini(void)
{
    char p[MAX_PATH];
    ini_path(p);
    FILE *f = fopen(p, "w");
    if (!f) return;
    fprintf(f, "eob1=%s\neob2=%s\nfullscreen=%d\n", game_path[0], game_path[1], fullscreen);
    fclose(f);
}

/* paths in launcher.ini may be relative to the launcher's folder (the bundle uses games\...) */
static const char *full_path(const char *p)
{
    static char buf[2][MAX_PATH];
    static int n;
    if ((p[0] && p[1] == ':') || p[0] == '\\' || p[0] == '/') return p;
    char *b = buf[n++ & 1];
    snprintf(b, MAX_PATH, "%s%s", base_dir, p);
    return b;
}

static int exists(const char *rel)
{
    DWORD a = GetFileAttributesA(full_path(rel));
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

/* returns 1 when the player chose QUIT in the game's pause menu (exit code 42) */
static int run_game(int i)
{
    char assets[MAX_PATH];
    snprintf(assets, sizeof assets, "%sassets", base_dir);
    (void)assets;
    SetEnvironmentVariableA("RNS_ASSETS", NULL);        /* not the shared pause menu: EOB keeps its own */
    SetEnvironmentVariableA("EOB_LAUNCHER", "1");       /* inherited: the Esc menu gets Main Menu / Quit */
    SetEnvironmentVariableA("RNS_FULLSCREEN", "1");
    char exe[MAX_PATH], dir[MAX_PATH], cmd[MAX_PATH + 4];
    strcpy(exe, full_path(game_path[i]));
    for (char *c = exe; *c; c++) if (*c == '/') *c = '\\';
    strcpy(dir, exe);
    char *slash = strrchr(dir, '\\');
    if (slash) *slash = 0;
    snprintf(cmd, sizeof cmd, "\"%s\"", exe);
    STARTUPINFOA si = { sizeof si };
    PROCESS_INFORMATION pi;
    if (!CreateProcessA(exe, cmd, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi)) return 0;
    SDL_HideWindow(win);
    while (WaitForSingleObject(pi.hProcess, 50) == WAIT_TIMEOUT) SDL_PumpEvents();
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    if (code == 42) return 1;
    SDL_ShowWindow(win);
    SDL_RaiseWindow(win);
    SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
    return 0;
}

/* 0 ready, 1 not in this release (empty path), 2 exe not found, 3 game files missing.
   The shareable bundle has no game data: the player copies in their own (README.txt).
   Each entry may list alternatives with '|': snooker makes Main.patched from the
   WHDLoad Main at its first start. */
static int game_state(int i)
{
    static const char *need[2][4] = { { "EyeOfTheBeholder.Slave", "kick34005.A500", "Data\\EOB1", NULL },
                                      { "EyeOfTheBeholder2.Slave", "kick40068.A1200", "Data\\EOBII", NULL } };
    if (!game_path[i][0]) return 1;
    if (!exists(game_path[i])) return 2;
    char dir[MAX_PATH], p[MAX_PATH + 32];
    strcpy(dir, full_path(game_path[i]));
    char *slash = strrchr(dir, '\\');
    if (slash) slash[1] = 0; else dir[0] = 0;
    for (int k = 0; need[i][k]; k++) {
        int found = 0;
        for (const char *alt = need[i][k]; *alt && !found; ) {
            size_t n = strcspn(alt, "|");
            snprintf(p, sizeof p, "%s%.*s", dir, (int)n, alt);
            found = exists(p);
            alt += n + (alt[n] == '|');
        }
        if (!found) return 3;
    }
    return 0;
}

static void set_fullscreen(void)
{
    SDL_SetWindowFullscreen(win, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    SDL_ShowCursor(SDL_ENABLE);
}

int main(int argc, char **argv)
{
    GetModuleFileNameA(NULL, base_dir, MAX_PATH);
    char *s = strrchr(base_dir, '\\');
    if (s) s[1] = 0;
    load_ini();
    save_ini();

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) < 0) return 1;
    win = SDL_CreateWindow("Eye of the Beholder", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                           1440, 966, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    set_fullscreen();

    Spr bg = load("background"), panel = load("panel"), hint = load("hint"), missing = load("missing"),
        nodata = load("nodata"), notinc = load("notinc");
    Spr item[NITEMS][3];
    for (int i = 0; i < NITEMS; i++) {
        char n[32];
        snprintf(n, sizeof n, "item%d_n", i); item[i][0] = load(n);
        snprintf(n, sizeof n, "item%d_s", i); item[i][1] = load(n);
        snprintf(n, sizeof n, "item%d_d", i); item[i][2] = load(n);
    }
    if (!bg.t || !panel.t) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Eye of the Beholder", "The assets folder is missing.", win);
        return 1;
    }

    int sel = 0, quit = 0, axis_held = 0;
    SDL_Rect hit[NITEMS];
    const char *shot = getenv("EOBL_SHOT");   /* debug: save one frame as BMP and exit */
    while (!quit) {
        int st[NITEMS] = { game_state(0), game_state(1), 0 };
        int ok[NITEMS] = { !st[0], !st[1], 1 };
        int go = -1, move = 0;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
            case SDL_QUIT: quit = 1; break;
            case SDL_KEYDOWN: {
                SDL_Keycode k = e.key.keysym.sym;
                if (k == SDLK_UP) move = -1;
                else if (k == SDLK_DOWN) move = 1;
                else if (k == SDLK_RETURN && (e.key.keysym.mod & KMOD_ALT)) { fullscreen = !fullscreen; set_fullscreen(); save_ini(); }
                else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE || k == SDLK_LCTRL || k == SDLK_z) go = sel;
                else if (k == SDLK_ESCAPE) quit = 1;
                else if (k == SDLK_F11) { fullscreen = !fullscreen; set_fullscreen(); save_ini(); }
                break; }
            case SDL_CONTROLLERDEVICEADDED: SDL_GameControllerOpen(e.cdevice.which); break;
            case SDL_CONTROLLERBUTTONDOWN:
                if (e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_UP) move = -1;
                else if (e.cbutton.button == SDL_CONTROLLER_BUTTON_DPAD_DOWN) move = 1;
                else if (e.cbutton.button == SDL_CONTROLLER_BUTTON_A || e.cbutton.button == SDL_CONTROLLER_BUTTON_START) go = sel;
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
                int lw, lh, x = e.type == SDL_MOUSEMOTION ? e.motion.x : e.button.x;
                int y = e.type == SDL_MOUSEMOTION ? e.motion.y : e.button.y;
                SDL_GetWindowSize(win, &lw, &lh);
                int ow, oh;
                SDL_GetRendererOutputSize(ren, &ow, &oh);
                x = x * ow / lw; y = y * oh / lh;
                for (int i = 0; i < NITEMS; i++) {
                    SDL_Point pt = { x, y };
                    if (SDL_PointInRect(&pt, &hit[i])) {
                        sel = i;
                        if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) go = i;
                    }
                }
                break; }
            }
        }
        if (move) sel = (sel + move + NITEMS) % NITEMS;
        if (go == NITEMS - 1) quit = 1;
        else if (go >= 0 && ok[go]) { if (run_game(go)) quit = 1; continue; }

        /* draw */
        int W, H;
        SDL_GetRendererOutputSize(ren, &W, &H);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);
        /* fill the whole screen with a dim stretched copy, then the picture at its own shape */
        SDL_SetTextureColorMod(bg.t, 70, 60, 90);
        SDL_RenderCopy(ren, bg.t, NULL, NULL);
        SDL_SetTextureColorMod(bg.t, 255, 255, 255);
        float k = fminf((float)W / bg.w, (float)H / bg.h);
        SDL_Rect r = { (int)(W - bg.w * k) / 2, (int)(H - bg.h * k) / 2, (int)(bg.w * k), (int)(bg.h * k) };
        SDL_RenderCopy(ren, bg.t, NULL, &r);

        float sc = H / REF_H;
        SDL_Rect pr = { (int)(W - panel.w * sc) / 2, (int)(H - (panel.h + MARGIN_BOT) * sc), (int)(panel.w * sc), (int)(panel.h * sc) };
        SDL_RenderCopy(ren, panel.t, NULL, &pr);
        float t = SDL_GetTicks() / 1000.0f;
        for (int i = 0; i < NITEMS; i++) {
            float cy = pr.y + (PAD_TOP + ITEM_STEP * (i + 0.5f)) * sc;
            Spr *sp = &item[i][!ok[i] ? 2 : i == sel ? 1 : 0];
            float z = sc * (i == sel ? 1.04f + 0.025f * sinf(t * 5) : 1.0f);
            SDL_Rect ir = { (int)(W / 2 - sp->w * z / 2), (int)(cy - sp->h * z / 2), (int)(sp->w * z), (int)(sp->h * z) };
            hit[i] = (SDL_Rect){ pr.x, (int)(cy - ITEM_STEP * sc / 2), pr.w, (int)(ITEM_STEP * sc) };
            if (i == sel) {   /* red bar behind the chosen line */
                SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(ren, 200, 40, 24, 90);
                SDL_Rect bar = { pr.x + (int)(14 * sc), (int)(cy - 36 * sc), pr.w - (int)(28 * sc), (int)(72 * sc) };
                SDL_RenderFillRect(ren, &bar);
            }
            SDL_RenderCopy(ren, sp->t, NULL, &ir);
        }
        Spr *h = st[sel] == 1 ? &notinc : st[sel] == 3 ? &nodata : st[sel] ? &missing : &hint;
        if (!h->t) h = &missing;
        float hy = pr.y + (panel.h - PAD_BOT - HINT_H / 2.0f) * sc;
        SDL_Rect hr = { (int)(W / 2 - h->w * sc / 2), (int)(hy - h->h * sc / 2), (int)(h->w * sc), (int)(h->h * sc) };
        SDL_RenderCopy(ren, h->t, NULL, &hr);

        if (shot) {
            SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
            SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, sf->pixels, sf->pitch);
            SDL_SaveBMP(sf, shot);
            break;
        }
        SDL_RenderPresent(ren);
    }
    SDL_Quit();
    return 0;
}

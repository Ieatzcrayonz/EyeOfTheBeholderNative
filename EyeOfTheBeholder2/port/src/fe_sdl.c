/* SDL2 frontend: window, joystick from keyboard or gamepad, sound, 50 Hz pacing.

   Joystick (port 2): arrow keys, fire = Left Ctrl / Space / Z (or gamepad: d-pad / left stick, A = fire).
   Other keys go to the Amiga keyboard (O options, M music, P pause, Q quit to menu, digits for codes).
   Host keys:
     F11 / Alt+Enter   fullscreen on/off
     Page Up           picture: PAL frame 4:3 / game area / slight stretch / fill
     Page Down         scaling: sharp / smooth / crisp (integer prescale + smooth)
     Home              50 / 60 fps (50 is correct)
     Esc / pad Guide   pause menu (resume, main menu, quit) when started from the launcher
     hold End          fast-forward
*/
#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "fe.h"
#include "amiga.h"
#include "pausemenu.h"
#include "mapov.h"

extern uint32_t fb_out[FB_W * FB_H];
static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex, *tex_lo, *tex_tgt;
static SDL_GameController *pad;
static int hz = 50;
static int stretch, smooth, fullscreen, fast, want_pause;
static Uint64 next_tick, tick_len;
static char base[1024];
static SDL_AudioDeviceID adev;
/* joystick state from each source, combined */
static uint8_t k_up, k_down, k_left, k_right, k_fire, k_fire2;
static uint8_t p_up, p_down, p_left, p_right, p_fire, p_fire2;

static int captured;
static double m_gain = 2.0;                        /* Amiga mouse counts per lores pixel: Intuition moves the pointer half a lores pixel per count (EOB_MOUSEGAIN) */
static void set_title(void)
{
    static const char *mode[] = {"PAL frame 4:3", "game area, correct shape", "game area, slight stretch", "game area, fill screen"};
    static const char *scl[] = {"sharp", "smooth", "crisp"};
    char t[256];
    snprintf(t, sizeof t, "Eye of the Beholder II  |  %s  |  %s, %s  |  Esc menu  Tab map  Ins cheats  F11 fullscreen  PgUp picture  PgDn scaling  End fast",
             captured ? "mouse captured (F12 releases)" : "click to capture the mouse", mode[stretch], scl[smooth]);
    SDL_SetWindowTitle(win, t);
}

/* display settings kept between runs in eyeofthebeholder2.cfg next to the exe */
static void cfg_path(char *p, size_t n) { snprintf(p, n, "%seyeofthebeholder2.cfg", base); }
static void save_cfg(void)
{
    char p[1100]; cfg_path(p, sizeof p);
    FILE *f = fopen(p, "w");
    if (!f) return;
    fprintf(f, "fullscreen=%d%cpicture=%d%csmooth=%d%c", fullscreen, 10, stretch, 10, smooth, 10);
    fclose(f);
}
static void load_cfg(void)
{
    char p[1100], line[128]; cfg_path(p, sizeof p);
    FILE *f = fopen(p, "r");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        int v;
        if (sscanf(line, "fullscreen=%d", &v) == 1) fullscreen = !!v;
        else if (sscanf(line, "picture=%d", &v) == 1) stretch = (v >= 0 && v <= 3) ? v : 0;
        else if (sscanf(line, "smooth=%d", &v) == 1) smooth = (v >= 0 && v <= 2) ? v : 1;
    }
    fclose(f);
}

static void open_pad(void)
{
    if (pad) return;
    for (int i = 0; i < SDL_NumJoysticks(); i++)
        if (SDL_IsGameController(i) && (pad = SDL_GameControllerOpen(i))) {
            fprintf(stderr, "gamepad: %s\n", SDL_GameControllerName(pad));
            return;
        }
}

void fe_init(void)
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        exit(1);
    }
    char *bp = SDL_GetBasePath();
    if (bp) { snprintf(base, sizeof base, "%s", bp); SDL_free(bp); }
    char logp[1100];
    snprintf(logp, sizeof logp, "%seyeofthebeholder_log.txt", base);
    freopen(logp, "w", stderr);
    setvbuf(stderr, NULL, _IONBF, 0);
    win = SDL_CreateWindow("Eye of the Beholder II", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                           1104, 858, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!ren) ren = SDL_CreateRenderer(win, -1, 0);
    mapov_init(ren, base);
    tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, FB_W, FB_H);
    tex_lo = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, FB_W / 2, FB_H);
    if (tex_lo) SDL_SetTextureScaleMode(tex_lo, SDL_ScaleModeNearest);
    if (!SDL_RenderTargetSupported(ren)) fprintf(stderr, "render targets not supported: crisp scaling falls back to smooth%c", 10);
    load_cfg();
    pm_init(ren);                                     /* pause menu when started from the launcher */
    if (pm_want_fullscreen()) fullscreen = 1;
    if (fullscreen) SDL_SetWindowFullscreen(win, SDL_WINDOW_FULLSCREEN_DESKTOP);
    SDL_AudioSpec want, got;
    SDL_zero(want);
    want.freq = 44100; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024;
    adev = SDL_OpenAudioDevice(NULL, 0, &want, &got, 0);
    if (adev) SDL_PauseAudioDevice(adev, 0);
    else fprintf(stderr, "no audio device: %s\n", SDL_GetError());
    open_pad();
    if (getenv("EOB_HZ")) hz = atoi(getenv("EOB_HZ")) == 60 ? 60 : 50;
    if (getenv("EOB_MOUSEGAIN")) m_gain = atof(getenv("EOB_MOUSEGAIN"));
    if (getenv("EOB_FAST")) fast = 1;                  /* debug: run unpaced (as holding End) */
    audio_speed = hz / 50.0;
    tick_len = SDL_GetPerformanceFrequency() / hz;
    next_tick = SDL_GetPerformanceCounter() + tick_len;
    set_title();
}

const char *fe_base_path(void) { return base; }

static uint8_t amiga_key(SDL_Scancode sc)
{
    static const struct { SDL_Scancode sc; uint8_t k; } map[] = {
        {SDL_SCANCODE_GRAVE, 0x00}, {SDL_SCANCODE_1, 0x01}, {SDL_SCANCODE_2, 0x02}, {SDL_SCANCODE_3, 0x03},
        {SDL_SCANCODE_4, 0x04}, {SDL_SCANCODE_5, 0x05}, {SDL_SCANCODE_6, 0x06}, {SDL_SCANCODE_7, 0x07},
        {SDL_SCANCODE_8, 0x08}, {SDL_SCANCODE_9, 0x09}, {SDL_SCANCODE_0, 0x0a}, {SDL_SCANCODE_MINUS, 0x0b},
        {SDL_SCANCODE_EQUALS, 0x0c}, {SDL_SCANCODE_BACKSLASH, 0x0d},
        {SDL_SCANCODE_Q, 0x10}, {SDL_SCANCODE_W, 0x11}, {SDL_SCANCODE_E, 0x12}, {SDL_SCANCODE_R, 0x13},
        {SDL_SCANCODE_T, 0x14}, {SDL_SCANCODE_Y, 0x15}, {SDL_SCANCODE_U, 0x16}, {SDL_SCANCODE_I, 0x17},
        {SDL_SCANCODE_O, 0x18}, {SDL_SCANCODE_P, 0x19}, {SDL_SCANCODE_LEFTBRACKET, 0x1a}, {SDL_SCANCODE_RIGHTBRACKET, 0x1b},
        {SDL_SCANCODE_A, 0x20}, {SDL_SCANCODE_S, 0x21}, {SDL_SCANCODE_D, 0x22}, {SDL_SCANCODE_F, 0x23},
        {SDL_SCANCODE_G, 0x24}, {SDL_SCANCODE_H, 0x25}, {SDL_SCANCODE_J, 0x26}, {SDL_SCANCODE_K, 0x27},
        {SDL_SCANCODE_L, 0x28}, {SDL_SCANCODE_SEMICOLON, 0x29}, {SDL_SCANCODE_APOSTROPHE, 0x2a},
        {SDL_SCANCODE_C, 0x33}, {SDL_SCANCODE_V, 0x34},
        {SDL_SCANCODE_B, 0x35}, {SDL_SCANCODE_N, 0x36}, {SDL_SCANCODE_M, 0x37}, {SDL_SCANCODE_COMMA, 0x38},
        {SDL_SCANCODE_PERIOD, 0x39}, {SDL_SCANCODE_SLASH, 0x3a},
        {SDL_SCANCODE_BACKSPACE, 0x41}, {SDL_SCANCODE_TAB, 0x42},
        {SDL_SCANCODE_KP_ENTER, 0x43}, {SDL_SCANCODE_RETURN, 0x44}, {SDL_SCANCODE_ESCAPE, 0x45},
        {SDL_SCANCODE_DELETE, 0x46},
        {SDL_SCANCODE_F1, 0x50}, {SDL_SCANCODE_F2, 0x51}, {SDL_SCANCODE_F3, 0x52}, {SDL_SCANCODE_F4, 0x53},
        {SDL_SCANCODE_F5, 0x54}, {SDL_SCANCODE_F6, 0x55}, {SDL_SCANCODE_F7, 0x56}, {SDL_SCANCODE_F8, 0x57},
        {SDL_SCANCODE_F9, 0x58}, {SDL_SCANCODE_F10, 0x59},
        {SDL_SCANCODE_LSHIFT, 0x60}, {SDL_SCANCODE_RSHIFT, 0x61}, {SDL_SCANCODE_CAPSLOCK, 0x62},
        {SDL_SCANCODE_LALT, 0x64}, {SDL_SCANCODE_RALT, 0x65},
        {SDL_SCANCODE_KP_0, 0x0f}, {SDL_SCANCODE_KP_1, 0x1d}, {SDL_SCANCODE_KP_2, 0x1e}, {SDL_SCANCODE_KP_3, 0x1f},
        {SDL_SCANCODE_KP_4, 0x2d}, {SDL_SCANCODE_KP_5, 0x2e}, {SDL_SCANCODE_KP_6, 0x2f}, {SDL_SCANCODE_KP_7, 0x3d},
        {SDL_SCANCODE_KP_8, 0x3e}, {SDL_SCANCODE_KP_9, 0x3f}, {SDL_SCANCODE_KP_PERIOD, 0x3c},
        {SDL_SCANCODE_KP_MINUS, 0x4a},
        {SDL_SCANCODE_SPACE, 0x40}, {SDL_SCANCODE_Z, 0x31}, {SDL_SCANCODE_X, 0x32},
        {SDL_SCANCODE_UP, 0x4c}, {SDL_SCANCODE_DOWN, 0x4d}, {SDL_SCANCODE_RIGHT, 0x4e}, {SDL_SCANCODE_LEFT, 0x4f},
        {SDL_SCANCODE_LCTRL, 0x63}, {SDL_SCANCODE_RCTRL, 0x63}, {SDL_SCANCODE_LGUI, 0x66}, {SDL_SCANCODE_RGUI, 0x67},
        {SDL_SCANCODE_KP_DIVIDE, 0x5c}, {SDL_SCANCODE_KP_MULTIPLY, 0x5d}, {SDL_SCANCODE_KP_PLUS, 0x5e},
    };
    for (size_t i = 0; i < sizeof map / sizeof map[0]; i++)
        if (map[i].sc == sc) return map[i].k;
    return 0xff;
}

static int joy_key(SDL_Scancode sc, int down)
{
    switch (sc) {
    case SDL_SCANCODE_UP: k_up = (uint8_t)down; return 1;
    case SDL_SCANCODE_DOWN: k_down = (uint8_t)down; return 1;
    case SDL_SCANCODE_LEFT: k_left = (uint8_t)down; return 1;
    case SDL_SCANCODE_RIGHT: k_right = (uint8_t)down; return 1;
    case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: case SDL_SCANCODE_SPACE: case SDL_SCANCODE_Z:
        k_fire = (uint8_t)down; return 1;
    case SDL_SCANCODE_X: k_fire2 = (uint8_t)down; return 1;
    default: return 0;
    }
}

static void read_pad(void)
{
    if (!pad) return;
    const int dz = 12000;
    int ax = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX), ay = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY);
    p_left = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT) || ax < -dz;
    p_right = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || ax > dz;
    p_up = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_UP) || ay < -dz;
    p_down = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN) || ay > dz;
    p_fire = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A) || SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_X)
          || SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000;
    p_fire2 = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_B);
    /* Start = Amiga P (pause), Back = O (options) */
    static int st, bk, gd;
    int s = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_START), b = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_BACK);
    int g = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_GUIDE);   /* PS / Xbox button: pause menu */
    if (g && !gd && pm_available()) want_pause = 1;
    gd = g;
    if (s != st) { kbd_press(0x19, s); st = s; }
    if (b != bk) { kbd_press(0x18, b); bk = b; }
}

/* ---- mouse: captured in the window (relative mode), motion goes to the Amiga's
   JOY0DAT counters scaled to lores pixels. Click in the window to capture, F12 releases. */
static double m_scale_x = 1.0, m_scale_y = 1.0;   /* window pixels per lores pixel / per line (from the last frame) */
static double mx_acc, my_acc;
static void mouse_capture(int on)
{
    captured = on;
    SDL_SetRelativeMouseMode(on ? SDL_TRUE : SDL_FALSE);
    if (!on) { hw.lmb = hw.rmb = 0; mx_acc = my_acc = 0; }
    set_title();
}
static void mouse_feed(void)
{
    /* the counters are 8 bit and read once per frame: pass at most 100 counts per frame */
    int dx = (int)mx_acc, dy = (int)my_acc;
    if (dx > 100) dx = 100; if (dx < -100) dx = -100;
    if (dy > 100) dy = 100; if (dy < -100) dy = -100;
    hw.mouse_x = (uint8_t)(hw.mouse_x + dx); hw.mouse_y = (uint8_t)(hw.mouse_y + dy);
    mx_acc -= dx; my_acc -= dy;
}

static void handle_events(int *quit)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_QUIT: *quit = 1; mapov_quit(); break;
        case SDL_CONTROLLERDEVICEADDED: open_pad(); break;
        case SDL_CONTROLLERDEVICEREMOVED:
            if (pad && !SDL_GameControllerGetAttached(pad)) { SDL_GameControllerClose(pad); pad = NULL; p_up = p_down = p_left = p_right = p_fire = p_fire2 = 0; open_pad(); }
            break;
        case SDL_MOUSEMOTION:
            if (captured) { mx_acc += e.motion.xrel / m_scale_x * m_gain; my_acc += e.motion.yrel / m_scale_y * m_gain; }
            break;
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP: {
            int down = e.type == SDL_MOUSEBUTTONDOWN;
            if (!captured) { if (down && e.button.button == SDL_BUTTON_LEFT) mouse_capture(1); break; }
            if (e.button.button == SDL_BUTTON_LEFT) hw.lmb = (uint8_t)down;
            else if (e.button.button == SDL_BUTTON_RIGHT) hw.rmb = (uint8_t)down;
            break;
        }
        case SDL_WINDOWEVENT:
            if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST && captured) mouse_capture(0);
            break;
        case SDL_KEYDOWN:
        case SDL_KEYUP: {
            int down = e.type == SDL_KEYDOWN;
            SDL_Scancode sc = e.key.keysym.scancode;
            if (sc == SDL_SCANCODE_END) { fast = down; break; }
            if (sc == SDL_SCANCODE_ESCAPE && pm_available()) { if (down && !e.key.repeat) want_pause = 1; break; }
            if (down && !e.key.repeat) {
                if (sc == SDL_SCANCODE_F11 || (sc == SDL_SCANCODE_RETURN && (e.key.keysym.mod & KMOD_ALT))) {
                    fullscreen = !fullscreen;
                    SDL_SetWindowFullscreen(win, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
                    save_cfg();
                    break;
                }
                if (sc == SDL_SCANCODE_HOME) {
                    hz = hz == 50 ? 60 : 50; audio_speed = hz / 50.0;
                    tick_len = SDL_GetPerformanceFrequency() / hz; set_title(); break;
                }
                if (sc == SDL_SCANCODE_PAGEUP) { stretch = (stretch + 1) % 4; set_title(); save_cfg(); break; }
                if (sc == SDL_SCANCODE_PAGEDOWN) { smooth = (smooth + 1) % 3; set_title(); save_cfg(); break; }
            }
            if (e.key.repeat) break;
            if (!pm_available() && menus_key(sc, down)) break;   /* Esc pause menu, Insert cheats */
            if (mapov_key(sc, down)) break;           /* Tab: map overlay (and its F/N/I keys while shown) */
            if (sc == SDL_SCANCODE_F12) { if (down) mouse_capture(0); break; }
            uint8_t k = amiga_key(sc);
            if (k != 0xff) kbd_press(k, down);
            break;
        }
        }
    }
    read_pad();
    mouse_feed();
    hw.joy_up = k_up | p_up; hw.joy_down = k_down | p_down; hw.joy_left = k_left | p_left; hw.joy_right = k_right | p_right;
    hw.joy_fire = k_fire | p_fire; hw.joy_fire2 = k_fire2 | p_fire2;
}

/* ---- scaling: 0 sharp, 1 smooth, 2 crisp (integer prescale, then smooth) ---- */
#define LO_W (FB_W / 2)
static uint32_t lores[LO_W * FB_H];
static int tgt_w, tgt_h;

static void make_lores(void)
{
    for (int y = 0; y < FB_H; y++)
        for (int x = 0; x < LO_W; x++) lores[y * LO_W + x] = fb_out[y * FB_W + x * 2];
}

static void draw_scaled(const SDL_Rect *src, const SDL_Rect *dst)
{
    SDL_Rect sl = {src->x / 2, src->y, src->w / 2, src->h};       /* source in lores pixels */
    if (smooth == 2 && tex_lo) {
        make_lores();
        SDL_UpdateTexture(tex_lo, NULL, lores, LO_W * 4);
        int kx = dst->w / sl.w, ky = dst->h / sl.h;
        if (kx < 1) kx = 1;
        if (ky < 1) ky = 1;
        int tw = sl.w * kx, th = sl.h * ky;
        if (!tex_tgt || tw != tgt_w || th != tgt_h) {
            if (tex_tgt) SDL_DestroyTexture(tex_tgt);
            tex_tgt = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, tw, th);
            if (tex_tgt) SDL_SetTextureScaleMode(tex_tgt, SDL_ScaleModeLinear);
            tgt_w = tw; tgt_h = th;
        }
        if (tex_tgt && SDL_SetRenderTarget(ren, tex_tgt) == 0) {
            SDL_RenderCopy(ren, tex_lo, &sl, NULL);
            SDL_SetRenderTarget(ren, NULL);
            SDL_RenderCopy(ren, tex_tgt, NULL, dst);
            return;
        }
    }
    SDL_UpdateTexture(tex, NULL, fb_out, FB_W * 4);
    SDL_SetTextureScaleMode(tex, smooth == 0 ? SDL_ScaleModeNearest : SDL_ScaleModeLinear);
    SDL_RenderCopy(ren, tex, src, dst);
}

static void draw_frame(void);
static void present(void)
{
    /* debug: EOB_MAPOPEN=frame opens the map overlay, EOB_SHOT=frame:file.bmp saves the window */
    if (getenv("EOB_MAPOPEN") && hw.frames == (uint32_t)atoi(getenv("EOB_MAPOPEN"))) mapov_show(1);
    if (getenv("EOB_CHEATOPEN") && hw.frames == (uint32_t)atoi(getenv("EOB_CHEATOPEN"))) menus_show_cheats();
    if (getenv("EOB_PAUSEOPEN") && hw.frames == (uint32_t)atoi(getenv("EOB_PAUSEOPEN"))) menus_show_pause();
    draw_frame();
    if (getenv("EOB_SHOT")) {
        unsigned sf = 0; char fn[512] = "";
        if (sscanf(getenv("EOB_SHOT"), "%u:%511s", &sf, fn) == 2 && hw.frames == sf) {
            int w, h; SDL_GetRendererOutputSize(ren, &w, &h);
            SDL_Surface *sh = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
            if (sh) { SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, sh->pixels, sh->pitch); SDL_SaveBMP(sh, fn); SDL_FreeSurface(sh); }
        }
    }
    SDL_RenderPresent(ren);
}

static void draw_frame(void)
{
    int ww, wh;
    SDL_GetRendererOutputSize(ren, &ww, &wh);
    SDL_Rect src = {0, 0, FB_W, FB_H}, dst;
    int have_diw = hw.diw_x1 > hw.diw_x0 && hw.diw_y1 > hw.diw_y0;
    /* game area = display window, trimmed to the lines the game really draws (EOB: 200 of the
       window's 256). Kept between frames so a black frame doesn't make the picture jump. */
    static int gy0, gy1;
    if (have_diw && hw.act_y1 - hw.act_y0 >= 100) {
        gy0 = hw.act_y0 > hw.diw_y0 ? hw.act_y0 : hw.diw_y0;
        gy1 = hw.act_y1 < hw.diw_y1 ? hw.act_y1 : hw.diw_y1;
    }
    if (gy1 - gy0 < 100) { gy0 = hw.diw_y0; gy1 = hw.diw_y1; }
    if (stretch == 2 && have_diw) {
        /* partial stretch: halfway between the correct shape and the screen's shape, side bars kept */
        src = (SDL_Rect){hw.diw_x0, gy0, hw.diw_x1 - hw.diw_x0, gy1 - gy0};
        double correct = (double)src.w / 2.0 / src.h * (4.0 / 3.0) / (368.0 / 286.0);
        double screen = (double)ww / wh;
        double aspect = screen > correct ? (correct + screen) / 2.0 : correct;
        int w = ww, h = (int)(ww / aspect);
        if (h > wh) { h = wh; w = (int)(wh * aspect); }
        dst = (SDL_Rect){(ww - w) / 2, (wh - h) / 2, w, h};
    } else if (stretch == 3 && have_diw) {
        /* game area stretched to fill the whole window / screen */
        src = (SDL_Rect){hw.diw_x0, gy0, hw.diw_x1 - hw.diw_x0, gy1 - gy0};
        dst = (SDL_Rect){0, 0, ww, wh};
    } else if (stretch == 1 && have_diw) {
        src = (SDL_Rect){hw.diw_x0, gy0, hw.diw_x1 - hw.diw_x0, gy1 - gy0};
        /* keep the Amiga's pixel shape: lores pixel = 1 x 1 on a 4:3 TV with 368 x 286 shown */
        double aspect = (double)src.w / 2.0 / src.h * (4.0 / 3.0) / (368.0 / 286.0);
        int w = ww, h = (int)(ww / aspect);
        if (h > wh) { h = wh; w = (int)(wh * aspect); }
        dst = (SDL_Rect){(ww - w) / 2, (wh - h) / 2, w, h};
    } else {
        int w = ww, h = ww * 3 / 4;
        if (h > wh) { h = wh; w = wh * 4 / 3; }
        dst = (SDL_Rect){(ww - w) / 2, (wh - h) / 2, w, h};
    }
    if (src.w > 0 && src.h > 0) { m_scale_x = dst.w / (src.w / 2.0); m_scale_y = (double)dst.h / src.h; }
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    draw_scaled(&src, &dst);
    mapov_draw(ren, ww, wh);
    menus_draw(ren, ww, wh);
}

/* Esc / pad Guide: pause menu over the game; MAIN MENU and QUIT end the process (pm_finish) */
static void pause_menu(void)
{
    want_pause = 0;
    if (adev) { SDL_PauseAudioDevice(adev, 1); SDL_ClearQueuedAudio(adev); }
    int c = pm_run(win, draw_frame);
    pm_finish(c);
    k_up = k_down = k_left = k_right = k_fire = k_fire2 = 0;
    if (adev) SDL_PauseAudioDevice(adev, 0);
    next_tick = SDL_GetPerformanceCounter() + tick_len;
}

static void push_audio(void)
{
    static int16_t buf[4096 * 2];
    unsigned n = audio_take(buf, 4096);
    if (!adev || fast) return;
    if (SDL_GetQueuedAudioSize(adev) > 44100 * 4 / 5) return;     /* more than 200 ms queued: drop */
    SDL_QueueAudio(adev, buf, n * 4);
}

/* Esc / Insert menus: the game stops while one is open (no emulation, no sound), the
   mouse is released so the menu can be clicked */
static void menus_modal(void)
{
    int was_captured = captured;
    if (captured) mouse_capture(0);
    if (adev) { SDL_PauseAudioDevice(adev, 1); SDL_ClearQueuedAudio(adev); }
    while (menus_open() && !menus_exit_wanted()) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            int ww, wh, winw, winh;
            SDL_GetRendererOutputSize(ren, &ww, &wh); SDL_GetWindowSize(win, &winw, &winh);
            double sx = winw ? (double)ww / winw : 1, sy = winh ? (double)wh / winh : 1;
            if (e.type == SDL_QUIT) { mapov_quit(); exit(0); }
            else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
                SDL_Scancode sc = e.key.keysym.scancode;
                if (e.type == SDL_KEYDOWN && (sc == SDL_SCANCODE_F11 || (sc == SDL_SCANCODE_RETURN && (e.key.keysym.mod & KMOD_ALT)))) {
                    fullscreen = !fullscreen; SDL_SetWindowFullscreen(win, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0); save_cfg(); continue;
                }
                if (!e.key.repeat || sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_DOWN) menus_key(sc, e.type == SDL_KEYDOWN);
            }
            else if (e.type == SDL_MOUSEMOTION) menus_mouse((int)(e.motion.x * sx), (int)(e.motion.y * sy), 0);
            else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) menus_mouse((int)(e.button.x * sx), (int)(e.button.y * sy), 1);
        }
        draw_frame();
        SDL_RenderPresent(ren);
        SDL_Delay(15);
    }
    if (menus_exit_wanted()) { mapov_quit(); exit(menus_exit_wanted() == 2 ? 42 : 0); }   /* 42: the launcher quits too */
    if (was_captured) mouse_capture(1);
    if (adev) SDL_PauseAudioDevice(adev, 0);
    next_tick = SDL_GetPerformanceCounter() + tick_len;
}

int fe_frame(void)
{
    int quit = 0;
    push_audio();
    handle_events(&quit);
    mapov_tick();
    if (menus_open() && !getenv("EOB_SHOT")) menus_modal();       /* (debug captures keep running) */
    if (quit) return 0;
    if (pm_auto_due()) want_pause = 1;
    if (want_pause) { pause_menu(); handle_events(&quit); }
    if (fast) {
        if (hw.frames % 8 == 0) present();
        next_tick = SDL_GetPerformanceCounter() + tick_len;
        return 1;
    }
    present();
    Uint64 now_t = SDL_GetPerformanceCounter();
    if (now_t < next_tick) {
        Uint64 wait_ms = (next_tick - now_t) * 1000 / SDL_GetPerformanceFrequency();
        if (wait_ms > 1) SDL_Delay((Uint32)(wait_ms - 1));
        while (SDL_GetPerformanceCounter() < next_tick) { }
        next_tick += tick_len;
    } else if (now_t - next_tick > tick_len * 5) next_tick = now_t + tick_len;
    else next_tick += tick_len;
    return 1;
}

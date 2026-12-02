/* Map overlay for the SDL frontend: Tab shows the level map over the game at the
   window's full resolution, with the party's live position and facing.

   Map data: eobmap.dat next to the exe (written by E:\Amiga\EOB Map Overlay\tools\gen_mapdata.py:
   wall kinds per value, static faces, items, moving walls, stairs targets, clue book notes).
   Live state from the game (main.c): level, square, facing, and the level's wall array,
   so doors and moving walls show as they are now. */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mapov.h"
#include "font_atlas.h"

int eob_party(int *level, int *block, int *dir);     /* main.c */
const uint8_t *eob_maze(void);                        /* main.c: live 32x32x4 wall faces, or NULL */

#define MAXN 128
#define MAXI 96
typedef struct { int x, y; char label[8]; char text[520]; } Note;
typedef struct { int x, y; char name[36]; } Item;
typedef struct { int x, y, lv, tx, ty; } Goto;
typedef struct {
    int ok;
    char name[64], summary[160];
    char kind[256];                 /* wall value -> kind letter */
    uint8_t faces[4096];            /* static (level start) */
    Note notes[MAXN]; int nn;
    Item items[MAXI]; int ni;
    uint8_t moving[1024];
    Goto gotos[16]; int ng;
    int bx0, by0, bx1, by1;         /* bounding box of non-solid squares */
} Level;
static Level lv[13];
static int visible, fog, show_notes = 1, show_items = 1;
static uint8_t explored[13][1024];
static SDL_Texture *font_tex;
static char base_dir[1024];

/* ---------- data ---------- */
static int hexv(char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; }
static int is_solid_kind(char k) { return k == '#' || k == 'A' || k == 'S' || k == 'c' || k == '?'; }

static void load_data(const char *base)
{
    char p[1200]; snprintf(p, sizeof p, "%seobmap.dat", base);
    FILE *f = fopen(p, "rb");
    if (!f) { fprintf(stderr, "map overlay: %s not found\n", p); return; }
    static char line[9000];
    Level *L = NULL;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        char *fld[6] = {0}; int nf = 0;
        for (char *s = line; nf < 6; ) { fld[nf++] = s; char *t = strchr(s, '\t'); if (!t) break; *t = 0; s = t + 1; }
        if (!strcmp(fld[0], "L") && nf >= 2) {
            int n = atoi(fld[1]); if (n < 1 || n > 12) { L = NULL; continue; }
            L = &lv[n]; memset(L, 0, sizeof *L); memset(L->kind, '?', 256); L->ok = 1;
            if (nf > 2) snprintf(L->name, sizeof L->name, "%s", fld[2]);
            if (nf > 3) snprintf(L->summary, sizeof L->summary, "%s", fld[3]);
        } else if (!L) continue;
        else if (!strcmp(fld[0], "K") && nf >= 3) L->kind[atoi(fld[1]) & 255] = fld[2][0];
        else if (!strcmp(fld[0], "F") && nf >= 2 && strlen(fld[1]) >= 8192)
            for (int i = 0; i < 4096; i++) L->faces[i] = (uint8_t)(hexv(fld[1][2 * i]) << 4 | hexv(fld[1][2 * i + 1]));
        else if (!strcmp(fld[0], "I") && nf >= 4 && L->ni < MAXI) {
            Item *it = &L->items[L->ni++]; it->x = atoi(fld[1]); it->y = atoi(fld[2]); snprintf(it->name, sizeof it->name, "%s", fld[3]);
        } else if (!strcmp(fld[0], "W") && nf >= 3) L->moving[(atoi(fld[2]) & 31) * 32 + (atoi(fld[1]) & 31)] = 1;
        else if (!strcmp(fld[0], "G") && nf >= 6 && L->ng < 16) {
            Goto *g = &L->gotos[L->ng++]; g->x = atoi(fld[1]); g->y = atoi(fld[2]); g->lv = atoi(fld[3]); g->tx = atoi(fld[4]); g->ty = atoi(fld[5]);
        } else if (!strcmp(fld[0], "N") && nf >= 5 && L->nn < MAXN) {
            Note *n = &L->notes[L->nn++]; n->x = atoi(fld[1]); n->y = atoi(fld[2]);
            snprintf(n->label, sizeof n->label, "%s", fld[3]); snprintf(n->text, sizeof n->text, "%s", fld[4]);
        }
    }
    fclose(f);
    for (int n = 1; n <= 12; n++) {
        Level *l = &lv[n]; if (!l->ok) continue;
        l->bx0 = 31; l->by0 = 31; l->bx1 = 0; l->by1 = 0;
        for (int b = 0; b < 1024; b++) {
            int solid = 1;
            for (int d = 0; d < 4; d++) if (!is_solid_kind(l->kind[l->faces[b * 4 + d]])) solid = 0;
            if (solid) continue;
            int x = b & 31, y = b >> 5;
            if (x < l->bx0) l->bx0 = x; if (x > l->bx1) l->bx1 = x; if (y < l->by0) l->by0 = y; if (y > l->by1) l->by1 = y;
        }
        if (l->bx0 > 0) l->bx0--; if (l->by0 > 0) l->by0--; if (l->bx1 < 31) l->bx1++; if (l->by1 < 31) l->by1++;
    }
}

static void explored_path(char *p, size_t n) { snprintf(p, n, "%seob_explored.dat", base_dir); }
static void save_explored(void)
{
    char p[1100]; explored_path(p, sizeof p);
    FILE *f = fopen(p, "wb"); if (f) { fwrite(explored, 1, sizeof explored, f); fclose(f); }
}

void mapov_init(SDL_Renderer *ren, const char *base)
{
    snprintf(base_dir, sizeof base_dir, "%s", base);
    load_data(base);
    char p[1100]; explored_path(p, sizeof p);
    FILE *f = fopen(p, "rb"); if (f) { if (fread(explored, 1, sizeof explored, f) != sizeof explored) memset(explored, 0, sizeof explored); fclose(f); }
    static uint32_t px[FONT_W * FONT_H];
    for (int i = 0; i < FONT_W * FONT_H; i++) px[i] = (uint32_t)font_px[i] << 24 | 0xffffff;
    font_tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, FONT_W, FONT_H);
    if (font_tex) { SDL_UpdateTexture(font_tex, NULL, px, FONT_W * 4); SDL_SetTextureBlendMode(font_tex, SDL_BLENDMODE_BLEND); SDL_SetTextureScaleMode(font_tex, SDL_ScaleModeLinear); }
}

void mapov_quit(void) { save_explored(); }

int mapov_visible(void) { return visible; }
void mapov_show(int on) { visible = on; }

int mapov_key(SDL_Scancode sc, int down)
{
    if (sc == SDL_SCANCODE_TAB) { if (down) { visible = !visible; if (!visible) save_explored(); } return 1; }
    if (!visible) return 0;
    if (!down) return sc == SDL_SCANCODE_F || sc == SDL_SCANCODE_N || sc == SDL_SCANCODE_I;
    if (sc == SDL_SCANCODE_F) { fog = !fog; return 1; }
    if (sc == SDL_SCANCODE_N) { show_notes = !show_notes; return 1; }
    if (sc == SDL_SCANCODE_I) { show_items = !show_items; return 1; }
    return 0;
}

/* called every frame: remember where the party has been (3x3 around it) */
void mapov_tick(void)
{
    int l, b, d;
    if (!eob_party(&l, &b, &d) || l < 1 || l > 12) return;
    int x = b & 31, y = b >> 5;
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        int xx = x + dx, yy = y + dy;
        if (xx >= 0 && xx < 32 && yy >= 0 && yy < 32) explored[l][yy * 32 + xx] = 1;
    }
}

/* ---------- drawing helpers ---------- */
static SDL_Renderer *R;
static void col(int r, int g, int b, int a) { SDL_SetRenderDrawColor(R, (Uint8)r, (Uint8)g, (Uint8)b, (Uint8)a); }
static void frect(float x, float y, float w, float h) { SDL_FRect q = {x, y, w, h}; SDL_RenderFillRectF(R, &q); }
static void orect(float x, float y, float w, float h, float t) { frect(x, y, w, t); frect(x, y + h - t, w, t); frect(x, y, t, h); frect(x + w - t, y, t, h); }
static float text_w(const char *s, float px)
{
    float k = px / FONT_CH, w = 0;
    for (; *s; s++) { int c = (unsigned char)*s; if (c < 32 || c > 126) c = '?'; w += font_adv[c - 32] * k; }
    return w;
}
static float text(float x, float y, float px, const char *s, int r, int g, int b)
{
    if (!font_tex) return 0;
    float k = px / FONT_CH;
    SDL_SetTextureColorMod(font_tex, (Uint8)r, (Uint8)g, (Uint8)b);
    for (; *s; s++) {
        int c = (unsigned char)*s; if (c < 32 || c > 126) c = '?';
        int i = c - 32;
        SDL_Rect src = {(i % FONT_COLS) * FONT_CW, (i / FONT_COLS) * FONT_CH, FONT_CW, FONT_CH};
        SDL_FRect dst = {x, y, FONT_CW * k, FONT_CH * k};
        SDL_RenderCopyF(R, font_tex, &src, &dst);
        x += font_adv[i] * k;
    }
    return x;
}
/* word-wrapped text, returns the y below it */
static float text_wrap(float x, float y, float w, float px, const char *s, int r, int g, int b)
{
    char line[400]; int n = 0;
    const char *p = s;
    while (*p) {
        const char *e = p; while (*e && *e != ' ') e++;
        char tryl[400]; snprintf(tryl, sizeof tryl, "%.*s%s%.*s", n, line, n ? " " : "", (int)(e - p), p);
        if (n && text_w(tryl, px) > w) { line[n] = 0; text(x, y, px, line, r, g, b); y += px * 1.15f; n = snprintf(line, sizeof line, "%.*s", (int)(e - p), p); }
        else n = snprintf(line, sizeof line, "%s", tryl);
        p = *e ? e + 1 : e;
    }
    if (n) { line[n] = 0; text(x, y, px, line, r, g, b); y += px * 1.15f; }
    return y;
}
static void tri(float x0, float y0, float x1, float y1, float x2, float y2, SDL_Color c)
{
    SDL_Vertex v[3] = {{{x0, y0}, c, {0, 0}}, {{x1, y1}, c, {0, 0}}, {{x2, y2}, c, {0, 0}}};
    SDL_RenderGeometry(R, NULL, v, 3, NULL, 0);
}

/* ---------- the map ---------- */
void mapov_draw(SDL_Renderer *ren, int ww, int wh)
{
    if (!visible) return;
    R = ren;
    SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND);
    col(6, 8, 11, 215); frect(0, 0, (float)ww, (float)wh);
    int pl = 0, pb = -1, pd = 0;
    int live = eob_party(&pl, &pb, &pd);
    if (!live || pl < 1 || pl > 12) pl = 1;
    Level *L = &lv[pl];
    float ui = wh / 1080.0f; if (ui < 0.6f) ui = 0.6f;
    if (!L->ok) { text(40 * ui, 40 * ui, 30 * ui, "Map data missing: eobmap.dat next to the exe", 255, 200, 120); return; }
    const uint8_t *mz = eob_maze();
    const uint8_t *F = mz ? mz : L->faces;

    /* layout: map on the left, notes panel on the right */
    float panel_w = ww * 0.28f, pad = 30 * ui;
    float mw = ww - panel_w - pad * 3, mh = wh - pad * 2 - 60 * ui;
    int gw = L->bx1 - L->bx0 + 1, gh = L->by1 - L->by0 + 1;
    float cs = mw / gw < mh / gh ? mw / gw : mh / gh;
    float ox = pad + (mw - cs * gw) / 2 - L->bx0 * cs, oy = pad + 50 * ui + (mh - cs * gh) / 2 - L->by0 * cs;

    char hdr[160]; snprintf(hdr, sizeof hdr, "Level %d  %s", pl, L->name);
    text(pad, pad * 0.6f, 34 * ui, hdr, 235, 238, 242);

    col(11, 13, 16, 255);                       /* solid rock under the whole map area */
    frect(ox + L->bx0 * cs, oy + L->by0 * cs, gw * cs, gh * cs);
    for (int y = L->by0; y <= L->by1; y++) for (int x = L->bx0; x <= L->bx1; x++) {
        int b = y * 32 + x;
        if (fog && !explored[pl][b]) continue;
        const uint8_t *f = F + b * 4;
        /* the game reuses the start of its wall array (rows 0-7 on level 1) for other data, and
           those squares are solid rock anyway: where the level file says solid rock and no script
           moves that wall, trust the file */
        if (f != L->faces + b * 4 && !L->moving[b]) {
            int ssolid = 1;
            for (int d = 0; d < 4; d++) if (!is_solid_kind(L->kind[L->faces[b * 4 + d]])) ssolid = 0;
            int lknown = 1;
            for (int d = 0; d < 4; d++) if (L->kind[f[d]] == '?' && f[d]) lknown = 0;
            if (ssolid || !lknown) f = L->faces + b * 4;
        }
        char k[4]; int solid = 1, stairs = 0, door = 0;
        for (int d = 0; d < 4; d++) { k[d] = L->kind[f[d]]; if (!is_solid_kind(k[d])) solid = 0; if (k[d] == 'U' || k[d] == 'V') stairs = k[d]; if (k[d] == 'D' || k[d] == 'd' || k[d] == 'O') door = 1; }
        float X = ox + x * cs, Y = oy + y * cs;
        if (!solid) {
            if ((x + y) & 1) col(46, 56, 69, 255); else col(52, 63, 77, 255);
            frect(X, Y, cs, cs);
        }
        if (door && !solid) {
            int ns = k[0] == 'D' || k[0] == 'd' || k[0] == 'O';      /* door faces N/S: panel runs east-west */
            char dk = ns ? k[0] : k[1];
            if (dk == 'D') col(232, 146, 60, 255); else if (dk == 'd') col(200, 150, 90, 255); else col(120, 100, 75, 255);
            float t = cs * 0.16f;
            if (ns) frect(X + cs * 0.08f, Y + cs / 2 - t / 2, cs * 0.84f, t); else frect(X + cs / 2 - t / 2, Y + cs * 0.08f, t, cs * 0.84f);
        }
        if (stairs) {
            col(124, 196, 255, 255); orect(X + cs * 0.14f, Y + cs * 0.14f, cs * 0.72f, cs * 0.72f, cs * 0.07f);
            for (int i = 0; i < 3; i++) frect(X + cs * 0.27f, Y + cs * (0.32f + i * 0.17f), cs * 0.46f, cs * 0.06f);
        }
        if (solid) {   /* features on faces that look onto an open square */
            static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
            for (int d = 0; d < 4; d++) {
                char kd = k[d];
                if (kd != 'A' && kd != 'S') continue;
                int nx = x + dx[d], ny = y + dy[d];
                if (nx < 0 || ny < 0 || nx > 31 || ny > 31) continue;
                if (kd == 'A') col(63, 208, 181, 255); else col(242, 226, 91, 255);
                float cx = X + cs / 2 + dx[d] * cs * 0.42f, cy = Y + cs / 2 + dy[d] * cs * 0.42f;
                if (d % 2 == 0) frect(cx - cs * 0.28f, cy - cs * 0.07f, cs * 0.56f, cs * 0.14f); else frect(cx - cs * 0.07f, cy - cs * 0.28f, cs * 0.14f, cs * 0.56f);
            }
        }
        if (L->moving[b]) {   /* hatched */
            col(154, 167, 184, 200);
            for (float t = 0.2f; t < 2.0f; t += 0.35f) {
                float x0 = t < 1 ? 0 : t - 1, y0 = t < 1 ? t : 1, x1 = t < 1 ? t : 1, y1 = t < 1 ? 0 : t - 1;
                SDL_RenderDrawLineF(R, X + x0 * cs, Y + y0 * cs, X + x1 * cs, Y + y1 * cs);
            }
        }
    }
    /* grid ticks */
    for (int x = L->bx0; x <= L->bx1; x++) if (x % 4 == 0) { char s[8]; snprintf(s, sizeof s, "%d", x); text(ox + x * cs + cs * 0.2f, oy + L->by0 * cs - 22 * ui, 16 * ui, s, 120, 130, 145); }
    for (int y = L->by0; y <= L->by1; y++) if (y % 4 == 0) { char s[8]; snprintf(s, sizeof s, "%d", y); text(ox + L->bx0 * cs - 28 * ui, oy + y * cs + cs * 0.15f, 16 * ui, s, 120, 130, 145); }
    if (show_items) {
        col(242, 200, 75, 255);
        for (int i = 0; i < L->ni; i++) {
            Item *it = &L->items[i];
            if (fog && !explored[pl][it->y * 32 + it->x]) continue;
            float r = cs * 0.13f; frect(ox + it->x * cs + cs * 0.5f - r, oy + it->y * cs + cs * 0.5f - r, 2 * r, 2 * r);
        }
    }
    const Note *here = NULL;
    if (show_notes) for (int i = 0; i < L->nn; i++) {
        Note *n = &L->notes[i];
        if (fog && !explored[pl][n->y * 32 + n->x]) continue;
        float px = cs * 0.42f; if (px < 11 * ui) px = 11 * ui;
        float w = text_w(n->label, px) + px * 0.6f, h = px * 1.25f;
        float cx = ox + n->x * cs + cs / 2, cy = oy + n->y * cs;
        col(255, 255, 255, 240); frect(cx - w / 2, cy - h / 2, w, h);
        text(cx - w / 2 + px * 0.3f, cy - h / 2 - px * 0.08f, px, n->label, 20, 20, 24);
        if (live && n->x == (pb & 31) && n->y == (pb >> 5)) here = n;
    }
    /* the party */
    if (live && pb >= 0) {
        float cx = ox + (pb & 31) * cs + cs / 2, cy = oy + (pb >> 5) * cs + cs / 2, r = cs * 0.42f;
        static const float ux[4] = {0, 1, 0, -1}, uy[4] = {-1, 0, 1, 0};
        float fx = ux[pd & 3], fy = uy[pd & 3], sx = -fy, sy = fx;
        SDL_Color c = {255, 70, 70, 255}, o = {0, 0, 0, 255};
        tri(cx + fx * r * 1.25f, cy + fy * r * 1.25f, cx - fx * r * 0.8f + sx * r, cy - fy * r * 0.8f + sy * r, cx - fx * r * 0.8f - sx * r, cy - fy * r * 0.8f - sy * r, o);
        tri(cx + fx * r, cy + fy * r, cx - fx * r * 0.6f + sx * r * 0.75f, cy - fy * r * 0.6f + sy * r * 0.75f, cx - fx * r * 0.6f - sx * r * 0.75f, cy - fy * r * 0.6f - sy * r * 0.75f, c);
    }

    /* side panel */
    float px0 = ww - panel_w - pad, py = pad + 50 * ui;
    col(20, 25, 32, 235); frect(px0 - pad * 0.5f, pad * 0.5f, panel_w + pad, wh - pad);
    float tp = 22 * ui;
    static const char *dirs[4] = {"north", "east", "south", "west"};
    char s[640];
    if (live && pb >= 0) { snprintf(s, sizeof s, "You: square (%d, %d), facing %s", pb & 31, pb >> 5, dirs[pd & 3]); py = text_wrap(px0, py, panel_w, tp, s, 255, 120, 120); }
    else py = text_wrap(px0, py, panel_w, tp, "Party position not known yet", 200, 200, 200);
    if (L->summary[0]) py = text_wrap(px0, py + tp * 0.3f, panel_w, tp * 0.9f, L->summary, 150, 160, 175);
    for (int i = 0; i < L->ng && live; i++)
        if (L->gotos[i].x == (pb & 31) && L->gotos[i].y == (pb >> 5)) {
            snprintf(s, sizeof s, "Stairs here lead to level %d", L->gotos[i].lv); py = text_wrap(px0, py + tp * 0.3f, panel_w, tp, s, 124, 196, 255); break;
        }
    py += tp;
    if (here) {
        snprintf(s, sizeof s, "Location %s (you are here)", here->label);
        py = text_wrap(px0, py, panel_w, tp, s, 255, 255, 255);
        py = text_wrap(px0, py, panel_w, tp, here->text, 225, 228, 232) + tp * 0.6f;
    }
    /* nearest other notes */
    if (show_notes && live) {
        int idx[MAXN], cnt = 0;
        for (int i = 0; i < L->nn; i++) if (&L->notes[i] != here && (!fog || explored[pl][L->notes[i].y * 32 + L->notes[i].x])) idx[cnt++] = i;
        int x0 = pb & 31, y0 = pb >> 5;
        for (int i = 0; i < cnt; i++) for (int j = i + 1; j < cnt; j++) {
            Note *a = &L->notes[idx[i]], *b2 = &L->notes[idx[j]];
            int da = abs(a->x - x0) + abs(a->y - y0), db = abs(b2->x - x0) + abs(b2->y - y0);
            if (db < da) { int t = idx[i]; idx[i] = idx[j]; idx[j] = t; }
        }
        if (cnt) py = text_wrap(px0, py, panel_w, tp * 0.85f, "Nearby", 150, 160, 175);
        for (int i = 0; i < cnt && py < wh - pad * 4; i++) {
            Note *n = &L->notes[idx[i]];
            snprintf(s, sizeof s, "%s  %s", n->label, n->text);
            py = text_wrap(px0, py, panel_w, tp * 0.85f, s, 205, 210, 218) + tp * 0.35f;
        }
    }
    snprintf(s, sizeof s, "Tab close   F %s   N notes %s   I items %s", fog ? "show all" : "explored only", show_notes ? "on" : "off", show_items ? "on" : "off");
    text(pad, wh - pad - 18 * ui, 18 * ui, s, 140, 150, 165);
    if (!mz) text(pad + text_w(s, 18 * ui) + 30 * ui, wh - pad - 18 * ui, 18 * ui, "(doors as at level start)", 200, 160, 110);
}


/* drawing helpers for menus.c (same font and colours as the map) */
void ui_begin(SDL_Renderer *ren) { R = ren; SDL_SetRenderDrawBlendMode(R, SDL_BLENDMODE_BLEND); }
void ui_col(int r, int g, int b, int a) { col(r, g, b, a); }
void ui_frect(float x, float y, float w, float h) { frect(x, y, w, h); }
void ui_orect(float x, float y, float w, float h, float t) { orect(x, y, w, h, t); }
float ui_text(float x, float y, float px, const char *s, int r, int g, int b) { return text(x, y, px, s, r, g, b); }

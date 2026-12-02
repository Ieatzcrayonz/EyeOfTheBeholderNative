/* OCS display: bitplanes (lores/hires, dual playfield, EHB), sprites with DMA,
   playfield/sprite priorities and collisions. Rendered lazily colour clock by
   colour clock, so copper and CPU register changes land where they should. */
#include <string.h>
#include <stdlib.h>
#include "amiga.h"

#define R(x) hw.reg[(x) >> 1]

static uint32_t cur_line, cur_cck;           /* next position to render */
static uint32_t bplpt[6];
static uint32_t pal[64];                      /* 0..31 colours, 32..63 half-bright */

/* bitplane line state */
static int fetched;                            /* this line's data is fetched */
static int mod_pending; static uint32_t mod_cck;
static int line_hires, line_nwords;
static int start_x;                            /* hires X of the first playfield pixel (before scroll) */
static uint8_t pf_odd[1024 + 64], pf_even[1024 + 64];   /* plane bits per playfield pixel */
static int pf_len;

/* sprites */
typedef struct {
    uint16_t pos, ctl, data, datb;
    int armed, vstart, vstop, hstart, state;
    uint32_t pt;
} Spr;
static Spr spr[8];
enum { SPR_FETCH_CTL, SPR_WAIT, SPR_ACTIVE, SPR_DONE };

static int clx_used;
static uint16_t clx;

static uint32_t rgb12(uint16_t c)
{
    uint32_t r = c >> 8 & 15, g = c >> 4 & 15, b = c & 15;
    return 0xff000000u | (r * 17) << 16 | (g * 17) << 8 | (b * 17);
}

void disp_reset(void)
{
    cur_line = cur_cck = 0;
    memset(bplpt, 0, sizeof bplpt);
    memset(spr, 0, sizeof spr);
    for (int i = 0; i < 64; i++) pal[i] = 0xff000000u;
    fetched = 0; mod_pending = 0;
}

static void spr_update(int n)
{
    Spr *s = &spr[n];
    s->vstart = (s->pos >> 8) | ((s->ctl & 4) << 6);
    s->vstop = (s->ctl >> 8) | ((s->ctl & 2) << 7);
    s->hstart = ((s->pos & 0xff) << 1) | (s->ctl & 1);
}

void disp_sprite_ptr_written(int n) { (void)n; }

void disp_reg_written(uint16_t r, uint16_t v)
{
    if (r >= 0xe0 && r < 0xf8) {
        int p = (r - 0xe0) >> 2;
        if (r & 2) bplpt[p] = (bplpt[p] & 0xffff0000u) | (v & 0xfffe);
        else bplpt[p] = (bplpt[p] & 0xffff) | (uint32_t)(v & 0x1f) << 16;
        return;
    }
    if (r >= 0x120 && r < 0x140) {
        int n = (r - 0x120) >> 2;
        if (r & 2) spr[n].pt = (spr[n].pt & 0xffff0000u) | (v & 0xfffe);
        else spr[n].pt = (spr[n].pt & 0xffff) | (uint32_t)(v & 0x1f) << 16;
        return;
    }
    if (r >= 0x140 && r < 0x180) {
        int n = (r - 0x140) >> 3;
        switch (r & 6) {
        case 0: spr[n].pos = v; spr_update(n); break;
        case 2: spr[n].ctl = v; spr_update(n); spr[n].armed = 0; break;
        case 4: spr[n].data = v; spr[n].armed = 1; break;
        case 6: spr[n].datb = v; break;
        }
        return;
    }
    if (r >= 0x180 && r < 0x1c0) {
        int i = (r - 0x180) >> 1;
        pal[i] = rgb12(v);
        uint16_t h = (uint16_t)((v >> 1) & 0x777);
        pal[i + 32] = rgb12(h);
        return;
    }
}

uint16_t disp_clxdat_read(void)
{
    clx_used = 1;
    uint16_t v = clx | 0x8000;
    clx = 0;
    return v;
}

/* ---- per line DMA ---- */
static void sprite_dma(uint32_t line)
{
    if ((hw.dmacon & 0x220) != 0x220) return;
    if (line == 25) for (int n = 0; n < 8; n++) spr[n].state = SPR_FETCH_CTL;
    if (line < 25) return;
    for (int n = 0; n < 8; n++) {
        Spr *s = &spr[n];
        if (s->state == SPR_ACTIVE && (int)line == s->vstop) s->state = SPR_FETCH_CTL;
        if (s->state == SPR_FETCH_CTL) {
            s->pos = dma_rw(s->pt); s->ctl = dma_rw(s->pt + 2); s->pt += 4;
            spr_update(n); s->armed = 0;
            if (!s->pos && !s->ctl) { s->state = SPR_DONE; continue; }
            s->state = SPR_WAIT;
            continue;                      /* data starts on the next line at the earliest */
        }
        if (s->state == SPR_WAIT && (int)line == s->vstart) s->state = SPR_ACTIVE;
        if (s->state == SPR_ACTIVE) {
            if ((int)line == s->vstop) { s->state = SPR_FETCH_CTL; continue; }
            s->datb = dma_rw(s->pt + 2); s->data = dma_rw(s->pt); s->pt += 4;
            s->armed = 1;
        }
    }
}

static int bpl_vactive(uint32_t line)
{
    int vstart = R(0x8e) >> 8, vstop = R(0x90) >> 8;
    if (!(vstop & 0x80)) vstop |= 0x100;
    return (int)line >= vstart && (int)line < vstop;
}

static int act_y0 = 1 << 30, act_y1 = -1;   /* lines this frame that showed bitplanes */
static void bpl_fetch(uint32_t line)
{
    int planes = (R(0x100) >> 12) & 7;
    if (planes > 6) planes = 6;
    if (planes) { if ((int)line < act_y0) act_y0 = (int)line; if ((int)line + 1 > act_y1) act_y1 = (int)line + 1; }
    line_hires = R(0x100) >> 15 & 1;
    int ddfstrt = R(0x92) & 0xfc, ddfstop = R(0x94) & 0xfc;
    if (ddfstrt < 0x18) ddfstrt = 0x18;
    if (ddfstop > 0xd8) ddfstop = 0xd8;
    int nw = line_hires ? (ddfstop - ddfstrt) / 4 + 2 : (ddfstop - ddfstrt) / 8 + 1;
    if (nw < 0) nw = 0;
    if (nw > 64) nw = 64;
    line_nwords = nw;
    start_x = line_hires ? 2 * (ddfstrt * 2 + 9) : 2 * (ddfstrt * 2 + 17);
    pf_len = nw * 16;
    memset(pf_odd, 0, (size_t)pf_len); memset(pf_even, 0, (size_t)pf_len);
    for (int p = 0; p < planes; p++) {
        uint8_t *dst = (p & 1) ? pf_even : pf_odd;
        uint8_t bit = (uint8_t)(1 << p);
        for (int w = 0; w < nw; w++) {
            uint16_t d = dma_rw(bplpt[p] + w * 2);
            if (!d) continue;
            for (int b = 0; b < 16; b++) if (d >> (15 - b) & 1) dst[w * 16 + b] |= bit;
        }
        bplpt[p] += nw * 2;
    }
    fetched = 1;
    mod_pending = planes;
    mod_cck = (uint32_t)(ddfstrt + (line_hires ? nw * 4 : nw * 8));
}

static void bpl_modulo(void)
{
    int planes = mod_pending;
    int16_t m1 = (int16_t)R(0x108), m2 = (int16_t)R(0x10a);
    for (int p = 0; p < planes; p++) bplpt[p] += (uint32_t)(int32_t)((p & 1) ? m2 : m1);
    mod_pending = 0;
}

/* ---- pixels ---- */
static void render_span(uint32_t line, uint32_t c0, uint32_t c1)
{
    if (line < FB_Y0 || line >= FB_Y0 + FB_H) return;
    uint32_t *dst = hw.fb + (line - FB_Y0) * FB_W;
    int X0 = (int)c0 * 4, X1 = (int)c1 * 4;
    int fbx0 = 2 * FB_X0;
    if (X1 <= fbx0 || X0 >= fbx0 + FB_W) return;
    if (X0 < fbx0) X0 = fbx0;
    if (X1 > fbx0 + FB_W) X1 = fbx0 + FB_W;

    int hstart = (R(0x8e) & 0xff) * 2, hstop = ((R(0x90) & 0xff) | 0x100) * 2;
    uint16_t con0 = R(0x100), con1 = R(0x102), con2 = R(0x104);
    int planes = (con0 >> 12) & 7;
    int dual = con0 & 0x400, ham = con0 & 0x800;
    int ehb = planes == 6 && !dual && !ham;
    int s1 = 2 * (con1 & 15), s2 = 2 * (con1 >> 4 & 15);
    int pf1p = con2 & 7, pf2p = con2 >> 3 & 7, pf2pri = con2 & 0x40;
    int shift = line_hires ? 0 : 1;
    int any_spr = 0;
    for (int n = 0; n < 8; n++) if (spr[n].armed && (spr[n].data | spr[n].datb)) any_spr = 1;
    uint16_t clxcon = hw.clxcon;

    for (int X = X0; X < X1; X++) {
        uint32_t col = pal[0];
        if (X < hstart || X >= hstop) { dst[X - fbx0] = col; continue; }
        int pfv = 0, odd = 0, even = 0;
        if (fetched) {
            int k1 = (X - start_x - s1) >> shift, k2 = (X - start_x - s2) >> shift;
            if (X - start_x - s1 >= 0 && k1 < pf_len) odd = pf_odd[k1];
            if (X - start_x - s2 >= 0 && k2 < pf_len) even = pf_even[k2];
            pfv = odd | even;
        }
        /* sprites: front-most non-transparent pixel */
        int sv = 0, sn = -1;
        uint8_t sbits[8] = {0};
        if (any_spr) {
            int lx = X >> 1;
            for (int n = 0; n < 8; n++) {
                Spr *s = &spr[n];
                if (!s->armed) continue;
                int o = lx - (s->hstart + 1);
                if (o < 0 || o >= 16) continue;
                sbits[n] = (uint8_t)((s->data >> (15 - o) & 1) | (s->datb >> (15 - o) & 1) << 1);
            }
            for (int n = 0; n < 8; n += 2) {
                int attached = spr[n + 1].ctl & 0x80;
                if (attached) {
                    int v = sbits[n] | sbits[n + 1] << 2;
                    if (v) { sv = 16 + v; sn = n; break; }
                } else {
                    if (sbits[n]) { sv = 16 + (n >> 1) * 4 + sbits[n]; sn = n; break; }
                    if (sbits[n + 1]) { sv = 16 + (n >> 1) * 4 + sbits[n + 1]; sn = n + 1; break; }
                }
            }
            if (clx_used) {
                int g[4];
                for (int p = 0; p < 4; p++) g[p] = sbits[2 * p] || ((clxcon >> (12 + p) & 1) && sbits[2 * p + 1]);
                int en = clxcon >> 6 & 0x3f, mv = clxcon & 0x3f;
                int m1 = ((pfv ^ mv) & en & 0x15) == 0, m2 = ((pfv ^ mv) & en & 0x2a) == 0;
                for (int p = 0; p < 4; p++) if (g[p]) { if (m1) clx |= 1 << (1 + p); if (m2) clx |= 1 << (5 + p); }
                if (g[0] && g[1]) clx |= 1 << 9;
                if (g[0] && g[2]) clx |= 1 << 10;
                if (g[0] && g[3]) clx |= 1 << 11;
                if (g[1] && g[2]) clx |= 1 << 12;
                if (g[1] && g[3]) clx |= 1 << 13;
                if (g[2] && g[3]) clx |= 1 << 14;
            }
        }
        if (clx_used && fetched) {
            int en = clxcon >> 6 & 0x3f, mv = clxcon & 0x3f;
            if (((pfv ^ mv) & en & 0x15) == 0 && ((pfv ^ mv) & en & 0x2a) == 0) clx |= 1;
        }
        /* playfield colour and depth (lower = in front); sprite pair n has depth 2n+1 */
        int pcol = -1, pdepth = 99;
        if (!dual) {
            if (pfv) { pcol = pfv; pdepth = 2 * pf2p; }
            else pcol = 0;
        } else {
            /* odd planes -> PF1 value, even planes -> PF2 value */
            int v1 = (odd & 1) | (odd >> 1 & 2) | (odd >> 2 & 4);
            int v2 = (even >> 1 & 1) | (even >> 2 & 2) | (even >> 3 & 4);
            int d1 = v1 ? 2 * pf1p : 99, d2 = v2 ? 2 * pf2p : 99;
            if (v1 && v2) { if (pf2pri) { pcol = 8 + v2; pdepth = d2; } else { pcol = v1; pdepth = d1; } }
            else if (v1) { pcol = v1; pdepth = d1; }
            else if (v2) { pcol = 8 + v2; pdepth = d2; }
            else pcol = 0;
        }
        if (sn >= 0 && (pdepth == 99 || (sn >> 1) * 2 + 1 < pdepth)) col = pal[sv];
        else if (ehb && pcol >= 32) col = pal[pcol];       /* half-bright entries 32..63 */
        else col = pal[pcol & 31];
        dst[X - fbx0] = col;
    }
}

void disp_render_to(uint32_t line, uint32_t cck)
{
    while (cur_line < line || (cur_line == line && cur_cck < cck)) {
        if (cur_line >= LINES) return;
        uint32_t end = cur_line < line ? CCK_PER_LINE : cck;
        if (cur_cck == 0) {
            /* start of line: sprite DMA (in the horizontal blank) */
            sprite_dma(cur_line);
            fetched = 0;
        }
        /* events inside this line: bitplane fetch at DDFSTRT, modulo at fetch end */
        uint32_t ddf = R(0x92) & 0xfc;
        int bpl_on = (hw.dmacon & 0x300) == 0x300 && ((R(0x100) >> 12) & 7) && bpl_vactive(cur_line);
        uint32_t stop = end;
        if (!fetched && bpl_on && ddf >= cur_cck && ddf < stop) stop = ddf;
        if (mod_pending && mod_cck >= cur_cck && mod_cck < stop) stop = mod_cck;
        if (stop > cur_cck) render_span(cur_line, cur_cck, stop);
        cur_cck = stop;
        if (!fetched && bpl_on && cur_cck == ddf) bpl_fetch(cur_line);
        if (mod_pending && cur_cck == mod_cck) bpl_modulo();
        if (cur_cck >= CCK_PER_LINE) {
            if (mod_pending) bpl_modulo();
            cur_cck = 0; cur_line++;
        }
    }
}

void disp_new_frame(void)
{
    cur_line = 0; cur_cck = 0;
    /* picture lines actually used last frame (Intuition opens a 256-line PAL screen, EOB draws 200) */
    if (act_y1 > act_y0) { hw.act_y0 = act_y0 - FB_Y0; hw.act_y1 = act_y1 - FB_Y0; } else { hw.act_y0 = 0; hw.act_y1 = 0; }
    act_y0 = 1 << 30; act_y1 = -1;
    int vstart = R(0x8e) >> 8, vstop = R(0x90) >> 8;
    if (!(vstop & 0x80)) vstop |= 0x100;
    hw.diw_y0 = vstart - FB_Y0; hw.diw_y1 = vstop - FB_Y0;
    hw.diw_x0 = (R(0x8e) & 0xff) * 2 - 2 * FB_X0; hw.diw_x1 = ((R(0x90) & 0xff) | 0x100) * 2 - 2 * FB_X0;
    if (hw.diw_y0 < 0) hw.diw_y0 = 0;
    if (hw.diw_y1 > FB_H) hw.diw_y1 = FB_H;
    if (hw.diw_x0 < 0) hw.diw_x0 = 0;
    if (hw.diw_x1 > FB_W) hw.diw_x1 = FB_W;
}

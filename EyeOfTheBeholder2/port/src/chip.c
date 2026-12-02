/* Custom chips (Agnus/Paula parts), copper, blitter, CIAs, beam timing.
   Everything is driven by the CPU cycle counter: chip_catchup(t) brings the
   copper, display, CIAs and blitter up to cycle t. */
#include <stdlib.h>
#include <string.h>
#include "amiga.h"

Hw hw;
volatile int irq_dirty;

static uint64_t chip_t;            /* chip state is valid up to this cycle */
static uint64_t frame_base;        /* cycle at which the current frame (line 0) started */
static int in_catchup;

/* ---------------- copper ---------------- */
enum { COP_RUN, COP_STOP };
static uint32_t cop_pc;
static int cop_state;
static uint64_t cop_t;             /* cycle of the next copper action */
static uint32_t cop1lc, cop2lc;
static int cop_danger;

static void reg_write(uint16_t r, uint16_t v, int copper);
static uint32_t dbg_coplog = 0xffffffff;

static inline uint32_t line_of(uint64_t t) { return (uint32_t)((t - frame_base) / CYC_PER_LINE); }
static inline uint32_t cck_of(uint64_t t) { return (uint32_t)((t - frame_base) % CYC_PER_LINE) / 2; }
static inline uint64_t time_of(uint32_t line, uint32_t cck) { return frame_base + (uint64_t)line * CYC_PER_LINE + cck * 2u; }

static int cop_cmp(uint32_t line, uint32_t cck, uint16_t w1, uint16_t w2)
{
    uint32_t vm = ((w2 >> 8) & 0x7f) | 0x80, hm = w2 & 0xfe;
    uint32_t v = line & 0xff, vp = w1 >> 8, hp = w1 & 0xfe;
    if ((v & vm) != (vp & vm)) return (v & vm) > (vp & vm);
    return (cck & hm) >= (hp & hm);
}

/* earliest cycle >= t at which the WAIT (w1,w2) is satisfied in this frame, or 0 if never */
static uint64_t cop_find(uint64_t t, uint16_t w1, uint16_t w2)
{
    uint32_t line = line_of(t), cck = cck_of(t);
    uint32_t vm = ((w2 >> 8) & 0x7f) | 0x80, vp = w1 >> 8;
    for (; line < LINES; line++, cck = 0) {
        uint32_t v = line & 0xff;
        if ((v & vm) > (vp & vm)) return time_of(line, cck);
        if ((v & vm) < (vp & vm)) continue;
        for (uint32_t h = cck; h < CCK_PER_LINE; h++)
            if (cop_cmp(line, h, w1, w2)) return time_of(line, h);
    }
    return 0;
}

static void copper_step(void)
{
    uint16_t w1 = dma_rw(cop_pc), w2 = dma_rw(cop_pc + 2);
    cop_pc += 4;
    if (!(w1 & 1)) {                                      /* MOVE */
        uint16_t r = w1 & 0x1fe;
        if (r < 0x40 || (r < 0x80 && !cop_danger)) {
            if (dbg) fprintf(stderr, "copper: illegal move to $%03x at $%06x, stopped\n", r, cop_pc - 4);
            cop_state = COP_STOP; return;
        }
        cop_t += 8;
        if (dbg_coplog == hw.frames && r < 0x180) fprintf(stderr, "cop line %u cck %u: $%03x = %04x\n", line_of(chip_t), cck_of(chip_t), r, w2);
        reg_write(r, w2, 1);
        return;
    }
    if (!(w2 & 1)) {                                      /* WAIT */
        uint64_t from = chip_t + 8;        /* compared once both words are fetched (2 CCK each) */
        if (!(w2 & 0x8000) && hw.blit_busy && hw.blit_end > from) from = hw.blit_end;
        if (w1 == 0xffff && w2 == 0xfffe) { cop_state = COP_STOP; return; }
        uint64_t s = cop_find(from, w1, w2);
        if (!s) { cop_state = COP_STOP; return; }         /* not this frame */
        cop_t = s + 2;
        return;
    }
    /* SKIP */
    cop_t += 8;
    if ((w2 & 0x8000 || !hw.blit_busy) && cop_cmp(line_of(chip_t), cck_of(chip_t), w1, w2)) cop_pc += 4;
}

/* ---------------- CIAs ---------------- */
static void cia_irq(int n)
{
    Cia *c = &hw.cia[n];
    if (c->icr & c->icr_mask & 0x1f) { hw.intreq |= n ? 0x2000 : 0x0008; irq_dirty = 1; }
}

static void cia_update(int n, uint64_t t)
{
    Cia *c = &hw.cia[n];
    uint64_t e0 = c->last / 10, e1 = t / 10;
    c->last = t;
    uint64_t ticks = e1 - e0;
    if (!ticks) return;
    int ta_unders = 0;
    if (c->cra & 1) {
        uint64_t left = ticks;
        while (left) {
            uint32_t v = c->ta ? c->ta : 0x10000;
            if (left < v) { c->ta = (uint16_t)(v - left); break; }
            left -= v;
            c->ta = c->ta_latch;
            c->icr |= 1; ta_unders++;
            if (c->cra & 8) { c->cra &= ~1; break; }
            if (!c->ta_latch && left > 0x10000) left %= 0x10000;
        }
    }
    if (c->crb & 1) {
        uint64_t left = (c->crb & 0x60) == 0x40 ? (uint64_t)ta_unders : (c->crb & 0x60) == 0 ? ticks : 0;
        while (left) {
            uint32_t v = c->tb ? c->tb : 0x10000;
            if (left < v) { c->tb = (uint16_t)(v - left); break; }
            left -= v;
            c->tb = c->tb_latch;
            c->icr |= 2;
            if (c->crb & 8) { c->crb &= ~1; break; }
        }
    }
    cia_irq(n);
}

static uint64_t cia_next(int n)
{
    Cia *c = &hw.cia[n];
    uint64_t best = UINT64_MAX;
    if ((c->cra & 1) && (c->icr_mask & 1)) { uint64_t e = (c->last / 10 + (c->ta ? c->ta : 0x10000)) * 10; if (e < best) best = e; }
    if ((c->crb & 1) && (c->icr_mask & 2) && !(c->crb & 0x60)) { uint64_t e = (c->last / 10 + (c->tb ? c->tb : 0x10000)) * 10; if (e < best) best = e; }
    return best;
}

static uint8_t cia_read(int n, int reg)
{
    Cia *c = &hw.cia[n];
    cia_update(n, chip_t);
    switch (reg) {
    case 0:
        if (n == 0) {
            uint8_t in = 0xff;
            if (hw.lmb) in &= ~0x40;
            if (hw.joy_fire) in &= ~0x80;
            return (uint8_t)((c->pra & c->ddra) | (in & ~c->ddra));
        }
        return (uint8_t)((c->pra & c->ddra) | (0xff & ~c->ddra));
    case 1: return (uint8_t)((c->prb & c->ddrb) | (0xff & ~c->ddrb));
    case 2: return c->ddra;
    case 3: return c->ddrb;
    case 4: return (uint8_t)c->ta;
    case 5: return c->ta >> 8;
    case 6: return (uint8_t)c->tb;
    case 7: return c->tb >> 8;
    case 8: { uint32_t v = c->tod_latched ? c->tod_latch : c->tod; c->tod_latched = 0; return (uint8_t)v; }
    case 9: return (uint8_t)((c->tod_latched ? c->tod_latch : c->tod) >> 8);
    case 10: c->tod_latched = 1; c->tod_latch = c->tod; return (uint8_t)(c->tod >> 16);
    case 12: return c->sdr;
    case 13: { uint8_t v = c->icr; c->icr = 0; return (uint8_t)(v | ((v & c->icr_mask & 0x1f) ? 0x80 : 0)); }
    case 14: return c->cra & ~0x10;
    case 15: return c->crb & ~0x10;
    }
    return 0xff;
}

static void cia_write(int n, int reg, uint8_t v)
{
    Cia *c = &hw.cia[n];
    cia_update(n, chip_t);
    switch (reg) {
    case 0: c->pra = v; if (n == 0) audio_led_filter = !(v & 2); break;
    case 1: c->prb = v; break;
    case 2: c->ddra = v; break;
    case 3: c->ddrb = v; break;
    case 4: c->ta_latch = (c->ta_latch & 0xff00) | v; break;
    case 5: c->ta_latch = (uint16_t)((c->ta_latch & 0xff) | v << 8);
            if (!(c->cra & 1)) c->ta = c->ta_latch;
            if (c->cra & 8) { c->ta = c->ta_latch; c->cra |= 1; }
            break;
    case 6: c->tb_latch = (c->tb_latch & 0xff00) | v; break;
    case 7: c->tb_latch = (uint16_t)((c->tb_latch & 0xff) | v << 8);
            if (!(c->crb & 1)) c->tb = c->tb_latch;
            if (c->crb & 8) { c->tb = c->tb_latch; c->crb |= 1; }
            break;
    case 8: c->tod = (c->tod & 0xffff00) | v; break;
    case 9: c->tod = (c->tod & 0xff00ff) | (uint32_t)v << 8; break;
    case 10: c->tod = (c->tod & 0x00ffff) | (uint32_t)v << 16; break;
    case 12: c->sdr = v; break;
    case 13: if (v & 0x80) c->icr_mask |= v & 0x1f; else c->icr_mask &= ~v; cia_irq(n); break;
    case 14: if (dbg && n == 0) fprintf(stderr, "f%u CIA-A CRA = %02x\n", hw.frames, v);
             if (n == 0 && ((c->cra ^ v) & 0x40) && !(v & 0x40) && hw.kbd_wait_ack) {   /* keyboard handshake done */
                 hw.kbd_wait_ack = 0;
                 /* the keyboard sends the next code a little later, after the handler has read the ICR */
                 if (hw.kbd_next < chip_t + CYC_PER_LINE * 8) hw.kbd_next = chip_t + CYC_PER_LINE * 8;
             }
             if (v & 0x10) c->ta = c->ta_latch;
             c->cra = v & ~0x10; break;
    case 15: if (v & 0x10) c->tb = c->tb_latch;
             c->crb = v & ~0x10; break;
    }
}

/* ---------------- blitter ---------------- */
static uint16_t minterm(uint8_t mt, uint16_t a, uint16_t b, uint16_t c)
{
    uint16_t r = 0;
    if (mt & 0x01) r |= ~a & ~b & ~c;
    if (mt & 0x02) r |= ~a & ~b & c;
    if (mt & 0x04) r |= ~a & b & ~c;
    if (mt & 0x08) r |= ~a & b & c;
    if (mt & 0x10) r |= a & ~b & ~c;
    if (mt & 0x20) r |= a & ~b & c;
    if (mt & 0x40) r |= a & b & ~c;
    if (mt & 0x80) r |= a & b & c;
    return r;
}

static uint32_t bpt[4];               /* A B C D pointers */
static int16_t bmod[4];
static uint16_t bdat[3];               /* A B C data registers */

static void blit_line(void)
{
    /* follows WinUAE's line algorithm */
    uint16_t con0 = hw.reg[0x40 >> 1], con1 = hw.reg[0x42 >> 1];
    int h = hw.reg[0x58 >> 1] >> 6; if (!h) h = 1024;
    int ash = con0 >> 12, bsh = con1 >> 12;
    int sing = con1 & 2, sign = (con1 >> 6) & 1, onedot = 0;
    uint16_t blineb = (uint16_t)((bdat[1] >> bsh) | (bdat[1] << (16 - bsh)));
    uint32_t ap = bpt[0], pc = bpt[2], pd;
    uint16_t afwm = hw.reg[0x44 >> 1];
    for (int i = 0; i < h; i++) {
        bdat[2] = dma_rw(pc);
        uint16_t a = (uint16_t)((bdat[0] & afwm) >> ash);
        uint16_t b = (blineb & 1) ? 0xffff : 0;
        uint16_t d = minterm(con0 & 0xff, a, b, bdat[2]);
        pd = pc;
        if (!sing || !onedot) dma_ww(pd, d);
        onedot = 1;
        /* step */
        #define INCX() do { if (++ash == 16) { ash = 0; pc += 2; } } while (0)
        #define DECX() do { if (ash-- == 0) { ash = 15; pc -= 2; } } while (0)
        #define INCY() do { pc += bmod[2]; onedot = 0; } while (0)
        #define DECY() do { pc -= bmod[2]; onedot = 0; } while (0)
        /* HRM: SUD (bit 4) = the "sometimes" step is up/down, so Y is the minor axis (stepped when
           the error term is positive, SUL = up) and X the major axis (AUL = left); SUD clear is
           the other way round. (Was swapped: steep lines came out as horizontal streaks.) */
        if (!sign) {
            if (con1 & 0x10) { if (con1 & 8) DECY(); else INCY(); }
            else { if (con1 & 8) DECX(); else INCX(); }
            ap += (uint32_t)(int32_t)bmod[0];
        } else ap += (uint32_t)(int32_t)bmod[1];
        if (con1 & 0x10) { if (con1 & 4) DECX(); else INCX(); }
        else { if (con1 & 4) DECY(); else INCY(); }
        sign = (int16_t)ap < 0;
        blineb = (uint16_t)((blineb << 1) | (blineb >> 15));
    }
    hw.reg[0x40 >> 1] = (uint16_t)((con0 & 0x0fff) | ash << 12);
    hw.reg[0x42 >> 1] = (uint16_t)((con1 & ~0x40) | sign << 6);
    bpt[0] = ap; bpt[2] = pc; bpt[3] = pc;
    hw.blit_end = chip_t + (uint64_t)h * 8;
}

static void blit_area(void)
{
    uint16_t con0 = hw.reg[0x40 >> 1], con1 = hw.reg[0x42 >> 1];
    int h = hw.reg[0x58 >> 1] >> 6, w = hw.reg[0x58 >> 1] & 63;
    if (!h) h = 1024;
    if (!w) w = 64;
    int ash = con0 >> 12, bsh = con1 >> 12, desc = con1 & 2;
    int useA = con0 & 0x800, useB = con0 & 0x400, useC = con0 & 0x200, useD = con0 & 0x100;
    int step = desc ? -2 : 2;
    uint32_t pa = bpt[0], pb = bpt[1], pc = bpt[2], pd = bpt[3];
    uint16_t aold = 0, bold = 0, zero = 1;
    uint16_t fwm = hw.reg[0x44 >> 1], lwm = hw.reg[0x46 >> 1];
    int fill = con1 & 0x18;
    for (int y = 0; y < h; y++) {
        int fc = (con1 >> 2) & 1;
        for (int x = 0; x < w; x++) {
            if (useA) { bdat[0] = dma_rw(pa); pa += step; }
            if (useB) { bdat[1] = dma_rw(pb); pb += step; }
            if (useC) { bdat[2] = dma_rw(pc); pc += step; }
            uint16_t am = bdat[0], b = bdat[1];
            if (x == 0) am &= fwm;
            if (x == w - 1) am &= lwm;
            uint16_t as, bs;
            if (!desc) {
                as = (uint16_t)((((uint32_t)aold << 16) | am) >> ash);
                bs = (uint16_t)((((uint32_t)bold << 16) | b) >> bsh);
            } else {
                as = (uint16_t)((((uint32_t)am << 16) | aold) >> (16 - ash));
                bs = (uint16_t)((((uint32_t)b << 16) | bold) >> (16 - bsh));
            }
            aold = am; bold = b;
            uint16_t d = minterm(con0 & 0xff, as, bs, bdat[2]);
            if (fill) {
                uint16_t o = 0;
                for (int i = 0; i < 16; i++) {
                    int db = d >> i & 1;
                    if (con1 & 0x08) { if (db ^ fc) o |= 1 << i; fc ^= db; }   /* inclusive */
                    else { fc ^= db; if (fc) o |= 1 << i; }                     /* exclusive */
                }
                d = o;
            }
            if (d) zero = 0;
            if (useD) { dma_ww(pd, d); pd += step; }
        }
        if (useA) pa += desc ? -bmod[0] : bmod[0];
        if (useB) pb += desc ? -bmod[1] : bmod[1];
        if (useC) pc += desc ? -bmod[2] : bmod[2];
        if (useD) pd += desc ? -bmod[3] : bmod[3];
    }
    bpt[0] = pa; bpt[1] = pb; bpt[2] = pc; bpt[3] = pd;
    hw.blit_busy = 1;
    if (zero) hw.dmacon |= 0x2000; else hw.dmacon &= ~0x2000;
    int nch = !!useA + !!useB + !!useC + !!useD;
    if (nch < 2) nch = 2;
    hw.blit_end = chip_t + (uint64_t)w * h * nch * 2 + 8;
}

static void blit_start(void)
{
    if (hw.reg[0x42 >> 1] & 1) blit_line(); else blit_area();
    hw.blit_busy = 1;
    hw.dmacon |= 0x4000;
    if (hw.reg[0x42 >> 1] & 1) hw.dmacon &= ~0x2000;
}

static void blit_check(uint64_t t)
{
    if (hw.blit_busy && t >= hw.blit_end) {
        hw.blit_busy = 0;
        hw.dmacon &= ~0x4000;
        hw.intreq |= 0x0040;
        irq_dirty = 1;
    }
}

/* ---------------- frame / events ---------------- */
static uint32_t fb_out_frames;
extern uint32_t fb_out[FB_W * FB_H];
uint32_t fb_out[FB_W * FB_H];

static void end_of_frame(void)
{
    disp_render_to(LINES, 0);
    memcpy(fb_out, hw.fb, sizeof fb_out);
    fb_out_frames++;
    frame_base += CYC_PER_FRAME;
    hw.frames++;
    disp_new_frame();
    /* vertical blank: copper restarts from COP1LC, VERTB interrupt, CIA-A TOD tick */
    cop_pc = cop1lc; cop_state = COP_RUN; cop_t = frame_base + 2;
    if (getenv("EOB_COPDUMP") && hw.frames == (uint32_t)atoi(getenv("EOB_COPDUMP"))) {
        uint32_t p = cop1lc;
        fprintf(stderr, "copper list at $%06x:\n", p);
        for (int i = 0; i < 400; i++, p += 4) {
            uint16_t w1 = dma_rw(p), w2 = dma_rw(p + 2);
            fprintf(stderr, "  %06x: %04x %04x", p, w1, w2);
            if (!(w1 & 1)) fprintf(stderr, "  move $%03x\n", w1 & 0x1fe); else fprintf(stderr, "  %s\n", w2 & 1 ? "skip" : "wait");
            if (w1 == 0xffff && w2 == 0xfffe) break;
        }
    }
    hw.intreq |= 0x0020;
    hw.cia[0].tod = (hw.cia[0].tod + 1) & 0xffffff;
    irq_dirty = 1;
    kbd_frame();
    frame_done();
}

static int copper_on(void) { return (hw.dmacon & 0x0280) == 0x0280; }

void chip_catchup(uint64_t t)
{
    if (in_catchup) return;
    in_catchup = 1;
    while (chip_t < t) {
        uint64_t fend = frame_base + CYC_PER_FRAME;
        uint64_t stop = t < fend ? t : fend;
        if (cop_state == COP_RUN && copper_on()) {
            if (cop_t < chip_t) cop_t = chip_t;
            if (cop_t < stop) stop = cop_t;
        }
        if (hw.blit_busy && hw.blit_end < stop && hw.blit_end > chip_t) stop = hw.blit_end;
        if (stop > chip_t) {
            disp_render_to(line_of(stop), cck_of(stop));
            chip_t = stop;
        }
        blit_check(chip_t);
        if (chip_t >= fend) { end_of_frame(); continue; }
        if (cop_state == COP_RUN && copper_on() && cop_t <= chip_t) copper_step();
    }
    blit_check(t);
    cia_update(0, t); cia_update(1, t);
    audio_advance();
    /* CIA-B TOD counts lines: approximate */
    hw.cia[1].tod = (uint32_t)(((t - 0) / CYC_PER_LINE) & 0xffffff);
    /* keyboard: one key at a time over the CIA-A serial port */
    if (hw.kbd_qh != hw.kbd_qt && t >= hw.kbd_next && !hw.kbd_wait_ack) {
        uint8_t k = hw.kbd_q[hw.kbd_qh++ & 63];
        hw.cia[0].sdr = (uint8_t)~((k << 1) | (k >> 7));
        hw.cia[0].icr |= 0x08;
        cia_irq(0);
        hw.kbd_next = t + CYC_PER_LINE * 20;
        hw.kbd_wait_ack = 1;
        if (dbg) fprintf(stderr, "f%u key %02x delivered\n", hw.frames, k);
    }
    if (hw.kbd_wait_ack && t > hw.kbd_next + CYC_PER_FRAME * 10) hw.kbd_wait_ack = 0;   /* no handshake: carry on */
    in_catchup = 0;
}

uint64_t chip_next_event(void)
{
    uint64_t t = chip_t;
    uint64_t e = frame_base + (uint64_t)(line_of(t) + 1) * CYC_PER_LINE;        /* next line */
    if (cop_state == COP_RUN && copper_on() && cop_t > t && cop_t < e) e = cop_t;
    if (hw.blit_busy && hw.blit_end > t && hw.blit_end < e) e = hw.blit_end;
    for (int n = 0; n < 2; n++) { uint64_t c = cia_next(n); if (c > t && c < e) e = c; }
    return e;
}

int chip_irq_level(void)
{
    uint16_t act = hw.intena & hw.intreq & 0x3fff;
    if (!(hw.intena & 0x4000) || !act) return 0;
    if (act & 0x2000) return 6;
    if (act & 0x1800) return 5;
    if (act & 0x0780) return 4;
    if (act & 0x0070) return 3;
    if (act & 0x0008) return 2;
    return 1;
}

void chip_reset(void)
{
    memset(&hw, 0, sizeof hw);
    chip_t = 0; frame_base = 0;
    cop_state = COP_STOP;
    if (getenv("EOB_COPLOG")) dbg_coplog = (uint32_t)atoi(getenv("EOB_COPLOG"));
    hw.cia[0].icr_mask = 0; hw.cia[1].icr_mask = 0;
    hw.cia[0].ta_latch = hw.cia[0].tb_latch = hw.cia[1].ta_latch = hw.cia[1].tb_latch = 0xffff;
    disp_reset();
}

/* ---------------- register access ---------------- */
static uint16_t joydat(int up, int down, int left, int right)
{
    int b1 = right, b9 = left;
    int b0 = down ^ right, b8 = up ^ left;
    return (uint16_t)(b9 << 9 | b8 << 8 | b1 << 1 | b0);
}

uint16_t chip_rw(uint32_t a)
{
    a &= 0xffffff;
    if ((a & 0xfff000) == 0xdff000) {
        chip_catchup(cyc_now());
        uint32_t line = line_of(chip_t), cck = cck_of(chip_t);
        switch (a & 0x1fe) {
        case 0x002: return (uint16_t)(hw.dmacon & 0x7fff);
        case 0x004: return (uint16_t)((line >> 8) & 1);
        case 0x006: return (uint16_t)((line & 0xff) << 8 | (cck & 0xff));
        case 0x00a: return (uint16_t)(hw.mouse_y << 8 | hw.mouse_x);
        case 0x00c: return joydat(hw.joy_up, hw.joy_down, hw.joy_left, hw.joy_right);
        case 0x00e: { uint16_t v = disp_clxdat_read(); return v; }
        case 0x010: return hw.adkcon;
        case 0x012: case 0x014: return 0;
        case 0x016: { uint16_t v = 0xff00; if (hw.joy_fire2) v &= ~0x4000; if (hw.rmb) v &= ~0x0400; return v; }
        case 0x018: return 0x3000;
        case 0x01a: return 0;
        case 0x01c: return hw.intena;
        case 0x01e: return hw.intreq;
        case 0x07c: return 0xffff;                     /* DENISEID: OCS Denise (no AGA/ECS) */
        default:
            if (dbg > 1) fprintf(stderr, "read of write-only custom reg $%03x\n", a & 0x1fe);
            return 0;
        }
    }
    if ((a & 0xe00000) == 0xa00000 || (a & 0xff0000) == 0xbf0000) {
        uint8_t hi = chip_rb(a), lo = chip_rb(a + 1);
        return (uint16_t)(hi << 8 | lo);
    }
    return 0;
}

uint8_t chip_rb(uint32_t a)
{
    a &= 0xffffff;
    if ((a & 0xfff000) == 0xdff000) { uint16_t v = chip_rw(a & ~1u); return (a & 1) ? (uint8_t)v : (uint8_t)(v >> 8); }
    if ((a & 0xff0000) == 0xbf0000) {
        chip_catchup(cyc_now());
        int reg = (a >> 8) & 15;
        if (a & 1) return cia_read(0, reg);               /* CIA-A: odd addresses */
        return cia_read(1, reg);                           /* CIA-B: even addresses */
    }
    return 0xff;
}

static void reg_write(uint16_t r, uint16_t v, int copper)
{
    (void)copper;
    hw.reg[r >> 1] = v;
    switch (r) {
    case 0x020: case 0x022: case 0x024: case 0x026: case 0x07e:
        if (dbg) fprintf(stderr, "disk register $%03x = %04x (ignored)\n", r, v); break;
    case 0x02e: cop_danger = v & 2; break;
    case 0x036: hw.mouse_x = (uint8_t)v; hw.mouse_y = (uint8_t)(v >> 8); break;
    case 0x040: case 0x042: case 0x044: case 0x046: break;
    case 0x048: bpt[2] = (bpt[2] & 0xffff) | (uint32_t)v << 16; break;
    case 0x04a: bpt[2] = (bpt[2] & 0xffff0000) | (v & 0xfffe); break;
    case 0x04c: bpt[1] = (bpt[1] & 0xffff) | (uint32_t)v << 16; break;
    case 0x04e: bpt[1] = (bpt[1] & 0xffff0000) | (v & 0xfffe); break;
    case 0x050: bpt[0] = (bpt[0] & 0xffff) | (uint32_t)v << 16; break;
    case 0x052: bpt[0] = (bpt[0] & 0xffff0000) | v; break;   /* line mode: error term keeps bit 0 */
    case 0x054: bpt[3] = (bpt[3] & 0xffff) | (uint32_t)v << 16; break;
    case 0x056: bpt[3] = (bpt[3] & 0xffff0000) | (v & 0xfffe); break;
    case 0x058: blit_start(); irq_dirty = 1; break;
    case 0x060: bmod[2] = (int16_t)(v & 0xfffe); break;
    case 0x062: bmod[1] = (int16_t)v; break;   /* line mode: 4Y; keep bit 0 */
    case 0x064: bmod[0] = (int16_t)v; break;   /* line mode: 4Y-4X */
    case 0x066: bmod[3] = (int16_t)(v & 0xfffe); break;
    case 0x070: bdat[2] = v; break;
    case 0x072: bdat[1] = v; break;
    case 0x074: bdat[0] = v; break;
    case 0x080: cop1lc = (cop1lc & 0xffff) | (uint32_t)(v & 0x1f) << 16; break;
    case 0x082: cop1lc = (cop1lc & 0xffff0000) | (v & 0xfffe); break;
    case 0x084: cop2lc = (cop2lc & 0xffff) | (uint32_t)(v & 0x1f) << 16; break;
    case 0x086: cop2lc = (cop2lc & 0xffff0000) | (v & 0xfffe); break;
    case 0x088: cop_pc = cop1lc; cop_state = COP_RUN; cop_t = chip_t + 4; break;
    case 0x08a: cop_pc = cop2lc; cop_state = COP_RUN; cop_t = chip_t + 4; break;
    case 0x096: {
        uint16_t old = hw.dmacon;
        if (v & 0x8000) hw.dmacon |= v & 0x07ff; else hw.dmacon &= ~(v & 0x07ff);
        audio_dmacon(old, hw.dmacon);
        if ((hw.dmacon & 0x280) == 0x280 && (old & 0x280) != 0x280 && cop_t < chip_t) cop_t = chip_t;
        break; }
    case 0x098: hw.clxcon = v; break;
    case 0x09a: if (v & 0x8000) hw.intena |= v & 0x7fff; else hw.intena &= ~v; irq_dirty = 1; break;
    case 0x09c: if (v & 0x8000) hw.intreq |= v & 0x7fff; else hw.intreq &= ~v;
        cia_irq(0); cia_irq(1);            /* CIA interrupt lines are level triggered */
        irq_dirty = 1; break;
    case 0x09e: if (v & 0x8000) hw.adkcon |= v & 0x7fff; else hw.adkcon &= ~v; break;
    default:
        if (r >= 0x0a0 && r < 0x0e0) audio_write(r, v);
        else if (r >= 0x0e0) disp_reg_written(r, v);
        break;
    }
}

void chip_ww(uint32_t a, uint16_t v)
{
    a &= 0xffffff;
    if ((a & 0xfff000) == 0xdff000) {
        chip_catchup(cyc_now());
        reg_write(a & 0x1fe, v, 0);
        return;
    }
    if ((a & 0xff0000) == 0xbf0000) { chip_wb(a, v >> 8); chip_wb(a + 1, (uint8_t)v); return; }
}

void chip_wb(uint32_t a, uint8_t v)
{
    a &= 0xffffff;
    if ((a & 0xfff000) == 0xdff000) { chip_ww(a & ~1u, (uint16_t)(v << 8 | v)); return; }
    if ((a & 0xff0000) == 0xbf0000) {
        chip_catchup(cyc_now());
        int reg = (a >> 8) & 15;
        if (a & 1) cia_write(0, reg, v); else cia_write(1, reg, v);
        irq_dirty = 1;
    }
}

/* Some screens (the options/passcode screen) only look at the keyboard every ~10 frames,
   so a key is held down for at least KEY_MIN_FRAMES before its release is passed on. */
#define KEY_MIN_FRAMES 12
static uint32_t key_down_frame[128];
static uint8_t key_rel_pending[128];

static void kbd_queue(uint8_t code)
{
    if ((uint8_t)(hw.kbd_qt - hw.kbd_qh) >= 63) return;
    hw.kbd_q[hw.kbd_qt++ & 63] = code;
}

void kbd_press(uint8_t rawkey, int down)
{
    rawkey &= 0x7f;
    if (down) {
        if (key_rel_pending[rawkey]) { key_rel_pending[rawkey] = 0; kbd_queue((uint8_t)(rawkey | 0x80)); }
        key_down_frame[rawkey] = hw.frames;
        kbd_queue(rawkey);
    } else if (hw.frames - key_down_frame[rawkey] < KEY_MIN_FRAMES) key_rel_pending[rawkey] = 1;
    else kbd_queue((uint8_t)(rawkey | 0x80));
}

void kbd_frame(void)
{
    for (int k = 0; k < 128; k++)
        if (key_rel_pending[k] && hw.frames - key_down_frame[k] >= KEY_MIN_FRAMES) { key_rel_pending[k] = 0; kbd_queue((uint8_t)(k | 0x80)); }
}

uint32_t chip_line(void) { return line_of(chip_t); }

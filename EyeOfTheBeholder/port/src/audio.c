/* Paula: 4 DMA sound channels (8-bit signed samples), mixed to 44.1 kHz stereo.
   Channels 0 and 3 are left, 1 and 2 right (the Amiga's hard stereo, softened a
   little by a partial cross-mix). Advanced in step with the CPU cycle counter. */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "amiga.h"

#define PAULA_CLOCK   3546895.0          /* PAL colour clock = CPU clock / 2 */
#define OUT_RATE      44100
#define CLK_PER_OUT   (PAULA_CLOCK / OUT_RATE * audio_speed)
double audio_speed = 1.0;              /* >1 when the frontend runs faster than 50 fps */
int audio_led_filter = 1;              /* CIA-A PRA bit 1 low = power LED on = 3.3 kHz filter on */

/* A500 output stage: fixed 1-pole RC low-pass (~4.9 kHz) then the switchable
   "LED" 2-pole Butterworth (~3.3 kHz). Coefficients for 44.1 kHz. */
typedef struct { double rc, x1, x2, y1, y2; } Filt;
static Filt flt[2];
static double rc_a, bw_b0, bw_b1, bw_b2, bw_a1, bw_a2;
static void filt_init(void)
{
    const double PI = 3.14159265358979323846;
    double w = 2 * PI * 4900.0 / OUT_RATE;
    rc_a = w / (w + 1.0);
    double k = 1.0 / __builtin_tan(PI * 3275.0 / OUT_RATE), q = 1.41421356237;
    double n = 1.0 / (1.0 + q * k + k * k);
    bw_b0 = n; bw_b1 = 2 * n; bw_b2 = n;
    bw_a1 = 2 * (1 - k * k) * n; bw_a2 = (1 - q * k + k * k) * n;
}
static double filt(Filt *f, double x)
{
    f->rc += rc_a * (x - f->rc);
    x = f->rc;
    if (!audio_led_filter) return x;
    double y = bw_b0 * x + bw_b1 * f->x1 + bw_b2 * f->x2 - bw_a1 * f->y1 - bw_a2 * f->y2;
    f->x2 = f->x1; f->x1 = x; f->y2 = f->y1; f->y1 = y;
    return y;
}

typedef struct {
    uint32_t lc;           /* location latch */
    uint16_t len, per, vol;
    uint32_t ptr;          /* current DMA pointer */
    uint32_t left;         /* words left in this block */
    uint16_t word;         /* current data word */
    int      byte;         /* next byte of word to play (0 = high, 2 = need new word) */
    double   count;        /* colour clocks until the next sample */
    int8_t   sample;       /* sample being output */
    int      on;
    int      draining;     /* DMA switched off mid-word: finish the word, then one interrupt */
} Chan;

static Chan ch[4];
static uint64_t last_cycles;
static double out_frac;

/* output ring buffer of interleaved stereo int16, read by the frontend */
#define RING (OUT_RATE)    /* one second */
static int16_t ring[RING * 2];
static unsigned ring_w, ring_r;

static void irq(int c)
{
    hw.intreq |= (uint16_t)(0x0080 << c);
    irq_dirty = 1;
}

static void start_block(Chan *a, int c)
{
    a->ptr = a->lc & 0xffffe;
    a->left = a->len ? a->len : 0x10000;
    a->byte = 2;
    irq(c);                /* Paula interrupts when it has latched a new block */
}

void audio_dmacon(uint16_t old, uint16_t now_)
{
    for (int c = 0; c < 4; c++) {
        int was = (old & 0x200) && (old & (1 << c));
        int is = (now_ & 0x200) && (now_ & (1 << c));
        if (is && !was) {
            Chan *a = &ch[c];
            a->on = 1; a->draining = 0;
            a->count = a->per < 124 ? 124 : a->per;
            start_block(a, c);
        } else if (!is && was) {
            /* Paula keeps playing the word it holds and then interrupts, asking for data
               (manual mode). audio.device stops a channel this way: DMA off, period 1,
               and it replies the request from that interrupt. */
            ch[c].on = 0;
            ch[c].draining = 1;
        }
    }
}

void audio_write(uint16_t reg, uint16_t v)
{
    int c = (reg - 0xa0) >> 4;
    if (c < 0 || c > 3) return;
    Chan *a = &ch[c];
    switch (reg & 0x0e) {
    case 0x0: a->lc = (a->lc & 0xffff) | (uint32_t)v << 16; break;
    case 0x2: a->lc = (a->lc & 0xffff0000) | (v & 0xfffe); break;
    case 0x4: a->len = v; break;
    case 0x6: a->per = v; break;
    case 0x8: a->vol = v & 0x7f; if (a->vol > 64) a->vol = 64; break;
    case 0xa:                  /* AUDxDAT with DMA off: play this word, then interrupt for the next one */
        if (!a->on) { a->word = v; a->byte = 0; a->draining = 1; a->count = a->per ? a->per : 1; }
        break;
    }
}

static void step_channel(Chan *a, int c, double clocks)
{
    if (!a->on && a->draining) {
        a->count -= clocks;
        while (a->count <= 0 && a->draining) {
            if (a->byte >= 2) { a->draining = 0; a->sample = 0; irq(c); break; }
            a->sample = (int8_t)(a->byte == 0 ? a->word >> 8 : a->word & 0xff);
            a->byte++;
            a->count += a->per ? a->per : 1;          /* no DMA: any period, even 1 */
        }
        return;
    }
    if (!a->on) return;
    a->count -= clocks;
    while (a->count <= 0) {
        if (a->byte >= 2) {
            a->word = dma_rw(a->ptr);
            a->ptr += 2;
            a->byte = 0;
            if (--a->left == 0) start_block(a, c), a->byte = 0;
        }
        a->sample = (int8_t)(a->byte == 0 ? a->word >> 8 : a->word & 0xff);
        a->byte++;
        a->count += a->per < 124 ? 124 : a->per;
    }
}

/* bring sound up to the current emulated time */
void audio_advance(void)
{
    uint64_t now = cyc_now();
    if (now <= last_cycles) return;
    double clocks = (double)(now - last_cycles) / 2.0;
    last_cycles = now;
    out_frac += clocks;
    while (out_frac >= CLK_PER_OUT) {
        out_frac -= CLK_PER_OUT;
        for (int c = 0; c < 4; c++) step_channel(&ch[c], c, CLK_PER_OUT);
        int l = ch[0].sample * ch[0].vol + ch[3].sample * ch[3].vol;
        int r = ch[1].sample * ch[1].vol + ch[2].sample * ch[2].vol;
        if (!rc_a) filt_init();
        int ml = l + r / 4, mr = r + l / 4;               /* partial cross-mix: easier on headphones */
        ml = (int)filt(&flt[0], ml); mr = (int)filt(&flt[1], mr);
        ml = ml * 3 / 2; mr = mr * 3 / 2;
        if (ml > 32767) ml = 32767; if (ml < -32768) ml = -32768;
        if (mr > 32767) mr = 32767; if (mr < -32768) mr = -32768;
        if (ring_w - ring_r < RING) {
            ring[(ring_w % RING) * 2] = (int16_t)ml;
            ring[(ring_w % RING) * 2 + 1] = (int16_t)mr;
            ring_w++;
        }
    }
}

/* frontend: take up to max stereo frames; returns frames copied */
unsigned audio_take(int16_t *dst, unsigned max)
{
    unsigned n = 0;
    while (n < max && ring_r != ring_w) {
        dst[n * 2] = ring[(ring_r % RING) * 2];
        dst[n * 2 + 1] = ring[(ring_r % RING) * 2 + 1];
        ring_r++; n++;
    }
    return n;
}

void audio_discard(void) { ring_r = ring_w; }

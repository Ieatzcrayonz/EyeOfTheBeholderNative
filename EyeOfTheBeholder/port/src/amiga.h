/* Eye of the Beholder native port: Amiga OCS machine model (A500, PAL).
   CPU = Musashi 68000. Chip state is advanced lazily ("catch-up") to the
   CPU's cycle counter whenever the CPU touches hardware, and at events. */
#ifndef RNT_AMIGA_H
#define RNT_AMIGA_H
#include <stdint.h>
#include <stdio.h>

#define MEM_SIZE        0x1000000u     /* whole 24-bit space: 1 MB chip (BaseMem), Kickstart at $FC0000, slave + resload stub at $200000 */
#define CHIP_MASK       0x0fffffu      /* DMA address range (1 MB chip) */
#define CYC_PER_LINE    454u           /* 68000 cycles per PAL line (227 colour clocks) */
#define CCK_PER_LINE    227u
#define LINES           313u
#define CYC_PER_FRAME   (CYC_PER_LINE * LINES)

/* output frame buffer: hires pixels (2 per lores pixel) */
#define FB_X0           0x5c           /* first lores hpos shown */
#define FB_W            736            /* hires pixels = 368 lores */
#define FB_Y0           0x1a           /* first line shown */
#define FB_H            286

extern uint8_t mem[MEM_SIZE + 16];
extern uint64_t now;                   /* CPU cycles since power on (exact, see cyc_now()) */
uint64_t cyc_now(void);                /* current cycle including the running Musashi slice */

typedef struct {
    uint8_t pra, prb, ddra, ddrb;
    uint16_t ta, tb, ta_latch, tb_latch;
    uint8_t cra, crb, icr, icr_mask, sdr;
    uint32_t tod, tod_latch, tod_alarm;
    int tod_latched, tod_stopped;
    uint64_t last;                     /* cycle of last timer update (E clock = cycle/10) */
} Cia;

typedef struct {
    uint16_t reg[256];
    uint16_t dmacon, intena, intreq, adkcon, clxcon, clxdat;
    Cia cia[2];
    uint32_t frames;
    /* input */
    uint8_t mouse_x, mouse_y, lmb, rmb;
    uint8_t joy_up, joy_down, joy_left, joy_right, joy_fire, joy_fire2;
    uint8_t kbd_q[64]; uint8_t kbd_qh, kbd_qt; uint64_t kbd_next; int kbd_wait_ack;
    /* blitter */
    uint64_t blit_end; int blit_busy;
    /* displayed picture */
    uint32_t fb[FB_W * FB_H];
    int diw_y0, diw_y1, diw_x0, diw_x1;  /* last display window, in fb pixels */
    int act_y0, act_y1;                  /* lines that showed bitplanes last frame (fb lines), 0/0 = none */
} Hw;
extern Hw hw;

void chip_reset(void);
uint16_t chip_rw(uint32_t a);
uint8_t  chip_rb(uint32_t a);
void chip_ww(uint32_t a, uint16_t v);
void chip_wb(uint32_t a, uint8_t v);
void chip_catchup(uint64_t t);         /* run copper/display/blitter/CIAs up to cycle t */
uint64_t chip_next_event(void);        /* cycle of the next scheduled event */
int  chip_irq_level(void);
void kbd_press(uint8_t rawkey, int down);
void kbd_frame(void);
void frame_done(void);                 /* main.c: called at each vertical blank */
extern volatile int irq_dirty;

/* display.c */
void disp_reset(void);
void disp_render_to(uint32_t line, uint32_t cck);   /* render the current frame up to this beam pos */
void disp_new_frame(void);
void disp_reg_written(uint16_t reg, uint16_t v);
void disp_sprite_ptr_written(int n);
uint16_t disp_clxdat_read(void);

/* audio.c */
void audio_write(uint16_t reg, uint16_t v);
void audio_dmacon(uint16_t old, uint16_t now_);
void audio_advance(void);
unsigned audio_take(int16_t *dst, unsigned max);
extern double audio_speed;
extern int audio_led_filter;

/* memory helpers (CPU view) */
static inline uint16_t mrw(uint32_t a) { a &= 0xfffffe; return a < MEM_SIZE ? (uint16_t)(mem[a] << 8 | mem[a + 1]) : 0; }
static inline void mww(uint32_t a, uint16_t v) { a &= 0xfffffe; if (a < MEM_SIZE) { mem[a] = v >> 8; mem[a + 1] = (uint8_t)v; } }
static inline uint32_t mrl(uint32_t a) { return (uint32_t)mrw(a) << 16 | mrw(a + 2); }
static inline void mwl(uint32_t a, uint32_t v) { mww(a, v >> 16); mww(a + 2, (uint16_t)v); }
/* chip DMA view */
static inline uint16_t dma_rw(uint32_t a) { a &= CHIP_MASK & ~1u; return (uint16_t)(mem[a] << 8 | mem[a + 1]); }
static inline void dma_ww(uint32_t a, uint16_t v) { a &= CHIP_MASK & ~1u; mem[a] = v >> 8; mem[a + 1] = (uint8_t)v; }

extern int dbg;                        /* RNT_DEBUG level */
#endif

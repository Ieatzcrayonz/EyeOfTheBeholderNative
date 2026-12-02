/* Eye of the Beholder II native port: boot (replaces WHDLoad), resload services,
   Musashi glue and the main loop.

   The game runs on AmigaOS: CFou/Wepl's WHDLoad slave (v1.1) boots a patched
   Kickstart 3.1 (kick40068.A1200) on a 68EC020 and serves files through
   WHDLoad's resload calls. WHDLoad would load the Kickstart into ws_ExpMem
   and relocate it with a .RTB table; we set ws_ExpMem = $F80000, the ROM's
   own address, so no relocation is needed. The slave puts 512K fast RAM at
   ExpMem+$80000 ($1000000, beyond the 24-bit bus); one instruction of the
   slave is changed so it goes at ExpMem-$80000 = $F00000 instead. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & S_IFMT) == S_IFDIR)
#endif
#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#endif
#include "amiga.h"
#include "fe.h"
#include "cheats.h"
#include "../ref/musashi/m68k.h"

uint8_t mem[MEM_SIZE + 16];
uint64_t now;
int dbg;
static uint64_t slice_base;
static int in_exec;
static int frame_flag;
extern uint32_t fb_out[FB_W * FB_H];

uint64_t cyc_now(void) { return in_exec ? slice_base + (uint64_t)m68k_cycles_run() : now; }

/* ---------------- memory interface for Musashi ----------------
   $DFF000-$DFFFFF custom chips, $A00000-$BFFFFF CIAs, everything else is RAM
   (chip RAM 0-$FFFFF, Kickstart at $FC0000, slave and resload stub at $200000). */
static inline void irq_check(void) { if (irq_dirty && in_exec) m68k_end_timeslice(); }
static inline int is_io(unsigned a) { return (a & 0xfff000) == 0xdff000 || (a & 0xe00000) == 0xa00000; }
/* debug: EOB_WATCH=lo,hi prints every CPU write into [lo,hi) */
static unsigned watch_lo, watch_hi;
static void watch(unsigned a, unsigned v, int sz)
{
    if (a >= watch_lo && a < watch_hi)
        fprintf(stderr, "f%u write%d $%06x = %x  pc %06x\n", hw.frames, sz, a, v, m68k_get_reg(NULL, M68K_REG_PPC));
}

unsigned int m68k_read_memory_8(unsigned int a)
{
    a &= 0xffffff;
    if (!is_io(a)) return mem[a];
    return chip_rb(a);
}
unsigned int m68k_read_memory_16(unsigned int a)
{
    a &= 0xffffff;
    if (!is_io(a)) return (unsigned)(mem[a] << 8 | mem[a + 1]);
    unsigned v = chip_rw(a);
    irq_check();
    return v;
}
unsigned int m68k_read_memory_32(unsigned int a) { return m68k_read_memory_16(a) << 16 | m68k_read_memory_16(a + 2); }
void m68k_write_memory_8(unsigned int a, unsigned int v)
{
    a &= 0xffffff;
    if (watch_hi) watch(a, v, 1);
    if (!is_io(a)) { mem[a] = (uint8_t)v; return; }
    chip_wb(a, (uint8_t)v); irq_check();
}
void m68k_write_memory_16(unsigned int a, unsigned int v)
{
    a &= 0xffffff;
    if (watch_hi) watch(a, v, 2);
    if (!is_io(a)) { mem[a] = (uint8_t)(v >> 8); mem[a + 1] = (uint8_t)v; return; }
    chip_ww(a, (uint16_t)v); irq_check();
}
void m68k_write_memory_32(unsigned int a, unsigned int v) { m68k_write_memory_16(a, v >> 16); m68k_write_memory_16(a + 2, v & 0xffff); }
unsigned int m68k_read_disassembler_16(unsigned int a) { return mrw(a); }
unsigned int m68k_read_disassembler_32(unsigned int a) { return mrl(a); }

/* ---------------- files ---------------- */
static const char *base_path = "";
static char data_dir[1100];            /* <exe dir>/Data/  (the slave's ws_CurrentDir "data") */

static uint8_t *load_file(const char *name, size_t *len)
{
    char p[1200];
    snprintf(p, sizeof p, "%s%s", base_path, name);
    FILE *f = fopen(p, "rb");
    if (!f) f = fopen(name, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *b = malloc((size_t)n + 16);
    if (fread(b, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(b); return NULL; }
    fclose(f);
    if (len) *len = (size_t)n;
    return b;
}

static void get_name(uint32_t a, char *n, int max)
{
    int i;
    for (i = 0; i < max - 1; i++) { n[i] = (char)mem[(a + i) & 0xffffff]; if (!n[i]) break; }
    n[i] = 0;
}
static void host_path(const char *name, char *p, size_t n)
{
    snprintf(p, n, "%s%s", data_dir, name);
    for (char *c = p + strlen(data_dir); *c; c++) if (*c == ':') *c = '/';   /* Amiga "vol:" only, not the host drive letter */
}

/* ---------------- hooks ----------------
   The resload jump table entries are line-A opcodes ($A0nn); the instruction
   hook catches them before Musashi executes them. */
#define SLAVE    0x200000u            /* slave code hunk (position independent) */
#define RESLOAD  0x210000u            /* resload jump table: entry at RESLOAD + offset */
#define SCRATCH  0x211000u            /* small data area answered by Control tags (time) */
#define KICK     0xf80000u            /* = ws_ExpMem: the Kickstart's own address */
#define KICKSIZE 0x80000u
#define FASTMEM  0xf00000u            /* 512K fast RAM (slave patched, see top) */
enum { HK_RESLOAD = 0x10 };
#define GETMSG_RTS 0xffffffffu        /* (EOB1/KS 1.3 hook, unused so far) */

static uint32_t pop32(void)
{
    uint32_t sp = m68k_get_reg(NULL, M68K_REG_A7);
    uint32_t v = mrl(sp);
    m68k_set_reg(M68K_REG_A7, sp + 4);
    return v;
}
static uint32_t R(int r) { return m68k_get_reg(NULL, (m68k_register_t)r); }
static void SET(int r, uint32_t v) { m68k_set_reg((m68k_register_t)r, v); }

/* resload_PatchSeg: patch offsets count through the program's hunks as if
   they were loaded one after another (seglist: BPTR chain, size long at -4
   includes the 8 header bytes, data starts after the next pointer) */
static uint32_t seg_list;
static uint32_t seg_addr(uint32_t off)
{
    for (uint32_t s = seg_list; s; s = mrl(s << 2) ) {
        uint32_t a = s << 2, size = mrl(a - 4) - 8;
        if (off < size) return a + 4 + off;
        off -= size;
    }
    fprintf(stderr, "PatchSeg: offset beyond the program\n");
    return 0;
}
static void rl_patch_common(int segmode);
static void rl_patch(void) { rl_patch_common(0); }
static void rl_patchseg(void) { seg_list = R(M68K_REG_A1) & 0x3fffff; rl_patch_common(1); }   /* BPTR: <<2 gives 24 bits */
static void rl_patch_common(int segmode)
{
    /* resload_Patch: a0 = patch list, a1 = base (PatchSeg: a1 = seglist BPTR) */
    uint32_t pl = R(M68K_REG_A0) & 0xffffff, base = segmode ? 0 : R(M68K_REG_A1) & 0xffffff, p = pl;
    if (dbg) fprintf(stderr, "f%u %s list $%06x %s $%06x%c", hw.frames, segmode ? "PatchSeg" : "Patch", pl, segmode ? "seglist" : "base", segmode ? seg_list << 2 : base, 10);
    for (;;) {
        uint16_t cmd = mrw(p); p += 2;
        if (!cmd) break;
        int op = cmd & 0x3fff;
        uint32_t ad;
        if (cmd & 0x8000) { ad = mrw(p); p += 2; } else { ad = mrl(p); p += 4; }
        ad = segmode ? seg_addr(ad) : (ad + base) & 0xffffff;
        uint32_t w = 0, l = 0;
        switch (op) {
        case 1: mww(ad, 0x4e75); break;                                                    /* R  rts */
        case 2: w = mrw(p); p += 2; mww(ad, 0x4ef9); mwl(ad + 2, pl + (uint32_t)(int16_t)w); break;   /* P  jmp */
        case 3: w = mrw(p); p += 2; mww(ad, 0x4eb9); mwl(ad + 2, pl + (uint32_t)(int16_t)w); break;   /* PS jsr */
        case 4: w = mrw(p); p += 2; mww(ad, 0x6000); mww(ad + 2, (uint16_t)w); break;      /* S  bra.w */
        case 5: mww(ad, 0x4afc); break;                                                    /* I  illegal */
        case 6: w = mrw(p); p += 2; mem[ad] = (uint8_t)w; break;                           /* B */
        case 7: w = mrw(p); p += 2; mww(ad, (uint16_t)w); break;                           /* W */
        case 8: l = mrl(p); p += 4; mwl(ad, l); break;                                     /* L */
        case 9: l = mrl(p); p += 4; mwl(ad, base + l); break;                              /* A */
        case 11: w = mrw(p); p += 2; for (uint32_t k = 0; k < w; k += 2) mww(ad + k, 0x4e71); break;   /* NOP n bytes */
        case 12: w = mrw(p); p += 2; for (uint32_t k = 0; k < w; k++) mem[ad + k] = 0; break;           /* C  clear n bytes */
        case 13: mem[ad] = 0; break;                                                       /* CB */
        case 14: mww(ad, 0); break;                                                        /* CW */
        case 15: mwl(ad, 0); break;                                                        /* CL */
        case 16: w = mrw(p); l = mrw(p + 2); p += 4;                                       /* PSS */
            mww(ad, 0x4eb9); mwl(ad + 2, pl + (uint32_t)(int16_t)w); for (uint32_t k = 0; k < l; k += 2) mww(ad + 6 + k, 0x4e71); break;
        case 25: w = mrw(p); p += 2; mwl(pl + (uint32_t)(int16_t)w, ad); break;            /* GA */
        default: fprintf(stderr, "resload_Patch: command %04x not handled\n", cmd); exit(4);
        }
        if (dbg > 1) fprintf(stderr, "patch %04x at $%06x\n", cmd, ad);
    }
}

/* hunks of the program the slave last LoadSeg'ed (eob, EOB1, then EOB2 = the game) */
uint32_t game_segs[64], game_segs_len[64];
int game_segs_n;

/* the game's own variables, for the map overlay (found by stepping/turning and diffing RAM,
   2026-11-29): in EOB2's data hunk 14 ($CFC4 bytes), +$9C7C level, +$9C7E square (y*32+x),
   +$9C80 facing (0 N, 1 E, 2 S, 3 W), +$C7B0 pointer to the level's wall array
   (4 bytes per square, N E S W, same values as LEVELn.MAZ) */
/* EOB2: the slave sends no DBGSEG tag, so the game (Data/EOBII, an overlay program with
   50 root hunks) is found by looking in fast RAM for the start of its first code hunk and
   walking the seglist to BSS hunk 23 ($9534 bytes), which holds (2026-11-30, found by
   turning/strafing and diffing RAM dumps):
     +$1BDC wall array, 1024 squares x 10 bytes (N E S W wall values as in LEVELn.MAZ, then 6 more)
     +$46A4 party records, 6 x $15A bytes
     +$4EC0 level, +$4EC4 square (y*32+x), +$4EC6 facing (0 N, 1 E, 2 S, 3 W) */
#define EOB2_BSS_LEN 0x9534u
static uint32_t eob_data;
static uint8_t h0_sigbuf[16]; static int h0_sig_ok;   /* 16 bytes of hunk 0 at +$40 (file offset $124), no relocations there */
static uint32_t eob_h0;
static void eob_find_game(void)
{
    static unsigned last_try;
    if (eob_data) {   /* still there? */
        if (!memcmp(mem + eob_h0 + 0x40, h0_sigbuf, 16) && mrl(eob_data - 8) == EOB2_BSS_LEN + 8) return;
        eob_data = 0;
    }
    if (!h0_sig_ok || hw.frames - last_try < 50) return;
    last_try = hw.frames;
    for (uint32_t a = FASTMEM; a < KICK - 0x100; a += 2) {
        if (mem[a] != h0_sigbuf[0] || memcmp(mem + a, h0_sigbuf, 16)) continue;
        uint32_t h = a - 0x40; int n = 0;
        while (h && n < 23) { uint32_t nx = mrl(h - 4); h = nx ? (nx << 2) + 4 : 0; n++; }
        if (h && mrl(h - 8) == EOB2_BSS_LEN + 8) {
            eob_data = h; eob_h0 = a - 0x40;
            if (dbg) fprintf(stderr, "f%u game found: hunk 0 at $%06x, BSS hunk 23 at $%06x%c", hw.frames, a - 0x40, h, 10);
            return;
        }
    }
}
uint32_t eob_data_hunk(void) { return eob_data; }
int eob_party(int *level, int *block, int *dir)
{
    if (!eob_data) return 0;
    int l = mrw(eob_data + 0x4ec0), b = mrw(eob_data + 0x4ec4), d = mrw(eob_data + 0x4ec6);
    if (l < 1 || l > 16 || b > 1023 || d > 3) return 0;
    *level = l; *block = b; *dir = d;
    return 1;
}
const uint8_t *eob_maze(void)
{
    static uint8_t m[4096];
    if (!eob_data) return NULL;
    const uint8_t *s = mem + eob_data + 0x1bdc;
    for (int b = 0; b < 1024; b++) memcpy(m + b * 4, s + b * 10, 4);
    return m;
}

static void rl_control(void)
{
    /* resload_Control: a0 = tag list */
    for (uint32_t p = R(M68K_REG_A0) & 0xffffff; ; p += 8) {
        uint32_t t = mrl(p);
        if (!t) break;
        switch (t) {
        case 0x88000000: mwl(p + 4, 3); break;                 /* ATTNFLAGS: 68010|68020 (A1200's EC020) */
        case 0x88000001: mwl(p + 4, 709379); break;            /* ECLOCKFREQ (PAL) */
        case 0x88000002: mwl(p + 4, 0x00021000); break;        /* MONITOR: PAL_MONITOR_ID */
        case 0x88000014: {                                     /* TIME: pointer to days, minutes, ticks (since 1.1.1978) */
            time_t tt = time(NULL); struct tm lt = *localtime(&tt), gt = *gmtime(&tt);
            long secs = (long)(tt - 252460800L) + (long)difftime(mktime(&lt), mktime(&gt));
            if (secs < 0) secs = 0;
            mwl(SCRATCH, (uint32_t)(secs / 86400)); mwl(SCRATCH + 4, (uint32_t)(secs % 86400 / 60)); mwl(SCRATCH + 8, (uint32_t)(secs % 60 * 50));
            mwl(p + 4, SCRATCH); break; }
        case 0x88000006: case 0x88000007: case 0x88000008: case 0x88000009: case 0x8800000a: case 0x8800000b:
        case 0x8800000d: case 0x8800000e: case 0x88000011: case 0x88000012: case 0x88000013:
            mwl(p + 4, 0); break;                              /* BUTTONWAIT, CUSTOM1-5, CHIPREVBITS, IOERR, VERSION... */
        case 0x8800001d: {                                     /* DBGSEG_SET: seglist of the program just loaded (eob, EOB1, EOB2) */
            uint32_t s = mrl(p + 4); int n = 0;
            game_segs_n = 0;
            for (; s && n < 64; s = mrl(s << 2), n++) {
                game_segs[n] = (s << 2) + 4; game_segs_len[n] = mrl((s << 2) - 4) - 8;
                if (dbg) fprintf(stderr, "f%u program hunk %d at $%06x len $%x\n", hw.frames, n, game_segs[n], game_segs_len[n]);
            }
            game_segs_n = n;
            break; }
        default: break;   /* _SET tags (CBSWITCH, CBAF) stay as they are */
        }
    }
}

/* DOS error codes */
#define ERR_NOT_FOUND 205
#define ERR_NO_MORE   232

static void rl_loadfile(void)                 /* $08: a0 name, a1 dest -> d0 size, d1 err */
{
    char n[256], p[1400]; get_name(R(M68K_REG_A0), n, sizeof n); host_path(n, p, sizeof p);
    uint32_t a1 = R(M68K_REG_A1) & 0xffffff;
    FILE *f = fopen(p, "rb"); long len = 0;
    if (f) { fseek(f, 0, SEEK_END); len = ftell(f); fseek(f, 0, SEEK_SET); if (fread(mem + a1, 1, (size_t)len, f) != (size_t)len) len = 0; fclose(f); }
    if (dbg) fprintf(stderr, "f%u LoadFile %s -> $%06x (%ld)\n", hw.frames, n, a1, f ? len : -1);
    SET(M68K_REG_D0, f ? (uint32_t)len : 0); SET(M68K_REG_D1, f ? 0 : ERR_NOT_FOUND);
}
static void rl_loadfileoffset(void)           /* $4C: d0 size, d1 offset, a0 name, a1 dest -> d0 success, d1 err */
{
    char n[256], p[1400]; get_name(R(M68K_REG_A0), n, sizeof n); host_path(n, p, sizeof p);
    uint32_t len = R(M68K_REG_D0), off = R(M68K_REG_D1), a1 = R(M68K_REG_A1) & 0xffffff;
    FILE *f = fopen(p, "rb"); size_t got = 0;
    if (f) { fseek(f, (long)off, SEEK_SET); got = fread(mem + a1, 1, len, f); fclose(f); }
    if (dbg) fprintf(stderr, "f%u LoadFileOffset %s +$%x len $%x -> $%06x (%u)\n", hw.frames, n, off, len, a1, (unsigned)got);
    SET(M68K_REG_D0, f ? (uint32_t)got : 0); SET(M68K_REG_D1, f ? 0 : ERR_NOT_FOUND);
}
static void rl_savefile(int with_offset)      /* $0C: d0 size, a0 name, a1 src;  $38: + d1 offset */
{
    char n[256], p[1400]; get_name(R(M68K_REG_A0), n, sizeof n); host_path(n, p, sizeof p);
    uint32_t len = R(M68K_REG_D0), off = with_offset ? R(M68K_REG_D1) : 0, a1 = R(M68K_REG_A1) & 0xffffff;
    FILE *f = with_offset ? fopen(p, "r+b") : fopen(p, "wb");
    if (!f && with_offset) f = fopen(p, "w+b");
    if (f) { fseek(f, (long)off, SEEK_SET); fwrite(mem + a1, 1, len, f); fclose(f); }
    if (dbg) fprintf(stderr, "f%u SaveFile%s %s +$%x len $%x\n", hw.frames, with_offset ? "Offset" : "", n, off, len);
    SET(M68K_REG_D0, f != NULL); SET(M68K_REG_D1, f ? 0 : 221);
}
static void rl_getfilesize(void)              /* $24: a0 name -> d0 size (0 = missing) */
{
    char n[256], p[1400]; get_name(R(M68K_REG_A0), n, sizeof n); host_path(n, p, sizeof p);
    struct stat st; uint32_t sz = stat(p, &st) == 0 ? (uint32_t)st.st_size : 0;
    if (dbg) fprintf(stderr, "f%u GetFileSize %s = %u\n", hw.frames, n, sz);
    SET(M68K_REG_D0, sz);
}
static void rl_deletefile(void)               /* $58: a0 name -> d0 success, d1 err */
{
    char n[256], p[1400]; get_name(R(M68K_REG_A0), n, sizeof n); host_path(n, p, sizeof p);
    int ok = remove(p) == 0;
    if (dbg) fprintf(stderr, "f%u DeleteFile %s %s\n", hw.frames, n, ok ? "ok" : "failed");
    SET(M68K_REG_D0, ok); SET(M68K_REG_D1, ok ? 0 : ERR_NOT_FOUND);
}

/* FileInfoBlock (dos.library layout, C strings) */
static void fib_fill(uint32_t fib, const char *name, const char *hp, uint32_t key)
{
    struct stat st; int ok = stat(hp, &st) == 0;
    int dir = ok && S_ISDIR(st.st_mode);
    for (int i = 0; i < 224; i++) mem[fib + i] = 0;          /* up to fib_Comment; the slave keeps only 240 bytes per lock */
    mwl(fib + 0, key);
    mwl(fib + 4, dir ? 2 : (uint32_t)-3);
    for (int i = 0; i < 107 && name[i]; i++) mem[fib + 8 + i] = (uint8_t)name[i];
    mwl(fib + 116, 0);                          /* protection: rwed allowed */
    mwl(fib + 120, dir ? 2 : (uint32_t)-3);
    mwl(fib + 124, dir ? 0 : (uint32_t)st.st_size);
    mwl(fib + 128, dir ? 0 : (uint32_t)((st.st_size + 487) / 488));
    long secs = ok ? (long)st.st_mtime - 252460800L : 0; if (secs < 0) secs = 0;
    mwl(fib + 132, (uint32_t)(secs / 86400)); mwl(fib + 136, (uint32_t)(secs % 86400 / 60)); mwl(fib + 140, (uint32_t)(secs % 60 * 50));
}
/* name of the idx-th entry of a host directory (sorted as the host returns them) */
static int dir_entry(const char *dir, uint32_t idx, char *out, size_t n)
{
    uint32_t i = 0; int found = 0;
#ifdef _WIN32
    char pat[1500]; snprintf(pat, sizeof pat, "%s/*", dir);
    WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
        if (i++ == idx) { snprintf(out, n, "%s", fd.cFileName); found = 1; break; }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
#else
    DIR *d = opendir(dir); struct dirent *e;
    while (d && (e = readdir(d))) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
        if (i++ == idx) { snprintf(out, n, "%s", e->d_name); found = 1; break; }
    }
    if (d) closedir(d);
#endif
    return found;
}
static char exam_dir[1400];                    /* host directory of the last Examine (for ExNext) */
static void rl_examine(void)                  /* $78: a0 name, a1 fib -> d0 success, d1 err */
{
    char n[256], p[1400]; get_name(R(M68K_REG_A0), n, sizeof n); host_path(n, p, sizeof p);
    uint32_t fib = R(M68K_REG_A1) & 0xffffff;
    size_t pl = strlen(p); while (pl && p[pl - 1] == '/') p[--pl] = 0;
    struct stat st; int ok = stat(p, &st) == 0;
    if (dbg) fprintf(stderr, "f%u Examine '%s' %s (%s)\n", hw.frames, n, ok ? (S_ISDIR(st.st_mode) ? "dir" : "file") : "missing", p);
    if (!ok) { SET(M68K_REG_D0, 0); SET(M68K_REG_D1, ERR_NOT_FOUND); return; }
    const char *leaf = strrchr(n, '/'); leaf = leaf ? leaf + 1 : (strchr(n, ':') ? strchr(n, ':') + 1 : n);
    fib_fill(fib, leaf, p, 0);
    if (S_ISDIR(st.st_mode)) snprintf(exam_dir, sizeof exam_dir, "%s", p);
    SET(M68K_REG_D0, 1); SET(M68K_REG_D1, 0);
}
static void rl_exnext(void)                   /* $7C: a0 fib -> d0 success, d1 err; fib_DiskKey = entry index */
{
    uint32_t fib = R(M68K_REG_A0) & 0xffffff, idx = mrl(fib);
    char ent[260]; int found = dir_entry(exam_dir, idx, ent, sizeof ent);
    if (found) { char hp[1700]; snprintf(hp, sizeof hp, "%s/%s", exam_dir, ent); fib_fill(fib, ent, hp, idx + 1); }
    if (dbg) fprintf(stderr, "f%u ExNext #%u %s\n", hw.frames, idx, found ? (char *)mem + fib + 8 : "(end)");
    SET(M68K_REG_D0, found); SET(M68K_REG_D1, found ? 0 : ERR_NO_MORE);
}

static void hook_resload(unsigned off)
{
    switch (off) {
    case 0x04: fprintf(stderr, "resload_Abort (quit)\n"); exit(0);
    case 0x08: rl_loadfile(); break;
    case 0x0c: rl_savefile(0); break;
    case 0x10: SET(M68K_REG_D0, 0); break;              /* SetCACR */
    case 0x20: break;                                   /* FlushCache */
    case 0x24: rl_getfilesize(); break;
    case 0x28: {                                        /* DiskLoad: d0 offset, d1 size, d2 disk, a0 dest -> d0 success, d1 err */
        char n[32], p[1400]; snprintf(n, sizeof n, "Disk.%u", (unsigned)R(M68K_REG_D2)); host_path(n, p, sizeof p);
        uint32_t off = R(M68K_REG_D0), len = R(M68K_REG_D1), a0 = R(M68K_REG_A0) & 0xffffff;
        FILE *f = fopen(p, "rb"); size_t got = 0;
        if (f) { fseek(f, (long)off, SEEK_SET); got = fread(mem + a0, 1, len, f); fclose(f); }
        if (dbg) fprintf(stderr, "f%u DiskLoad %s +$%x len $%x -> $%06x (%u)\n", hw.frames, n, off, len, a0, (unsigned)got);
        SET(M68K_REG_D0, f && got == len); SET(M68K_REG_D1, f ? 0 : ERR_NOT_FOUND);
        break; }
    case 0x30: {                                        /* CRC16: d0 length, a0 address -> d0 crc */
        uint32_t len = R(M68K_REG_D0), a = R(M68K_REG_A0) & 0xffffff; uint16_t c = 0;
        for (uint32_t i = 0; i < len; i++) { c ^= mem[(a + i) & 0xffffff]; for (int k = 0; k < 8; k++) c = (c & 1) ? (uint16_t)(c >> 1 ^ 0xa001) : (uint16_t)(c >> 1); }
        SET(M68K_REG_D0, c); break; }
    case 0x34: rl_control(); break;
    case 0x38: rl_savefile(1); break;
    case 0x4c: rl_loadfileoffset(); break;
    case 0x54: break;                                   /* Delay */
    case 0x58: rl_deletefile(); break;
    case 0x60: SET(M68K_REG_D0, 0); break;              /* SetCPU */
    case 0x64: rl_patch(); break;
    case 0x74: rl_patchseg(); break;
    case 0x78: rl_examine(); break;
    case 0x7c: rl_exnext(); break;
    default: fprintf(stderr, "resload call $%02x not handled (frame %u)\n", off, hw.frames); exit(4);
    }
    m68k_set_reg(M68K_REG_PC, pop32());
}

static unsigned pclog_lo, pclog_hi, pclog_n;
void ref_instr_hook(unsigned int pc)
{
    pc &= 0xffffff;
    static unsigned pclog_f0 = 0xffffffff; if (pclog_f0 == 0xffffffff) pclog_f0 = getenv("EOB_PCLOGF") ? (unsigned)atoi(getenv("EOB_PCLOGF")) : 0;
    if (pclog_hi && pc >= pclog_lo && pc < pclog_hi && pclog_n < 50000 && hw.frames >= pclog_f0) {
        pclog_n++;
        fprintf(stderr, "pc %06x f%u d0 %08x d1 %08x a0 %08x a1 %08x a7 %06x sr %04x\n", pc, hw.frames, R(M68K_REG_D0), R(M68K_REG_D1),
                R(M68K_REG_A0), R(M68K_REG_A1), R(M68K_REG_A7), R(M68K_REG_SR));
    }
    {   /* crash trail: last 64 PCs, printed when execution goes somewhere it never should */
        static uint32_t trail[64]; static unsigned tn;
        int bad = (pc & 1) || is_io(pc) || (pc >= 0x80000 && pc < FASTMEM && !(pc >= SLAVE && pc < RESLOAD + 0x100));
        if (bad) {
            fprintf(stderr, "bad pc %06x at frame %u, last PCs:", pc, hw.frames);
            for (unsigned k = 0; k < 64; k++) fprintf(stderr, " %06x", trail[(tn + k) & 63]);
            fputc(10, stderr); exit(5);
        }
        trail[tn++ & 63] = pc;
    }
    if (mem[pc] != 0xa0) return;
    if (pc >= RESLOAD && pc < RESLOAD + 0x100) { hook_resload(pc - RESLOAD); return; }
    if (pc == GETMSG_RTS) {
        /* exec GetMsg's rts: return with Z set when the port was empty (d0 = 0). The game's
           sound task (EOB1 $2E146) tests the flags after GetMsg; on KS 1.3 they come from the
           Enable() at the end, so an empty port fell through and wrote a null message: into
           the exception vectors at $18-$2E. */
        uint16_t sr = (uint16_t)R(M68K_REG_SR) & ~0x0f;
        uint32_t d0 = R(M68K_REG_D0);
        if (!d0) sr |= 4; else if (d0 & 0x80000000u) sr |= 8;
        SET(M68K_REG_SR, sr);
        SET(M68K_REG_PC, pop32());
        return;
    }
}

/* ---------------- headless helpers ---------------- */
static uint32_t max_frames, shot_every;
static const char *shot_dir = ".";

static void save_ppm(const char *name, const uint32_t *px, int w, int h)
{
    FILE *f = fopen(name, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", w / 2, h);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x += 2) { uint32_t c = px[y * w + x]; fputc(c >> 16 & 255, f); fputc(c >> 8 & 255, f); fputc(c & 255, f); }
    fclose(f);
}

/* scripted input: EOB_INPUT="frame:op,..."
   B/b left mouse button down/up, N/n right button, mX;Y move mouse by X,Y (signed, lores pixels),
   kXX tap Amiga key (hex), pXX / qXX key down / up */
static void scripted_input(void)
{
    const char *s = getenv("EOB_INPUT");
    if (!s) return;
    while (*s) {
        char *e; unsigned long f = strtoul(s, &e, 10);
        if (*e != ':') break;
        e++;
        char op = *e++;
        unsigned long arg = 0; long mx = 0, my = 0;
        if (op == 'k' || op == 'p' || op == 'q') arg = strtoul(e, &e, 16);
        if (op == 'm') { mx = strtol(e, &e, 10); if (*e == ';') my = strtol(e + 1, &e, 10); }
        if (f == hw.frames) {
            switch (op) {
            case 'B': hw.lmb = 1; break; case 'b': hw.lmb = 0; break;
            case 'N': hw.rmb = 1; break; case 'n': hw.rmb = 0; break;
            case 'm': hw.mouse_x = (uint8_t)(hw.mouse_x + mx); hw.mouse_y = (uint8_t)(hw.mouse_y + my); break;
            case 'k': kbd_press((uint8_t)arg, 1); kbd_press((uint8_t)arg, 0); break;
            case 'p': kbd_press((uint8_t)arg, 1); break;
            case 'q': kbd_press((uint8_t)arg, 0); break;
            }
        }
        s = (*e == ',') ? e + 1 : e;
    }
}

void frame_done(void) { frame_flag = 1; }

static void on_frame(void)
{
    scripted_input();
    eob_find_game();
    cheat_frame();
    if (getenv("EOB_CHEAT")) {                           /* debug: EOB_CHEAT=frame:n,... applies cheat n (cheats.h order) */
        for (const char *q = getenv("EOB_CHEAT"); *q; ) {
            char *e; unsigned long f = strtoul(q, &e, 10);
            if (*e != ':') break;
            unsigned long n = strtoul(e + 1, &e, 10);
            if (f == hw.frames && n < CHEAT_COUNT) {
                if (cheat_is_toggle[n]) cheat_on[n] = !cheat_on[n];
                int k = cheat_is_toggle[n] ? cheat_on[n] : cheat_apply((int)n);
                fprintf(stderr, "f%u cheat %lu (%s) -> %d%c", hw.frames, n, cheat_name[n], k, 10);
            }
            q = (*e == ',') ? e + 1 : e;
        }
    }
    if (getenv("EOB_PARTYLOG") && hw.frames % 25 == 0) {  /* debug: party hp / food every half second */
        char nm[12]; int hp, mx, fd;
        int pl, pb, pd;
        if (eob_party(&pl, &pb, &pd)) fprintf(stderr, "f%u level %d (%d,%d) facing %d%c", hw.frames, pl, pb & 31, pb >> 5, pd, 10);
        fprintf(stderr, "f%u party", hw.frames);
        for (int i = 0; i < 6; i++) if (cheat_member(i, nm, &hp, &mx, &fd)) fprintf(stderr, "  %s %d/%d food %d", nm, hp, mx, fd);
        fputc(10, stderr);
    }
    if (getenv("EOB_PEEK")) {
        unsigned f0 = 0, f1 = 0xffffffff;
        if (getenv("EOB_PEEKF")) sscanf(getenv("EOB_PEEKF"), "%u,%u", &f0, &f1);
        if (hw.frames >= f0 && hw.frames <= f1) {
            fprintf(stderr, "f%u", hw.frames);
            for (const char *q = getenv("EOB_PEEK"); *q; ) {
                char *e; unsigned long ad = strtoul(q, &e, 16);
                fprintf(stderr, " %06lx=%02x", ad, mem[ad & 0xffffff]);
                if (e == q) break;
                q = (*e == ',') ? e + 1 : e;
            }
            fprintf(stderr, "\n");
        }
    }
    if (shot_every && hw.frames % shot_every == 0) {
        char n[512]; snprintf(n, sizeof n, "%s/shot_%05u.ppm", shot_dir, hw.frames);
        save_ppm(n, fb_out, FB_W, FB_H);
    }
    if (getenv("EOB_RAMDUMP")) {                         /* EOB_RAMDUMP=frame or from,to -> ram_<frame>.bin (chip RAM) */
        unsigned r0 = 0, r1 = 0; int k = sscanf(getenv("EOB_RAMDUMP"), "%u,%u", &r0, &r1); if (k < 2) r1 = r0;
        if (hw.frames >= r0 && hw.frames <= r1) {
            char n[64]; snprintf(n, sizeof n, "ram_%u.bin", hw.frames);
            FILE *f = fopen(n, "wb"); if (f) { fwrite(mem, 1, 0x100000, f); fclose(f); }
            snprintf(n, sizeof n, "fast_%u.bin", hw.frames);   /* fast RAM $F00000-$F7FFFF */
            f = fopen(n, "wb"); if (f) { fwrite(mem + FASTMEM, 1, 0x80000, f); fclose(f); }
        }
    }
    if (dbg && hw.frames % 50 == 0)
        fprintf(stderr, "f%u pc %06x sr %04x intena %04x intreq %04x dmacon %04x\n", hw.frames, R(M68K_REG_PC),
                R(M68K_REG_SR), hw.intena, hw.intreq, hw.dmacon);
    if (max_frames && hw.frames >= max_frames) { fprintf(stderr, "reached %u frames\n", hw.frames); exit(0); }
    if (!fe_frame()) exit(0);
}

int main(int argc, char **argv)
{
    if (getenv("EOB_DEBUG")) dbg = atoi(getenv("EOB_DEBUG"));
    if (argc > 1) max_frames = (uint32_t)atoi(argv[1]);
    if (argc > 2) shot_every = (uint32_t)atoi(argv[2]);
    if (argc > 3) shot_dir = argv[3];
    if (getenv("EOB_WATCH")) sscanf(getenv("EOB_WATCH"), "%x,%x", &watch_lo, &watch_hi);
    if (getenv("EOB_PCLOG")) sscanf(getenv("EOB_PCLOG"), "%x,%x", &pclog_lo, &pclog_hi);
    fe_init();
    base_path = fe_base_path();
    snprintf(data_dir, sizeof data_dir, "%sData/", base_path);
    size_t slen = 0, klen = 0;
    uint8_t *slave = load_file("EyeOfTheBeholder2.Slave", &slen);
    uint8_t *kick = load_file("kick40068.A1200", &klen);
    if (!slave || slen < 0x60) { fprintf(stderr, "EyeOfTheBeholder2.Slave not found next to the program\n"); return 1; }
    if (!kick || klen != KICKSIZE) { fprintf(stderr, "kick40068.A1200 (Kickstart 3.1, 512K) not found next to the program\n"); return 1; }

    {   /* signature of the game's first code hunk, for eob_find_game */
        char p[1200]; snprintf(p, sizeof p, "%sEOBII", data_dir);
        FILE *f = fopen(p, "rb");
        if (f) { fseek(f, 0x124, SEEK_SET); h0_sig_ok = fread(h0_sigbuf, 1, 16, f) == 16; fclose(f); }
    }
    chip_reset();
    memset(mem, 0, sizeof mem);
    memcpy(mem + KICK, kick, KICKSIZE);
    /* the slave's code hunk (file offset $20) goes to SLAVE; WHDLoad fills in ws_ExpMem ($20) */
    memcpy(mem + SLAVE, slave + 0x20, slen - 0x20 < 0x10000 ? slen - 0x20 : 0x10000);
    mwl(SLAVE + 0x20, KICK);
    mww(SLAVE + 0x30, 0x9ff5);   /* ws_kickcrc: WHDLoad writes the CRC16 of the kick it loaded (A1200 = $9FF5) */
    /* slave $2E2: fast RAM = ExpMem + $80000 -> ExpMem - $80000 (adda.l -> suba.l) */
    if (mrw(SLAVE + 0x2e6) == 0xd1fc && mrl(SLAVE + 0x2e8) == 0x80000) mww(SLAVE + 0x2e6, 0x91fc);
    else fprintf(stderr, "slave: fast memory patch not applied (different slave version?)\n");
    for (unsigned o = 0; o < 0x100; o += 2) mww(RESLOAD + o, 0xa000 | (HK_RESLOAD + o / 4));
    m68k_init();
    m68k_set_cpu_type(M68K_CPU_TYPE_68EC020);
    m68k_pulse_reset();
    m68k_set_reg(M68K_REG_SR, 0x2700);
    m68k_set_reg(M68K_REG_ISP, SLAVE - 0x100);
    m68k_set_reg(M68K_REG_A7, SLAVE - 0x100);
    m68k_set_reg(M68K_REG_A0, RESLOAD);
    m68k_set_reg(M68K_REG_PC, SLAVE + mrw(SLAVE + 0x18));   /* ws_GameLoader */

    for (;;) {
        uint64_t ev = chip_next_event();
        int n = ev > now ? (int)(ev - now) : 1;
        if (n > (int)CYC_PER_LINE) n = CYC_PER_LINE;
        slice_base = now;
        in_exec = 1;
        int done = m68k_execute(n);
        in_exec = 0;
        now = slice_base + (uint64_t)done;
        chip_catchup(now);
        irq_dirty = 0;
        m68k_set_irq((unsigned)chip_irq_level());
        if (frame_flag) { frame_flag = 0; on_frame(); }
    }
}

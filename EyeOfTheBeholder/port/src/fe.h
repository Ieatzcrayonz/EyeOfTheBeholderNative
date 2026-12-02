/* Frontend interface: window/input/pacing (fe_sdl.c) or headless (fe_null.c). */
#ifndef RNT_FE_H
#define RNT_FE_H
void fe_init(void);
const char *fe_base_path(void);   /* folder of the executable, with trailing separator */
int fe_frame(void);               /* once per emulated frame; returns 0 to quit */
#endif

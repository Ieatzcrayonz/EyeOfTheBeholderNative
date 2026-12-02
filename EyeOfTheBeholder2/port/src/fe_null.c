/* Headless frontend: no window, no pacing (testing, screenshots). RNT_PCM=file dumps the sound. */
#include <stdlib.h>
#include "fe.h"
#include "amiga.h"
static FILE *pcm;
void fe_init(void) { if (getenv("RNT_PCM")) pcm = fopen(getenv("RNT_PCM"), "wb"); }
const char *fe_base_path(void) { return ""; }
int fe_frame(void) { static int16_t buf[8192]; unsigned n = audio_take(buf, 4096); if (pcm) fwrite(buf, 4, n, pcm); return 1; }

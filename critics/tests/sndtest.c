#include <stdio.h>
#include <math.h>
#include "snd.h"
#define SR 48000
int main(void) { static float b[SR * 6 * 2]; int k; for (k = 0; k < 11; k++) { char n[64]; FILE *f; int i; snd_init(); snd_vol_sfx = .85f; snd_vol_music = 0; snd_music(-1);
  for (i = 0; i < 6 * 60; i++) { float t = i / 60.f; if (i == 12) snd_engine_start(0); if (t < .2f || t > 4) snd_engine(0, .3f, 0, 0, k); else snd_engine(0, t < 1.6f ? 0 : t < 3 ? (t - 1.6f) / 1.6f : .4f, t < 1.6f ? 0 : t < 3 ? 1 : 0, .55f, k); snd_mix(b + i * 1600, 800); }
  snprintf(n, 64, "k%d.raw", k); f = fopen(n, "wb"); fwrite(b, 4, SR * 12, f); fclose(f); } return 0; }

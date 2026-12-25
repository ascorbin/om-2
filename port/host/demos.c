/* the four demo tapes: each track alone and all together, how loud; into a WAV each with "x" */
#include <stdio.h>
#include <math.h>
#include "../../core/state.h"
static int32_t lr[512];
static double run(FILE *f, double sec, double *pk) { double q = 0; long n = 0; int k, i; *pk = 0; for (k = 0; k < sec * 44100 / 256; k++) { om_render(lr, 256); for (i = 0; i < 512; i++) { double x = lr[i] / 8388608.0; q += x * x; n++; if (fabs(x) > *pk) *pk = fabs(x); if (f) { int16_t o = (int16_t)(x * 32767); fwrite(&o, 2, 1, f); } } } return 10 * log10(q / n + 1e-12); }
int main(int c, char **v)
{
    int d, g; double pk, r; (void)v;
    om_init();
    for (d = 0; d < 4; d++) {
        char nm[40]; FILE *f = 0; double len = 240.0 / om_tapes[d].tempo * 4;
        om_set_current(d | 100 << 8); printf("demo %d, %d notes:", d + 1, T->nn);
        if (c > 1) { uint32_t n = (uint32_t)(len * 2 * 44100 / 256 + 1) * 1024, h[11] = {0x46464952, 36 + n, 0x45564157, 0x20746D66, 16, 0x20001, 44100, 176400, 0x100004, 0x61746164, n}; sprintf(nm, "/tmp/demo%d.wav", d + 1); f = fopen(nm, "wb"); fwrite(h, 4, 11, f); }
        for (g = -1; g < NG; g++) { int i, n = 0; for (i = 0; i < T->nn; i++) n += (int)N_G(T->note[i]) == g; if (g >= 0 && !n) continue; om_solo = g; om_panic(); for (i = 0; i < 400; i++) om_render(lr, 256); eng_play(1); r = run(g < 0 ? f : 0, g < 0 ? len * 2 : len, &pk); eng_play(0); printf("  %s %.1f/%.1f", g < 0 ? "ALL" : GN[g], r, 20 * log10(pk + 1e-9)); }
        om_solo = -1; puts(""); if (f) fclose(f);
    }
    return 0;
}

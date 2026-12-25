/* two cores must sound as one: every sound with three keys held, once on one core and once with half the voices handed to a
 * second one (played here by the same thread). cc -std=gnu99 -O2 core/[all].c tests/cores.c -lm */
#include <stdio.h>
#include <math.h>
#include "../core/state.h"
static int32_t lr[512];
static float a[2][120 * 512];
static int jobs;
static int run(void (*f)(uint32_t), uint32_t x) { f(x); jobs++; return 1; }
static int done(void) { return 0; }                 /* 0: it is back, as plat_cpu2_wait says it */
static int dropped(void) { return -1; }
int main(void)
{
    int g, s, c, k, i, bad = 0, n = 0;
    double worst = -200;
    for (g = 0; g < NG; g++) for (s = 0; s < NSND(g); s++) {
        double d = 0, q = 0, r;
        for (c = 0; c < 2; c++) {
            om_two_cores(c ? run : 0, c ? done : 0);
            om_init(); eng_play(0); T->snd[g] = (uint8_t)s;
            for (k = 0; k < 120; k++) {
                if (k == 10) eng_note(g, g < 2 ? 0 : 60, 100, 1);
                if (k == 40) eng_note(g, g < 2 ? 2 : 64, 100, 1);
                if (k == 70) eng_note(g, g < 2 ? 6 : 67, 100, 1);
                om_render(lr, 256);
                for (i = 0; i < 512; i++) a[c][k * 512 + i] = (float)lr[i] / 8300000.0f;
            }
        }
        for (i = 0; i < 120 * 512; i++) { double e = a[0][i] - a[1][i]; d += e * e; q += a[0][i] * a[0][i]; }
        r = 10 * log10((d + 1e-20) / (q + 1e-12)); n++;
        if (r > worst) worst = r;
        if (r > -50) { bad++; printf("FAIL %s %d: %.1f dB\n", GN[g], s + 1, r); }
    }
    (void)dropped;
    printf("%d sounds, %d jobs, worst %.1f dB, %d failed\n", n, jobs, worst, bad);
    return bad != 0;
}

/* sound checks: the three demo tapes, then every sound on its own; levels and time into a table, all into WAVs */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "../../core/om2.h"
#include "../../core/state.h"
#include "../../core/patch.h"
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec * 1e6 + (double)t.tv_nsec / 1e3; }
static void hdr(FILE *f, uint32_t n) { uint32_t h[11] = {0x46464952, 36 + n * 4, 0x45564157, 0x20746D66, 16, 0x20001, 44100, 176400, 0x100004, 0x61746164, n * 4}; fwrite(h, 4, 11, f); }
static double run(const char *name, double sec, FILE *f, int offat, int g, int n)
{
    static int32_t lr[512];
    double pk = 0, sq = 0, dc = 0, us = 0, mx = 0, zc = 0, jump = 0, prev = 0, side = 0, tail = 0;
    long i, k, N = (long)(sec * 44100 / 256), cnt = 0;
    for (k = 0; k < N; k++) {
        double a = now(), b;
        if (k == offat) eng_note(g, n, 0, 0);
        om_render(lr, 256);
        b = now() - a; us += b; if (b > mx) mx = b;
        for (i = 0; i < 256; i++) {
            double l = lr[2 * i] / 8388608.0, r = lr[2 * i + 1] / 8388608.0, m = (l + r) / 2;
            int16_t o[2] = {(int16_t)(l * 32767), (int16_t)(r * 32767)};
            if (f) fwrite(o, 2, 2, f);
            pk = fmax(pk, fmax(fabs(l), fabs(r))); sq += m * m; dc += m; side += (l - r) * (l - r) / 4; cnt++;
            if (k > N - 20) tail = fmax(tail, fabs(m));
            jump = fmax(jump, fabs(m - prev));
            if ((m > 0) != (prev > 0)) zc++;
            prev = m;
        }
    }
    if (name[0]) printf("%-22s peak %6.1f dB  rms %6.1f  side %5.2f dc %+.4f  zc %6.0f Hz  jump %.2f  tail %.4f  %5.1f us avg %5.1f max\n", name, 20 * log10(pk + 1e-9), 10 * log10(sq / cnt + 1e-12), sqrt(side / (sq + 1e-12)), dc / cnt, zc / 2 / sec, jump, tail, us / N, mx);
    return pk;
}
int main(int c, char **v)
{
    char s[200];
    int i, g, k;
    (void)c;
    for (i = 0; i < 3; i++) {
        FILE *f;
        uint32_t n = (uint32_t)(16 * 44100 / 256) * 256;
        om_init();
        om_set_current(i | 100 << 8);
        om_init(); om_set_current(i | 100 << 8);
        sprintf(s, "%s/demo%d.wav", v[1], i + 1); f = fopen(s, "wb"); hdr(f, n);
        eng_play(1);
        sprintf(s, "demo %d", i + 1);
        run(s, 16, f, -1, 0, 0);
        fclose(f);
    }
    for (g = 0; g < 9; g++) for (k = 0; k < 8; k++) {
        FILE *f = 0;
        om_init();
        T->snd[g] = (uint8_t)k;
        if (g < 2) {
            for (i = 0; i < 8; i++) { om_init(); T->snd[g] = (uint8_t)k; T->space[g] = 0; run("", 0.05, 0, -1, 0, 0); eng_note(g, i, 110, 1); sprintf(s, "%s %s %s", GN[g], SN[g][k], LANE[g][i]); if (k == 0 || i == 0) run(s, 0.6, f, -1, 0, 0); }
        } else {
            sprintf(s, "%s/%d_%s.wav", v[1], g + 1, SN[g][k]); for (i = 0; s[i]; i++) if (s[i] == ' ') s[i] = '_';
            f = fopen(s, "wb"); hdr(f, (uint32_t)(3 * 44100 / 256) * 256);
            run("", 0.05, 0, -1, 0, 0);
            i = g == 2 ? 36 : g == 3 ? 45 : 60;
            eng_note(g, i, 110, 1);
            sprintf(s, "%s %s", GN[g], SN[g][k]);
            run(s, 3, f, 172, g, i);
            fclose(f);
        }
    }
    /* the worst case: sixteen supersaw voices and every drum */
    om_init(); T->snd[8] = 0; T->snd[5] = 0;
    for (i = 0; i < 6; i++) { eng_note(8, 48 + i * 3, 110, 1); eng_note(5, 50 + i * 3, 110, 1); eng_note(4, 52 + i * 3, 110, 1); }
    for (i = 0; i < 8; i++) { eng_note(0, i, 110, 1); eng_note(1, i, 110, 1); }
    run("everything at once", 0.5, 0, -1, 0, 0);
    return 0;
}

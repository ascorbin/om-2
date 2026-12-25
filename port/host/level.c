/* ORIG's 32 sounds: how loud, which pitch, how long; for tools/orig_voices.py's gains. Raw audio of all on request */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "../../core/state.h"
int main(int c, char **v)
{
    static int32_t lr[512];
    static float x[44100 * 4];
    FILE *f = c > 1 ? fopen(v[1], "wb") : 0;
    int s, i, k, j;
    om_init();
    for (s = -3; s < 32; s++) {
        int g = s < 0 ? (s == -3 ? 4 : s == -2 ? 2 : 5) : 9, snd = s < 0 ? 0 : s, b = s < 0 ? (s == -2 ? 1 : 0) : s >> 3, n = b == 1 ? 40 : 64, N = 0;
        double best = 0, pk = 0, e, f0 = 0, m = 0, t60 = 0;
        T->pump = 0; T->vol[g] = 80; T->echo[g] = T->space[g] = 0; T->snd[g] = (uint8_t)snd; T->arp[g][0] = 0;
        for (k = 0; k < 500; k++) om_render(lr, 256);
        om_panic(); for (k = 0; k < 60; k++) om_render(lr, 256);
        for (k = 0; k < 600; k++) {
            if (k == 4) eng_note(g, n, 100, 1);
            if (k == 90) eng_note(g, n, 0, 0);
            om_render(lr, 256);
            for (i = 0; i < 256; i++) { x[N++] = (float)((lr[2 * i] + (double)lr[2 * i + 1]) / 2 / 8388608.0); if (f) { int16_t o = (int16_t)(x[N - 1] * 32767); fwrite(&o, 2, 1, f); } }
        }
        for (i = 0; i + 8820 < 44100; i += 2205) { for (e = 0, j = 0; j < 8820; j++) e += x[i + j] * x[i + j]; if (e > best) best = e; }
        for (i = 0; i < N; i++) pk = fmax(pk, fabs(x[i]));
        for (i = 0; i + 2048 < N; i += 1024) { for (e = 0, j = 0; j < 2048; j++) e += x[i + j] * x[i + j]; if (e / 2048 > best / 8820 * 1e-5) t60 = i / 44100.0; }
        for (j = 1700; j > 40; j--) { double a = 0, p = 0, q = 0; for (i = 12000; i < 16000; i++) { a += x[i] * x[i + j]; p += x[i] * x[i]; q += x[i + j] * x[i + j]; } a /= sqrt(p * q) + 1e-9; if (a > m) m = a; }
        for (j = 41; j < 1700; j++) { double a = 0, p = 0, q = 0; for (i = 12000; i < 16000; i++) { a += x[i] * x[i + j]; p += x[i] * x[i]; q += x[i + j] * x[i + j]; } a /= sqrt(p * q) + 1e-9; if (a > m * 0.97) { double B = a; int J = j; while (j < 1700 && j < J + 8) { double y = 0; p = q = 0; j++; for (i = 12000; i < 16000; i++) { y += x[i] * x[i + j]; p += x[i] * x[i]; q += x[i + j] * x[i + j]; } y /= sqrt(p * q) + 1e-9; if (y > B) { B = y; J = j; } } f0 = 44100.0 / J; break; } }
        printf("%2d %-12s rms %6.1f pk %6.1f f0 %6.1f (want %.0f) per %.2f len %.2f\n", s, s < 0 ? GN[g] : ON[s], 10 * log10(best / 8820 + 1e-12), 20 * log10(pk + 1e-9), f0, 440 * pow(2, (n - 69) / 12.0), m, t60);
    }
    return 0;
}

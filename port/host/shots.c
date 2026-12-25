/* every screen of OM-2 into one file of raw pictures, and how long each takes to draw */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../../core/om2.h"
#include "../../core/state.h"
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6; }
int main(int c, char **v)
{
    static const char *pg[] = {"fx", "keys", "env", "lfo", "glo", "arp", "midi", "play", "roll", "tools", "tracks", "tapes"};
    static int32_t lr[512];
    FILE *f = fopen(v[1], "wb");
    uint32_t ms = 1000;
    int i, k, n = 0;
    double worst = 0;
    int hits = 0;
    (void)c;
    om_init();
#define FR(name, frames) do { double t = 0, mx = 0; const uint16_t *p = 0; for (k = 0; k < (frames); k++) { double a; int r; if (hits && k == (frames) - hits) { om_key(7, 0, 0); om_key(7, 1, 110); } for (r = 0; r < 6; r++) om_render(lr, 256); ms += 33; a = now(); p = om_frame(ms); a = now() - a; t += a; if (a > mx) mx = a; } printf("%2d %-10s avg %.2f max %.2f ms\n", n++, name, t / (frames), mx); if (t / (frames) > worst) worst = t / (frames); fwrite(p, 2, 240 * 240, f); } while (0)
    for (i = 0; i < 12; i++) FR("start", i == 0 ? 6 : 9);
    om_show("home", 0, 0); om_button(B_PLAY_, 1); hits = 2;
    for (i = 0; i < 8; i++) { int g; hits = i & 1 ? 5 : 2; for (g = 0; g < NG; g++) { om_show("home", g, g == ORIG ? i * 4 : i); if (g != VIRUS && i & 1) for (k = 0; k < 60; k++) { ms += 33; om_frame(ms); } if (g == VIRUS) { while ((int)(eng_pos() / 16) != (i & 1)) om_render(lr, 256); } FR(GN[g], 12); } }
    om_key(7, 0, 0); hits = 0;
    if (c > 2) for (i = 0; i < 32; i++) { om_show("home", ORIG, i); for (k = 0; k < 60; k++) { ms += 33; om_frame(ms); } hits = 5; FR("orig32", 12); hits = 0; }
    for (i = 0; i < 12; i++) { om_show(pg[i], (i * 3 + 4) % NG, 1); if (i == 6) { om_midi(0x90, 61, 99); om_midi(0x94, 60, 99); } FR(pg[i], 20); }
    om_show("home", ORIG, 18); om_encoder(E_ALGO, 1); FR("list", 4);
    for (i = 0; i < 4; i++) { static const int gg[4] = {1, 2, 7, 7}; eng_play(0); om_set_current(i | 100 << 8); om_show("roll", gg[i], T->snd[gg[i]]); om_encoder(E_SELECT, i + 2); if (i & 1) om_encoder(E_ALGO, 0); FR("roll", 4); om_show("tracks", gg[i], T->snd[gg[i]]); FR("tracks", 4); }
    printf("worst %.2f ms\n", worst);
    fclose(f);
    return 0;
}

/* OM-2's sound: a sequencer, drums and voices made here on the spot, no samples; echo, space, filter, pump, limiter.
 * A block is up to eight steps of 32 frames. What changes slowly is worked out once a step, before the voices, so two
 * cores can share these. */
#define OM_SOUND
#include "state.h"
#include "patch.h"
#include "orig.h"
#define FS 44100.0f
#define CS 32
#define MAXC 8
#define NV 16
#define TSTEP ((f32)CS / FS)

typedef struct {
    uint8_t on, g, e, wet, snd, row, live, stage, core, slide;  /* stage 0 attack, 1 decay and sustain, 2 release, 3 faded out within some ms */
    uint8_t pend, pat, pslide, up;                       /* a note that takes a sounding voice over, at step pat of this block: the voice goes on */
    uint8_t start;                                  /* the step of this block it begins at */
    int16_t note, vel, key;
    int32_t pgate;
    int32_t gate;                                   /* frames until it is let go; -1 held by a key */
    uint32_t age, ph[7], ph2, ns, gr;
    f32 pitch, to, amp, fenv, menv, lfo, t, s1[2], s2[2], s3[2], s4[2], fm[2][6], last[2], tail[2], lp[2][2], gp, g1, ve, idx, c1;
} Voice;
static Voice vo[NV] OM_POOL;
typedef struct { uint8_t on, start, hp, burst; int32_t n; uint32_t ph, ph2, mp[6], ns; f32 f, sw, ks, tl, kt, nl, kn, f2, g, k, met, clk, lev, pl, pr, drv, cr, s1, s2, hold, fd, soft, sz, lp[2]; int32_t hc; uint8_t fat; } DV;      /* fd: 1 to 0, a hit that a new one of its kind pushes out, from step fat on */
static DV dv[2][8], dg_[2][8] OM_POOL;

/* ---- from the panel to the sound, and back ---- */
#define QN 64
static volatile uint32_t q_in[QN], q_out[QN];
static volatile uint32_t qi_w, qi_r, qo_w, qo_r;
static volatile int want_play = -1, want_tape = -1, want_off, sw_now;
volatile int om_editing;
static volatile int playing;
static volatile f32 pos_shown;
static f32 pos;                                     /* steps, 0..LEN */
static uint32_t ages;
static volatile uint32_t skip[4];
static uint32_t skip_w;

void eng_note(int g, int n, int v, int on)
{
    if (qi_w - qi_r >= QN) return;
    q_in[qi_w % QN] = (uint32_t)(n & 127) | (uint32_t)(v & 127) << 7 | (uint32_t)g << 14 | (uint32_t)(on != 0) << 18;
    qi_w = qi_w + 1;
}
int8_t om_scope[256];
volatile int om_scope_at;
uint32_t eng_held(int g) { uint32_t m = 0; int i; for (i = 0; i < NV; i++) if (vo[i].on && vo[i].g == g && vo[i].stage < 2) m |= 1u << ((uint32_t)vo[i].note % 24u); return m; }
static volatile f32 st_crack, st_roll;
void eng_storm(f32 crack, f32 roll) { if (crack < 0) { st_crack = st_roll = -1; return; } st_crack = crack; st_roll = roll; }
void eng_ring(int g, int snd, int n, int v, int steps)
{
    if (qi_w - qi_r >= QN) return;
    q_in[qi_w % QN] = (uint32_t)(n & 127) | (uint32_t)(v & 127) << 7 | (uint32_t)g << 14 | 1u << 18 | (uint32_t)(snd & 31) << 19 | (uint32_t)iclamp(steps, 1, 255) << 24;
    qi_w = qi_w + 1;
}
static void heard(int g, int n, int v)
{
    if (qo_w - qo_r >= QN) return;
    q_out[qo_w % QN] = (uint32_t)(n & 127) | (uint32_t)(v & 0x7FFF) << 7 | (uint32_t)g << 22;
    qo_w = qo_w + 1;
}
int eng_heard(int *g, int *n, int *v)
{
    uint32_t x;
    if (qo_r == qo_w) return 0;
    x = q_out[qo_r % QN];
    qo_r = qo_r + 1;
    *n = (int)(x & 127u); *v = (int)(x >> 7 & 0x7FFFu); *g = (int)(x >> 22);
    return 1;
}
void eng_all_off(void) { want_off = 1; }
void om_panic(void) { want_off = 2; want_play = 0; }
void eng_play(int on) { want_play = on; if (on) playing = 1; else playing = 0; }
int eng_playing(void) { return playing; }
f32 eng_pos(void) { return pos_shown; }
void eng_tape(int i) { want_tape = i == om_cur ? -1 : i; }
int eng_tape_next(void) { return want_tape; }
void eng_skip(int g, int n, int t) { skip[skip_w++ & 3u] = 0x80000000u | (uint32_t)g << 16 | (uint32_t)n << 8 | (uint32_t)t; }

/* ---- drums ---- */
/* a processor with too much to do: fewer voices for a while, never a stutter */
#define VMAX 12                                      /* sounding at once; the other places are for those on their way out */
static volatile int vmax = VMAX;
static int vrest;
static int lavg;                                     /* the load of the last blocks, times 8: one heavy block is no reason */
void om_load(int pct)
{
    lavg += imin(pct, 200) - lavg / 8;
    if (lavg > 84 * 8) { if (vmax > 5 && ++vrest > 6) { vmax = vmax - 1; vrest = 0; } }
    else if (lavg < 66 * 8 && vmax < VMAX) { if (++vrest > 170) { vmax = vmax + 1; vrest = 0; } }
    else vrest = 0;
}
FN f32 sclip(f32 x) { return x > 1.5f ? 1.0f : x < -1.5f ? -1.0f : x - x * x * x * (4.0f / 27.0f); }     /* clip()'s shape without its division */
volatile f32 eng_bend, eng_wheel;
static volatile int pedal;
static f32 bendn, whl;
void eng_pedal(int down) { pedal = down; }
static f32 kd(f32 sec) { return exp2x(-1.44269504f / (sec * FS)); }        /* per frame, to 1/e in sec */
static int force = -1;                              /* a sound other than the tape's, for one note */
static int sound_of(int g) { return force >= 0 ? force & (NSND(g) - 1) : T->snd[g] & (NSND(g) - 1); }
static void drum(int g, int l, int v, int at)
{
    const Drum *d = &DRUMS[g][l & 7];
    int s = sound_of(g);
    const Kit *k = &KITS[g][s];
    const uint8_t *kn = T->k[SL(g, s)];
    DV *x = &dv[g][l & 7];
    f32 a = (f32)kn[0] / 100, b = (f32)kn[1] / 100, c = (f32)kn[2] / 100, e = (f32)kn[3] / 100, ve = (f32)v / 127, tune, dec, pan, vq = 0.3f + 0.7f * ve * ve;
    int i;
    if (x->on) { dg_[g][l & 7] = *x; dg_[g][l & 7].fd = 1; dg_[g][l & 7].fat = (uint8_t)at; }      /* the old one fades under the new one, never cut */
    x->fd = 0; x->lp[0] = x->lp[1] = 0;
    x->start = (uint8_t)at;
    tune = exp2x((a - 0.5f) * 2.0f + ((f32)T->tune - 50) / 600.0f) * k->pitch;
    dec = exp2x((b - 0.5f) * 3.6f) * k->dec;
    x->f = d->f * tune; x->f2 = d->f2;
    x->sw = d->sw * k->sw * (g ? 1.0f : 0.45f + c * 1.1f); x->ks = kd(d->st * (l ? 1.0f : 0.7f + 0.6f * (1 - c)));
    x->tl = d->tl; x->kt = kd(clampf(d->td * dec, 0.004f, 3.0f));
    x->nl = d->nl * k->noise * (g ? 1.0f : 0.75f + c * 0.5f); x->kn = kd(clampf(d->nd * dec, 0.003f, 3.0f));
    {
        f32 fc = clampf(d->nf * k->bright * (g ? exp2x((a - 0.5f) * 2.2f) : exp2x((a - 0.5f) * 0.7f)) * (0.86f + 0.14f * ve), 200, 14000);
        x->g = tanx(PI * fc / FS); x->k = 1.0f / d->q;
    }
    x->met = d->met; x->clk = d->clk * k->clk * (0.3f + 1.4f * c) * (g ? 0.7f : l ? 0.8f : 0.42f);
    x->hp = d->hp; x->burst = d->burst;
    x->soft = g ? (l == 3 ? 0.62f : 0.75f) : l == 2 ? 0.42f : l == 7 ? 0.5f : 0.7f; x->sz = 0;      /* how much of the hiss at the very top is left */
    x->drv = (k->drive + (g ? 0.0f : e * e * 7.0f)) * (g == 0 && l == 0 ? 1.0f : 0.4f);      /* (the kick is what may growl; noise only crackles) */
    x->cr = g ? k->crush + e : 0.0f;
    x->lev = d->lev * (g ? 1.7f : l >= 5 ? 1.45f : 1.0f) * vq / (1.0f + 0.22f * x->drv);
    pan = clampf(d->pan * (g ? 0.2f + c * 1.6f : 0.8f), -0.95f, 0.95f);
    x->pl = sqrtfx(0.5f * (1 - pan)) * 1.414f; x->pr = sqrtfx(0.5f * (1 + pan)) * 1.414f;
    x->n = 0; x->ph = 0; x->ph2 = 0; x->s1 = x->s2 = 0; x->hc = 0; x->hold = 0;
    if (!x->ns) x->ns = 0x5A17u + (uint32_t)(g * 8 + l) * 7919u;
    if (!x->on) for (i = 0; i < 6; i++) x->mp[i] = hash32((uint32_t)i * 77u + (uint32_t)l);
    x->on = 1;
    /* a closed hat shuts the open one */
    if (g == 0 && l == 5) { dv[0][6].kn = minf(dv[0][6].kn, 0.9975f); }
    if (g == 1 && l == 0) { dv[1][1].kn = minf(dv[1][1].kn, 0.9975f); }
}
FN f32 sin32(uint32_t p)                 /* a sine near enough: 0.1 % */
{
    f32 x = (f32)(int32_t)p * (1.0f / 2147483648.0f), y = 4.0f * x * (1.0f - absf(x));
    return 0.225f * (y * absf(y) - y) + y;
}

/* ---- buffers: one set a core ---- */
static f32 bl[2][256], br[2][256], be[2][256], bs[2][256];
static f32 ta[2][CS], tb[2][CS];
static int32_t sa_[2][CS], sb_[2][CS];
static f32 ob[2][256];                              /* ORIG, before its chorus */
static DxCtl oc[MAXC];
static f32 vibr[MAXC], vib_ph;
static f32 pumpg[MAXC + 1], volg[NG], echog[NG], spaceg[NG];
static f32 gv[NG][MAXC + 1];                        /* a group's volume and the pump on it, from step to step */
static f32 pos_at[MAXC];                            /* the clock, in steps, for gates */
static int nc;

/* the LFO's own lowpass (TO: LOWPASS), the same for every group: open at the top of its wave, closing by up to seven octaves
 * as deep as DEPTH is. shut: 0..1 */
static f32 dshut[2][MAXC], dl_ph[2];                /* the drums have one LFO a group, running on */
static uint8_t dl_on[2];
OM_HOT static void lowpass(f32 *o, f32 *s, f32 shut)
{
    f32 g = tanx(PI * clampf(14000.0f * exp2x(shut * -6.8f), 60, 14000) / FS), r = g + 1.1f, a = g / (1 + g * r), s1 = s[0], s2 = s[1], q, v;
    int i;
    for (i = 0; i < CS; i++) { q = (o[i] - s2 - s1 * r) * a; v = s1 + q; s1 = v + q; q = v * g; o[i] = s2 + q; s2 += q + q; }
    if (!(absf(s1) + absf(s2) < 1e6f)) s1 = s2 = 0;
    s[0] = s1; s[1] = s2;
}
/* the six squares of the metal, once a block for all the hats and cymbals of a core */
static int8_t mb_[2][256] OM_POOL;                   /* (how many of the six are down) */
static uint8_t mb_ok[2];
static uint32_t mb_ph[2][6];
OM_HOT static const int8_t *metal(int core, int c)
{
    int8_t *o = mb_[core];
    int k, i;
    if (!mb_ok[core]) {
        static const uint32_t ST[6] = {32392262u, 48028189u, 58315023u, 82471209u, 85200802u, 126223410u};      /* 332.6 to 1296 Hz */
        for (i = 0; i < nc * CS; i++) {
            int n = 0;
            for (k = 0; k < 6; k++) n += (int)((mb_ph[core][k] += ST[k]) >> 31);
            o[i] = (int8_t)n;
        }
        mb_ok[core] = 1;
    }
    return o + c * CS;
}
OM_HOT static void drum_run(DV *x, int core, int g, int kick)
{
    int c, i, n0 = x->start;
    f32 cr = x->cr, *O = ta[core], *N = tb[core];
    int hold = cr > 0.02f ? 1 + (int)(cr * cr * 14.0f) : 1;
    f32 q = cr > 0.2f ? exp2x(9.0f - cr * 6.0f) : 0.0f, iq = q > 0 ? 1.0f / q : 0.0f;
    f32 a1 = 1.0f / (1.0f + x->g * (x->g + x->k));
    if (!x->on) return;
    x->start = 0;
    for (c = n0; c < nc; c++) {
        f32 vl = gv[g][c] * x->lev, dl = (gv[g][c + 1] - gv[g][c]) * x->lev / CS, e = echog[g], s = spaceg[g] * (kick ? 0.25f : 1.0f);
        f32 *L = bl[core] + c * CS, *R = br[core] + c * CS, *E = be[core] + c * CS, *S = bs[core] + c * CS;
        for (i = 0; i < CS; i++) O[i] = 0;
        if (x->tl > 0.0005f) {
            f32 sw_ = x->sw, tl = x->tl, f0 = x->f * (4294967296.0f / FS);
            uint32_t ph = x->ph;
            if (x->f2 > 0) { uint32_t p2 = x->ph2; for (i = 0; i < CS; i++) { f32 f = f0 * (1.0f + sw_); ph += (uint32_t)(int32_t)f; p2 += (uint32_t)(int32_t)(f * x->f2); O[i] = (sin32(ph) + sin32(p2) * 0.55f) * tl; sw_ *= x->ks; tl *= x->kt; } x->ph2 = p2; }
            else for (i = 0; i < CS; i++) { ph += (uint32_t)(int32_t)(f0 * (1.0f + sw_)); O[i] = sin32(ph) * tl; sw_ *= x->ks; tl *= x->kt; }
            if (kick && x->n < 64) for (i = 0; i < CS; i++) O[i] *= (f32)(x->n + i) * (1.0f / 64.0f);      /* (no edge at its start) */
            x->sw = sw_; x->tl = tl; x->ph = ph;
        }
        if (x->clk > 0 && x->n < 90) for (i = 0; i < CS && x->n + i < 90; i++) { int n = x->n + i; O[i] += x->clk * (1.0f - (f32)n * (1.0f / 90.0f)) * ((n < 64 ? 0.55f - 0.55f * sin32((uint32_t)n * 67108864u + 0x40000000u) : 0.0f) + ((f32)(int32_t)rng(&x->ns)) * (0.14f / 2147483648.0f)); }
        if (x->nl > 0.0005f) {
            f32 s1 = x->s1, s2 = x->s2, nl = x->nl, g_ = x->g, rr = g_ + x->k, kq = x->k;
            uint32_t s_ = x->ns;
            if (x->met > 1.5f) { uint32_t ia = (uint32_t)(int32_t)(x->f * (4294967296.0f / FS)), ib = (uint32_t)(int32_t)(x->f * 1.48f * (4294967296.0f / FS)); for (i = 0; i < CS; i++) { x->mp[4] += ia; x->mp[5] += ib; N[i] = ((int32_t)x->mp[4] < 0 ? -0.8f : 0.8f) + ((int32_t)x->mp[5] < 0 ? -0.8f : 0.8f); } }
            else {
                f32 z = (x->met > 0 ? 1.0f - x->met : 1.0f) * (1.0f / 2147483648.0f);
                for (i = 0; i < CS; i++) N[i] = (f32)(int32_t)rng(&s_) * z;
                if (x->met > 0) { const int8_t *M = metal(core, c); f32 y; z = x->met * 1.3f; y = 2.4f * z; z *= 0.8f; for (i = 0; i < CS; i++) N[i] += y - (f32)M[i] * z; }
                x->ns = s_;
            }
            { f32 z = x->sz, a = x->soft, up = 1.0f + (1.0f - a) * 0.5f; for (i = 0; i < CS; i++) { z += (N[i] - z) * a; N[i] = z * up; } x->sz = z; }
            for (i = 0; i < CS; i++) {               /* the filter, and its envelope */
                f32 q, v, w, e_ = nl;
                int n = x->n + i;
                q = (N[i] - s2 - s1 * rr) * a1; w = q;
                q *= g_; v = s1 + q; s1 = v + q; q = v * g_; s2 = s2 + q + q;
                if (x->burst) { if (x->burst == 1) { if (n < 1500) e_ *= 0.25f + 0.75f * (1.0f - (f32)(n % 500) * 0.002f); } else if (n < 700) e_ *= (f32)n * (1.0f / 700.0f); }
                O[i] += (x->hp ? w : v * kq) * e_;
                if (!(x->burst == 1 && n < 1500)) nl *= x->kn;
            }
            x->s1 = s1; x->s2 = s2; x->nl = nl;
        }
        x->n += CS;
        if (hold > 1) for (i = 0; i < CS; i++) { if (--x->hc <= 0) { x->hc = hold; x->hold = O[i]; } O[i] = x->hold; }
        if (q > 0) for (i = 0; i < CS; i++) O[i] = (f32)ifloor(O[i] * q + 0.5f) * iq;
        {
            f32 di = x->drv > 0.01f ? 1.0f + x->drv : 0.9f, dq = x->drv > 0.01f ? 1.0f + 0.12f * x->drv : 1.1f, pl = x->pl, pr = x->pr;
            vl *= dq; dl *= dq;
            if (dl_on[g]) lowpass(O, x->lp, dshut[g][c]);
            if (x->fd > 0 && c >= x->fat) { for (i = 0; i < CS; i++) { O[i] *= x->fd; x->fd = maxf(0, x->fd - 1.0f / 192.0f); } if (x->fd <= 0) x->on = 0; }
            for (i = 0; i < CS; i++) { f32 o; vl += dl; o = sclip(O[i] * di) * vl; O[i] = o; L[i] += o * pl; R[i] += o * pr; }
            if (e > 0) for (i = 0; i < CS; i++) E[i] += O[i] * e;
            if (s > 0) for (i = 0; i < CS; i++) S[i] += O[i] * s;
        }
        if (!x->on) break;
        if (x->tl < 0.0012f && x->nl < 0.0016f && x->n > 100) { x->on = 0; break; }
    }
}

/* ---- the played voices ---- */
static f32 GK[NG][MAXC][4];                         /* the groups' knobs, smoothed, 0..1 */
static f32 gks[NG][4];
static f32 lastp[NG];
static const f32 UN[8][7] = {{0}, {0}, {-1, 1}, {-1, 0.05f, 1}, {-1, -0.36f, 0.4f, 1}, {-1, -0.5f, 0.03f, 0.55f, 0.97f}, {-1, -0.62f, -0.2f, 0.24f, 0.6f, 0.98f}, {-1, -0.66f, -0.3f, 0.02f, 0.34f, 0.7f, 0.97f}};
/* A E I O U: three formants each, and how loud */
static const f32 VOW[5][6] = {{730, 1090, 2440, 1.0f, 0.55f, 0.18f}, {530, 1840, 2480, 1.0f, 0.42f, 0.24f}, {290, 2290, 3010, 1.0f, 0.30f, 0.26f}, {500, 880, 2410, 1.0f, 0.40f, 0.08f}, {320, 800, 2240, 1.0f, 0.24f, 0.06f}};

static int chord_of(int g, f32 k3, int i)           /* HAUS: the CHORD knob makes one key a chord */
{
    static const int8_t C[7][5] = {{0, -1}, {0, 7, -1}, {0, 3, 7, -1}, {0, 3, 7, 10, -1}, {0, 5, 7, 12, -1}, {0, 4, 7, 11, 14}, {0, 3, 7, 10, 14}};
    int k = g == HAUS ? iclamp((int)(k3 * 6.99f), 0, 6) : 0, j;
    for (j = 0; j <= i && j < 5; j++) if (C[k][j] < 0) return -1;
    return i < 5 ? C[k][i] : -1;
}
/* a note for a voice that sounds already: its waves, filters and level go on from where they are */
static void again(Voice *x, int tr, int n, int key, int v, int32_t gate, int live, int at, int slide)
{
    x->pend = 1; x->pat = (uint8_t)at; x->pslide = (uint8_t)slide; x->pgate = gate;
    x->to = (f32)(n + tr); x->note = (int16_t)n; x->key = (int16_t)key; x->vel = (int16_t)v; x->live = (uint8_t)live; x->wet = force >= 0; x->age = ++ages;
    if (x->stage == 3) x->stage = 2;
    lastp[x->g] = x->to;
}
OM_HOT static void begin(Voice *x)
{
    x->pend = 0; x->gate = x->pgate; x->slide = x->pslide;
    if (x->slide) return;
    x->stage = 0; x->up = 10;                        /* (the envelopes climb back within 7 ms) */
    if (T->glide[x->g] < 1 && !(x->e == 2 && GK[x->g][0][2] > 0.02f)) x->pitch = x->to;
}
static void start(int g, int key, int n, int v, int32_t gate, int live, int at)
{
    int s = sound_of(g), i, b = -1, cnt = 0, old = -1;
    int e = eid(g, s), row = rid(g, s);
    const Pat *p = &PAT[e - 2][row];
    Voice *x;
    if (p->poly == 1) {                              /* one voice: it goes on, sliding if the last note still held */
        for (i = 0; i < NV; i++) if (vo[i].on && vo[i].g == g) {
            x = &vo[i];
            if (x->snd != s) { x->stage = 3; continue; }
            again(x, p->tr, n, key, v, gate, live, at, x->stage < 2 && (x->gate < 0 || x->gate > at * CS) && (e == 3 || live));
            return;
        }
    }
    for (i = 0; i < NV; i++) if (vo[i].on && vo[i].g == g && vo[i].note == n && !(vo[i].live && vo[i].gate < 0 && !live)) {      /* the same note again */
        x = &vo[i];
        if (g == ORIG || x->snd != s || x->pend) { x->stage = 3; continue; }      /* (ORIG's are struck anew: the old one goes under) */
        again(x, p->tr, n, key, v, gate, live, at, 0);
        return;
    }
    for (i = 0; i < NV; i++) if (vo[i].on && vo[i].g == g) {
        if (vo[i].stage < 2) { cnt++; if (old < 0 || vo[i].age < vo[old].age) old = i; }
    }
    if (cnt >= p->poly && old >= 0) vo[old].stage = 3;
    for (i = 0; b < 0 && i < NV; i++) if (!vo[i].on) b = i;
    if (b < 0) {                                     /* the quietest one let go, or else the oldest */
        f32 m = 1e9f;
        for (i = 0; i < NV; i++) { f32 z = (vo[i].on ? 0.0f : 1e6f) + (vo[i].stage >= 2 ? vo[i].stage == 3 ? -20.0f : 0.0f : 10.0f) + vo[i].amp + (f32)(ages - vo[i].age) * -0.01f; if (z < m) { m = z; b = i; } }
    }
    x = &vo[b];
    if (x->on) { x->tail[0] += x->last[0]; x->tail[1] += x->last[1]; }
    x->last[0] = x->last[1] = 0;
    x->g = (uint8_t)g; x->e = (uint8_t)e; x->wet = force >= 0; x->snd = (uint8_t)s; x->row = (uint8_t)row; x->pend = x->up = 0; x->note = (int16_t)n; x->key = (int16_t)key; x->vel = (int16_t)v; x->gate = gate; x->live = (uint8_t)live; x->start = (uint8_t)at;
    x->stage = 0; x->slide = 0; x->age = ++ages; x->to = (f32)(n + p->tr);
    x->pitch = (T->glide[g] > 0 || (e == 2 && GK[g][0][2] > 0.02f)) && lastp[g] > 0 ? lastp[g] : x->to;
    lastp[g] = x->to;
    x->amp = 0; x->fenv = 1; x->menv = 1; x->t = 0; x->gp = 0; x->lfo = 0; x->g1 = 0; x->ve = (f32)v / 127; x->idx = -1; x->c1 = -1;
    for (i = 0; i < 2; i++) { int j; x->s1[i] = x->s2[i] = x->s3[i] = x->s4[i] = x->lp[i][0] = x->lp[i][1] = 0; for (j = 0; j < 6; j++) x->fm[i][j] = 0; }
    if (!x->ns) x->ns = 0xACE1u + (uint32_t)b * 104729u;
    for (i = 0; i < 7; i++) x->ph[i] = p->osc == O_FM || p->osc == O_ORG || p->n == 1 ? 0 : rng(&x->ns);
    x->ph2 = 0; x->gr = 0;
    if (g == ORIG) dx_note(b, s, n, v);
    x->on = 1;
}
static void trigger(int g, int n, int v, int32_t gate, int live, int at)
{
    int i, c;
    if (g < 2) { drum(g, n & 7, v, at); return; }
    for (i = 0; i < 5 && (c = chord_of(g, GK[g][0][2], i)) >= 0; i++) start(g, n, imin(127, n + c), v, gate, live, at);
}
static void release(int g, int n)
{
    int i;
    for (i = 0; i < NV; i++) if (vo[i].on && vo[i].live && vo[i].g == g && (vo[i].pend ? vo[i].pgate : vo[i].gate) < 0 && vo[i].key == n) {
        if (vo[i].pend) vo[i].pgate = 600; else vo[i].gate = vo[i].amp > 0 ? 0 : 600;      /* (a tap shorter than a block is still a note) */
    }
}

FN f32 saw32(uint32_t p, uint32_t inc, f32 iinc)      /* -1..1 rising, its corner rounded */
{
    f32 v = (f32)(int32_t)p * (1.0f / 2147483648.0f), t;
    uint32_t u = p + 0x80000000u;
    if (u < inc) { t = (f32)u * iinc; v -= t + t - t * t - 1.0f; }
    else if (u > 0u - inc) { t = (f32)(0u - u) * iinc; v -= 1.0f + t * t - t - t; }
    return v;
}
/* a step of a saw into a whole number sum (2^28 is 1): the ramp costs two additions a sample; the corner is rounded where
 * it falls (the same rounding as saw32's), once or twice a step instead of asked for at every sample */
OM_HOT static uint32_t saws(int32_t *o, uint32_t ph, uint32_t in, f32 iin, int neg)
{
    uint32_t u = ph + 0x80000000u, p = ph;
    int32_t i, k;
    if (neg) for (i = 0; i < CS; i += 4) { p += in; o[i] -= (int32_t)p >> 3; p += in; o[i + 1] -= (int32_t)p >> 3; p += in; o[i + 2] -= (int32_t)p >> 3; p += in; o[i + 3] -= (int32_t)p >> 3; }
    else for (i = 0; i < CS; i += 4) { p += in; o[i] += (int32_t)p >> 3; p += in; o[i + 1] += (int32_t)p >> 3; p += in; o[i + 2] += (int32_t)p >> 3; p += in; o[i + 3] += (int32_t)p >> 3; }
    for (k = 0; ; ) {                                /* the samples just before and just after each fall */
        uint32_t left = ~u, n = left < in ? 0u : left / in;      /* whole steps until it falls */
        f32 t, q;
        k += (int32_t)n;
        if (k > CS) break;
        u += (n + 1u) * in;                          /* just after it: 0..in */
        t = (f32)(int32_t)(u >> 1) * 2.0f * iin;
        if (k < CS) { q = 1 - t; q = q * q * 268435456.0f; o[k] += neg ? -(int32_t)q : (int32_t)q; }
        if (k > 0) { q = t * t * 268435456.0f; o[k - 1] -= neg ? -(int32_t)q : (int32_t)q; }
        k++;
    }
    return p;
}
static const f32 GG[10] = {1, 1, 1.05f, 1.15f, 2.3f, 2.5f, 2.4f, 1.9f, 1.8f, 1.0f}, CG[7] = {1, 0.72f, 0.58f, 0.5f, 0.5f, 0.46f, 0.46f};      /* how loud a group is; fewer for a chord's many */
FN f32 env_t(int v, f32 lo, f32 oct) { return lo * exp2x((f32)v * 0.01f * oct); }

FN f32 glide_of(int g) { return (f32)T->glide[g] * 0.01f; }
/* a voice of ORIG: orig.c makes the sound; the envelope, the LFO and the place are the pages' */
OM_HOT static void orig_run(Voice *x, int core, f32 kA, f32 kD, f32 sus, f32 kR)
{
    const uint8_t *LF = T->lfo[SL(ORIG, x->snd)];
    int c, i, st = x->start;
    f32 *A = ta[core], ve = (f32)x->vel / 127, dep = (f32)LF[2] * 0.01f;
    ve = 0.35f + 0.65f * ve * ve;
    x->start = 0;
    for (c = st; c < nc; c++) {
        DxCtl q = oc[c];
        f32 lv, pit = 0, pit0 = 0, lev = 1, g0, g1, dg, pg, pd, vl, gl = glide_of(ORIG);
        x->lfo += TSTEP * 0.05f * exp2x((f32)LF[1] * 0.09f); if (x->lfo > 1) x->lfo -= 1;
        lv = LF[0] == 0 ? sint(x->lfo) : LF[0] == 1 ? 1 - 4 * absf(fr(x->lfo + 0.75f) - 0.5f) : LF[0] == 2 ? 1 - 2 * x->lfo : x->lfo < 0.5f ? 1.0f : -1.0f;
        lv *= dep;
        if (x->live) pit0 = bendn + whl * whl * 0.6f * vibr[c];
        if (LF[3] == 0) pit = lv * lv * (lv < 0 ? -12.0f : 12.0f);
        else if (LF[3] == 1) q.bright += lv * 3.0f;
        else if (LF[3] == 2) q.dec *= exp2x(-lv * 2.0f);
        else if (LF[3] == 3) lev = 1 - dep * 0.5f + lv * 0.5f;
        if (gl > 0.02f) x->pitch += (x->to - x->pitch) * (1 - exp2x(-1.44f * TSTEP / (0.004f * exp2x(gl * 6.6f)))); else x->pitch = x->to;
        if (x->gate > 0) { x->gate -= CS; if (x->gate < 0) x->gate = 0; }
        if (x->gate == 0 && x->stage < 2 && !(x->live && pedal)) x->stage = 2;
        if (x->stage == 0) { x->amp += kA; if (x->amp >= 1) { x->amp = 1; x->stage = 1; } }
        else if (x->stage == 1) x->amp += (sus - x->amp) * kD;
        else x->amp -= x->amp * (x->stage == 3 ? 0.16f : kR);
        x->gp = lev;
        g0 = x->g1; g1 = x->amp * lev * ve; x->g1 = g1;
        if (!dx_run((int)(x - vo), 440 * exp2x((clampf(x->pitch + pit + pit0 + ((f32)T->tune - 50) * 0.02f, 0, 132) - 69) * (1.0f / 12.0f)), x->stage >= 2, &q, A) || (x->stage >= 2 && x->amp < 0.0016f)) { x->on = 0; g1 = 0; }
        pg = gv[ORIG][c]; pd = (gv[ORIG][c + 1] - pg) / CS; dg = (g1 - g0) / CS;
        vl = dx_gain(x->snd) * 0.62f;
        if (LF[3] == 5 && dep > 0.005f) lowpass(A, x->lp[0], 0.5f * (dep - lv));
        {
            f32 pan = LF[3] == 4 ? lv : 0, pl = vl * (1 - maxf(pan, 0)), pr = vl * (1 + minf(pan, 0)), l = 0, r = 0, ech = echog[ORIG] * vl, rev = spaceg[ORIG] * vl;
            f32 *L = bl[core] + c * CS, *R = br[core] + c * CS, *EE = be[core] + c * CS, *S = bs[core] + c * CS, *O = ob[core] + c * CS;
            for (i = 0; i < CS; i++) { f32 o; g0 += dg; pg += pd; o = A[i] * g0 * pg; l = o * pl; r = o * pr; L[i] += l; R[i] += r; O[i] += o * vl; EE[i] += o * ech; S[i] += o * rev; }
            x->last[0] = l; x->last[1] = r;
        }
        if (!x->on) { x->last[0] = x->last[1] = 0; break; }
    }
}
/* its CHORUS: the sum, delayed by a few ms that drift, a copy to each side */
#define CHO_N 512
static int16_t cho[CHO_N] OM_POOL;
static uint32_t cho_w;
static f32 cho_ph;
static void chorus(f32 *l, f32 *r, int n)
{
    f32 k = GK[ORIG][0][3], wet = k * 0.75f, less = 0.25f * k, t0, t1, lf;
    int i;
    cho_ph = fr(cho_ph + 0.55f * (f32)n / FS);
    lf = sint(cho_ph);
    t0 = 240.0f + 150.0f * lf; t1 = 240.0f - 150.0f * lf;
    for (i = 0; i < n; i++, cho_w++) {
        f32 o = ob[0][i] + ob[1][i], a, c;
        int q;
        cho[cho_w & (CHO_N - 1)] = (int16_t)clampf(o * 12000.0f, -32000.0f, 32000.0f);
        if (wet < 0.004f) continue;
        q = (int)t0; a = (f32)cho[(cho_w - (uint32_t)q) & (CHO_N - 1)]; a += ((f32)cho[(cho_w - (uint32_t)q - 1u) & (CHO_N - 1)] - a) * (t0 - (f32)q);
        q = (int)t1; c = (f32)cho[(cho_w - (uint32_t)q) & (CHO_N - 1)]; c += ((f32)cho[(cho_w - (uint32_t)q - 1u) & (CHO_N - 1)] - c) * (t1 - (f32)q);
        l[i] += a * (wet / 12000.0f) - o * less; r[i] += c * (wet / 12000.0f) - o * less;
    }
}

OM_HOT static void voice_run(Voice *x, int core)
{
    const Pat *p = &PAT[x->e >= 2 ? x->e - 2 : 0][x->row];
    const uint8_t *E = T->env[SL(x->g, x->snd)], *LF = T->lfo[SL(x->g, x->snd)];
    int g = x->e, u = x->g, sn = x->row, c, i, j, n = p->n, st, ch, wide = n > 1;
    f32 kA = TSTEP / env_t(E[0], 0.0012f, 11.6f), kD, sus = (f32)E[2] * 0.01f, kR = 1 - exp2x(-TSTEP * 1.44f * 3 / env_t(E[3], 0.006f, 10.0f)); 
    f32 *A = ta[core], *B = tb[core], snr = 0;
    int32_t *SA = sa_[core], *SB = sb_[core];
    int sums = 0;
    sus *= sus;
    kD = 1 - exp2x(-TSTEP * 1.44f * 2.2f / env_t(E[1], 0.02f, 8.6f));
    if (x->tail[0] != 0 || x->tail[1] != 0) {
        f32 a = x->tail[0], b = x->tail[1];
        for (i = 0; i < nc * CS; i++) { bl[core][i] += a; br[core][i] += b; a *= 0.985f; b *= 0.985f; }
        if (absf(a) + absf(b) < 1e-4f) a = b = 0;
        x->tail[0] = a; x->tail[1] = b;
    }
    if (!x->on) return;
    if (u == ORIG) { orig_run(x, core, kA, kD, sus, kR); return; }
    st = x->start; x->start = 0;
    for (c = st; c < nc; c++) {
        f32 k0 = GK[u][c][0], k1 = GK[u][c][1], k2 = GK[u][c][2], k3 = GK[u][c][3], lv, dep = (f32)LF[2] * 0.01f, pit = 0, lev = 1, pan = 0;
        f32 cut, res = p->res, fe = p->env, drv = p->drive, sub = p->sub, det = p->det, width = 0.8f, noi = p->noise, sync = 0, fmi = p->b, wt = p->b, amp1, gain, ve, hz, base, vow = 0, rev = x->wet ? 0.9f : spaceg[u], ech = x->wet ? 0.8f : echog[u], g0, g1, fc, fg, rob = 0;
        uint32_t inc[7];
        f32 iinc[7];
        if (x->pend && c >= x->pat) begin(x);
        if (!x->pend) x->ve += ((f32)x->vel / 127 - x->ve) * 0.22f;
        ve = x->ve;
        if (x->up) { x->up--; x->fenv += (1 - x->fenv) * 0.35f; x->menv += (1 - x->menv) * 0.35f; }
        /* the LFO */
        x->lfo += TSTEP * 0.05f * exp2x((f32)LF[1] * 0.09f); if (x->lfo > 1) x->lfo -= 1;
        lv = LF[0] == 0 ? sint(x->lfo) : LF[0] == 1 ? 1 - 4 * absf(fr(x->lfo + 0.75f) - 0.5f) : LF[0] == 2 ? 1 - 2 * x->lfo : x->lfo < 0.5f ? 1.0f : -1.0f;
        lv *= dep;
        if (x->live) pit += bendn + whl * whl * 0.6f * vibr[c];
        if (LF[3] == 0) pit += lv * lv * (lv < 0 ? -12.0f : 12.0f);
        else if (LF[3] == 1) k0 = sat(k0 + lv * 0.5f);
        else if (LF[3] == 2) k1 = sat(k1 + lv * 0.5f);
        else if (LF[3] == 3) lev = 1 - dep * 0.5f + lv * 0.5f;
        else if (LF[3] == 4) pan = lv;
        /* pitch */
        {
            f32 gl = (f32)T->glide[u] * 0.01f, tau;
            if (g == 2) gl = maxf(gl, k2);
            if (x->slide && g == 3) gl = maxf(gl, 0.3f);
            if (g == 3 && sn == 2) gl = maxf(gl, 0.36f);
            if (gl > 0.02f) { tau = 0.004f * exp2x(gl * 6.6f); x->pitch += (x->to - x->pitch) * (1 - exp2x(-1.44f * TSTEP / tau)); } else x->pitch = x->to;
        }
        cut = k0; fc = 0;
        gain = p->gain * GG[g] * (0.35f + 0.65f * ve * ve) * (g == 4 ? CG[iclamp((int)(k2 * 6.99f), 0, 6)] : 1.0f);
        switch (g) {                                 /* what each group's four knobs do */
        case 2: sub = sub * 0.4f + k1 * 1.1f; drv += k3 * k3 * 7; fe *= 0.6f + ve * 0.5f; width = 0.25f; if (p->osc == O_FM) fmi *= 0.4f + k0 * 1.4f; break;
        case 3: res = 0.1f + k1 * 0.86f + p->res * 0.5f; fe += k2 * 5.0f; if (ve > 0.82f) { fe += 0.9f; gain *= 1.12f; } width = 0.3f; break;
        case 4: sub = 0; width = k3; fmi *= 0.3f + k0 * 1.5f * (0.4f + 0.6f * ve); fe *= 0.5f + 0.6f * ve; break;
        case 5: det *= k1 * 2; sync = k2; width = k3; fe *= 0.6f + 0.5f * ve; break;
        case 6: vow = k0; rob = k3; pit += (f32)ifloor((k2 - 0.5f) * 24 + 0.5f); width = 0.6f; break;
        default: det *= 0.2f + k1 * 1.7f; width = 0.3f + 0.7f * k1; wt = k2; rev += k3 * k3 * 0.8f; if (p->flt == F_VOX) vow = k2; if (p->osc == O_SAW && n > 1) sub = k2; if (p->flt == F_LP4 && n == 1) { sub = 0.4f; res = 0.1f + k2 * 0.7f; } break;
        }
        /* what moves by itself */
        {
            fc = 150 * exp2x(cut * 6.6f);
            switch (p->mot) {
            case M_BEND: if (g == 5) pit += x->menv * -7; break;
            case M_TALK: vow = fr(vow + 0.5f + 0.42f * sint(pos_at[c] * 0.125f) + 0.13f * sint(pos_at[c] * 0.25f)); break;
            case M_SIREN: pit += 5 * sint(x->t * (0.6f + k1 * 5)); break;
            default: break;
            }
            fc = maxf(fc, 60) * exp2x(p->cut + fe * x->fenv * x->fenv + (g == 3 || g == 2 ? 0.0f : (x->pitch - 60) * 0.025f));
            fc = clampf(fc, 30, 15000);
        }
        x->t += TSTEP;
        /* the envelopes */
        if (g == 3) x->fenv -= x->fenv * (1 - exp2x(-1.44f * TSTEP / env_t((int)(k3 * 100), 0.045f, 5.0f)));
        else if (g == 4) x->fenv -= x->fenv * (1 - exp2x(-1.44f * TSTEP / env_t((int)(k1 * 100), 0.03f, 5.6f)));
        else x->fenv -= x->fenv * kD * 1.3f;
        x->menv -= x->menv * (TSTEP / 0.045f);
        if (x->gate > 0) { x->gate -= CS; if (x->gate < 0) x->gate = 0; }
        if (x->gate == 0 && x->stage < 2 && !(x->live && pedal)) x->stage = 2;
        if (x->stage == 0) { x->amp += kA; if (x->amp >= 1) { x->amp = 1; x->stage = 1; } }
        else if (x->stage == 1) x->amp += (sus - x->amp) * (g == 4 ? kD * (0.4f + 1.4f * (1 - k1)) : kD);
        else if (x->stage == 3) x->amp -= x->amp * 0.16f;
        else x->amp -= x->amp * (g == 4 ? kR * (0.5f + 1.2f * (1 - k1)) : kR);
        amp1 = x->amp;
        if (p->mot == M_GATE || g == 6) {            /* the chopper */
            static const uint8_t PATT[2] = {0xB6, 0xDB};
            f32 q = pos_at[c], d = g == 6 ? (p->mot == M_GATE ? maxf(k1, 0.3f) : k1) : g == 5 ? 0.85f : 0.5f + 0.5f * k2, z = fr(q);
            int s8 = ifloor(q) & 7, open = p->mot == M_GATE ? PATT[g == 8] >> s8 & 1 : fr(q * (k1 > 0.6f ? 1.0f : 0.5f)) < 0.5f;
            if (p->mot == M_GATE) open = open && z < 0.72f;
            lev *= 1 - d * (open ? 0.0f : 1.0f);
        }
        x->gp += ((lev) - x->gp) * (x->gp == 0 ? 1.0f : 0.5f);
        g0 = x->g1; g1 = amp1 * x->gp * gain; x->g1 = g1;      /* (the loudness of a key goes in here too: it never jumps) */
        if (!x->pend && x->stage >= 2 && amp1 < 0.0016f) { x->on = 0; g1 = 0; }
        /* the oscillators, two buffers if they are wide */
        base = x->pitch + pit + ((f32)T->tune - 50) * 0.02f;
        if (rob > 0.02f && g == 6) base = mixf(base, (f32)(T->root + 45), rob > 0.9f ? 1.0f : 0.0f);
        hz = 440 * exp2x((base - 69) * (1.0f / 12.0f));
        hz = clampf(hz, 8, 9000);
        for (j = 0; j < n; j++) {
            f32 h = hz * (1 + UN[n][j] * det * 0.0578f);
            if (p->a > 6 && p->osc == O_SAW && (j & 1)) h *= p->a > 10 ? 2.0f : 1.4983f;
            inc[j] = (uint32_t)(int32_t)(minf(h, 14000) * (4294967296.0f / FS)); iinc[j] = 1.0f / (f32)(int32_t)(inc[j] | 1u);
        }
        for (i = 0; i < CS; i++) A[i] = B[i] = 0;
        ch = wide ? 2 : 1; sums = 0;
        for (j = 0; j < n; j++) {
            f32 *O = (j & 1) ? B : A;
            uint32_t ph = x->ph[j], in = inc[j];
            f32 ii = iinc[j], nr = n == 1 ? 1.0f : n == 2 ? 0.8f : n < 5 ? 0.62f : 0.48f;
            switch (p->osc) {
            case O_SAW:
                if (sync > 0.02f) { f32 ra = 1 + sync * 3.5f + (sn == 4 ? x->fenv * 2 * sync : 0), dw = (f32)(int32_t)in * (2.0f / 4294967296.0f) * ra * 0.5f, iw = 1 / dw; for (i = 0; i < CS; i++) { f32 z = (f32)(ph >> 1) * (1.0f / 2147483648.0f), w = z * ra; ph += in; w -= (f32)(int32_t)w; { f32 v = w * 2 - 1, q; if (w < dw) { q = w * iw; v -= q + q - q * q - 1; } else if (w > 1 - dw) { q = (1 - w) * iw; v -= 1 + q * q - q - q; } w = v; } O[i] += w * (1 - z * z) * minf(1, z * 14) * nr; } }
                else { if (!sums) { for (i = 0; i < CS; i++) SA[i] = SB[i] = 0; } sums = 1; snr = nr; ph = saws((j & 1) ? SB : SA, ph, in, ii, 0); }
                break;
            case O_PULSE: {
                f32 wd = clampf(p->a + p->b * sint(x->t * 0.7f + (f32)j * 0.3f) + (g == 8 ? (k2 - 0.5f) * 0.5f : 0), 0.06f, 0.94f);
                uint32_t o2 = (uint32_t)(wd * 65535.0f) << 16;
                if (sync > 0.02f) { f32 ra = 1 + sync * 3.5f; for (i = 0; i < CS; i++) { f32 z = (f32)(ph >> 1) * (1.0f / 2147483648.0f), w = z * ra; ph += in; w -= (f32)(int32_t)w; O[i] += (w < wd ? 1.0f : -1.0f) * (1 - z * z) * minf(1, z * 14) * nr; } }
                else { int32_t *Q = (j & 1) ? SB : SA; if (!sums) { for (i = 0; i < CS; i++) SA[i] = SB[i] = 0; } sums = 1; snr = nr * 0.9f; saws(Q, ph + o2, in, ii, 1); ph = saws(Q, ph, in, ii, 0); }
                break; }
            case O_FM: {
                f32 id = fmi * (0.12f + x->fenv * (g == 4 ? 1.0f : 1.2f)) * (1.0f / TAU) * 65536.0f;
                uint32_t mi = (uint32_t)(int32_t)minf((f32)(int32_t)in * p->a, 1.9e9f), m = x->ph[j + 2];
                f32 i0 = x->idx < 0 ? id : x->idx, di = (id - i0) / CS;
                if (j == n - 1) x->idx = id;
                id = i0;
                for (i = 0; i < CS; i++) { ph += in; m += mi; id += di; O[i] += sin32(ph + (uint32_t)(int32_t)(sin32(m) * id) * 65536u) * nr; }
                x->ph[j + 2] = m;
                break; }
            case O_ORG: {
                f32 c1 = x->menv * 0.8f, a2 = p->b, a3 = p->a * (0.3f + k0), d1;
                if (x->c1 < 0) x->c1 = c1;
                d1 = (c1 - x->c1) / CS; c1 = x->c1; x->c1 += d1 * CS;
                for (i = 0; i < CS; i++) { ph += in; c1 += d1; O[i] += (sin32(ph) + a2 * 0.6f * sin32(ph * 2u) + a3 * 0.5f * sin32(ph * 3u) + a3 * 0.35f * sin32(ph * 4u) + c1 * sin32(ph * 6u)) * 0.62f; }
                break; }
            case O_WT: {                             /* from a sine over a folded one to a saw and a thin buzz */
                f32 w = sat(wt + 0.12f * sint(x->t * 0.31f)) * 3; int seg = imin(2, (int)w); f32 z = w - (f32)seg;
                for (i = 0; i < CS; i++) {
                    f32 a, b; ph += in; a = sin32(ph);
                    if (seg == 0) { b = sin32((uint32_t)(int32_t)(a * 24000.0f) * 65536u); }
                    else if (seg == 1) { a = sin32((uint32_t)(int32_t)(a * 24000.0f) * 65536u); b = saw32(ph, in, ii); }
                    else { b = sin32(ph * 5u) * (0.5f - 0.5f * (f32)(int32_t)ph * (1.0f / 2147483648.0f)) * 1.4f; a = saw32(ph, in, ii); }
                    O[i] += (a + (b - a) * z) * nr;
                }
                break; }
            case O_GRAIN: {                          /* little sine clouds, each at its own octave */
                uint32_t gi = (uint32_t)(int32_t)((9 + 26 * k2) * (1 + (f32)j * 0.13f) * (4294967296.0f / FS)), gp = x->gr + (uint32_t)j * 0x40000000u, wrap;
                static const uint8_t MU[8] = {1, 2, 2, 3, 4, 1, 6, 4};
                uint32_t sel = hash32((x->ph2 >> (j * 8) & 255u) + (uint32_t)j * 31u + x->age);
                wrap = gp;
                for (i = 0; i < CS; i++) { f32 z; ph += in * MU[sel & 7u]; gp += (uint32_t)(int32_t)((f32)(int32_t)gi); z = (f32)(gp >> 1) * (1.0f / 2147483648.0f); z = z * (1 - z) * 4; O[i] += sin32(ph) * z * z * 0.8f; if (gp < wrap) { sel = sel * 1103515245u + 12345u; sel ^= sel >> 13; ph = 0; x->ph2 += 1u << (j * 8); } wrap = gp; }
                if (j == n - 1) x->gr = gp - (uint32_t)j * 0x40000000u;
                break; }
            default: break;
            }
            x->ph[j] = ph;
        }
        if (sums) {
            snr *= 1.0f / 268435456.0f;
            for (i = 0; i < CS; i++) A[i] = (f32)SA[i] * snr;
            if (wide) for (i = 0; i < CS; i++) B[i] = (f32)SB[i] * snr;
        }
        if (sub > 0.01f && p->osc != O_NOISE) {      /* a sine under it (an octave down for the wide ones) */
            uint32_t in = g == 2 || g == 3 ? inc[0] : inc[0] >> 1, ph = x->ph[6];
            if (n == 7 || (p->osc == O_FM && n > 4)) ph = x->ph2;
            for (i = 0; i < CS; i++) { f32 o; ph += in; o = sin32(ph) * sub; A[i] += o; if (wide) B[i] += o; }
            if (n == 7 || (p->osc == O_FM && n > 4)) x->ph2 = ph; else x->ph[6] = ph;
        }
        if (noi > 0.005f) { uint32_t s = x->ns; for (i = 0; i < CS; i++) { f32 o = (f32)(int32_t)rng(&s) * noi * (1.0f / 2147483648.0f); A[i] += o; if (wide) B[i] += (f32)(int32_t)rng(&s) * noi * (1.0f / 2147483648.0f); } x->ns = s; }
        /* the filter */
        if (p->flt == F_VOX) {
            f32 w = clampf(vow, 0, 0.999f) * 4, z; int a = (int)w, m; z = w - (f32)a; m = imin(4, a + 1);
            for (j = 0; j < ch; j++) {
                f32 *O = j ? B : A, *s = x->fm[j], a1[3], a2[3], a3[3], kk[3], gg[3];
                int q;
                for (q = 0; q < 3; q++) {
                    f32 f = mixf(VOW[a][q], VOW[m][q], z) * (1 + (k2 - 0.5f) * (g == 6 ? 0.5f : 0.0f)), t = tanx(PI * minf(f, 9000) / FS);
                    kk[q] = q ? 0.09f : 0.13f; a1[q] = 1 / (1 + t * (t + kk[q])); a2[q] = t * a1[q]; a3[q] = t * a2[q]; gg[q] = mixf(VOW[a][3 + q], VOW[m][3 + q], z) * kk[q];
                }
                for (i = 0; i < CS; i++) {
                    f32 in = O[i], o = in * 0.03f, v1, v2, v3;
                    for (q = 0; q < 3; q++) { v3 = in - s[q * 2 + 1]; v1 = a1[q] * s[q * 2] + a2[q] * v3; v2 = s[q * 2 + 1] + a2[q] * s[q * 2] + a3[q] * v3; s[q * 2] = 2 * v1 - s[q * 2]; s[q * 2 + 1] = 2 * v2 - s[q * 2 + 1]; o += v1 * gg[q] * 1.5f; }
                    O[i] = o * 1.6f;
                }
            }
            if (rob > 0.02f && g == 6) {             /* the robot: rung by a square, in coarse steps */
                uint32_t ph = x->gr, in = (uint32_t)(int32_t)((50 + 90 * rob) * (4294967296.0f / FS));
                f32 q = 6 + 60 * (1 - rob), iq = 1 / q;
                for (i = 0; i < CS; i++) { f32 r = (ph += in) >> 31 ? 1 - rob * 0.9f : 1; A[i] = (f32)ifloor(A[i] * r * q + 0.5f) * iq; if (wide) B[i] = (f32)ifloor(B[i] * r * q + 0.5f) * iq; }
                x->gr = ph;
            }
        } else if (p->flt != F_OFF) {
            f32 k = 2 - 1.96f * clampf(res, 0, 0.985f), a1, b1 = 0, r1, r2 = 0;
            fg = tanx(PI * fc / FS);
            r1 = fg + k; a1 = fg / (1 + fg * r1);
            if (p->flt == F_LP4) { r2 = fg + 1.7f; b1 = fg / (1 + fg * r2); }
            for (j = 0; j < ch; j++) {
                f32 *O = j ? B : A, s1 = x->s1[j], s2 = x->s2[j], s3 = x->s3[j], s4 = x->s4[j], q, v, w;
                if (p->flt == F_LP4) for (i = 0; i < CS; i++) {
                    q = (O[i] - s4 - s3 * r2) * b1; v = s3 + q; s3 = v + q; q = v * fg; w = s4 + q; s4 = w + q;
                    q = (w - s2 - s1 * r1) * a1; v = s1 + q; s1 = v + q; q = v * fg; w = s2 + q; s2 = w + q;
                    if (s1 > 2.4f) s1 = 2.4f; else if (s1 < -2.4f) s1 = -2.4f;
                    O[i] = w;
                } else if (p->flt == F_BP) {
                    f32 z = 0.4f + k * 0.6f;
                    for (i = 0; i < CS; i++) { q = (O[i] - s2 - s1 * r1) * a1; v = s1 + q; s1 = v + q; q = v * fg; s2 = s2 + q + q; O[i] = v * z; }
                } else for (i = 0; i < CS; i++) { q = (O[i] - s2 - s1 * r1) * a1; v = s1 + q; s1 = v + q; q = v * fg; w = s2 + q; s2 = w + q; O[i] = w; }
                if (!(absf(s1) + absf(s2) + absf(s3) + absf(s4) < 1e6f)) s1 = s2 = s3 = s4 = 0;
                x->s1[j] = s1; x->s2[j] = s2; x->s3[j] = s3; x->s4[j] = s4;
            }
        }
        if (LF[3] == 5 && dep > 0.005f) { lowpass(A, x->lp[0], 0.5f * (dep - lv)); if (wide) lowpass(B, x->lp[1], 0.5f * (dep - lv)); }
        /* drive, place, level */
        {
            f32 pg = gv[u][c], pd = (gv[u][c + 1] - pg) / CS, vl = 0.62f, d = 1 + drv, dn = (1 + 0.1f * drv) / (0.6f + 0.4f * d), dg = (g1 - g0) / CS, a = g0;
            f32 mid = 1 - 0.5f * width, sid = 0.5f * width, pl = vl * (1 - maxf(pan, 0)), pr = vl * (1 + minf(pan, 0)), l = 0, r = 0;
            f32 *L = bl[core] + c * CS, *R = br[core] + c * CS, *EE = be[core] + c * CS, *S = bs[core] + c * CS;
            /* (volume and envelope in one ramp: a pair of ramps would bend by a hundredth of nothing) */
            a = a * pg * dn; dg = ((g0 + dg * CS) * (pg + pd * CS) * dn - a) / CS;
            ech *= vl; rev *= vl;
            if (!wide) {
                for (i = 0; i < CS; i++) { f32 o; a += dg; o = sclip(A[i] * d) * a; A[i] = o; L[i] += o * pl; R[i] += o * pr; }
                l = A[CS - 1] * pl; r = A[CS - 1] * pr;
                if (ech > 0) for (i = 0; i < CS; i++) EE[i] += A[i] * ech;
                if (rev > 0) for (i = 0; i < CS; i++) S[i] += A[i] * rev;
            } else {
                f32 cr_ = (1 - width) * 0.5f;
                mid = (mid + sid) * pl; sid = cr_ * pl; pl = (1 - 0.5f * width + 0.5f * width) * pr; pr = cr_ * pr;
                for (i = 0; i < CS; i++) { f32 o, q; a += dg; o = sclip(A[i] * d) * a; q = sclip(B[i] * d) * a; A[i] = o; B[i] = q; L[i] += o * mid + q * sid; R[i] += q * pl + o * pr; }
                l = A[CS - 1] * mid + B[CS - 1] * sid; r = B[CS - 1] * pl + A[CS - 1] * pr;
                ech *= 0.6f; rev *= 0.6f;
                if (ech > 0) for (i = 0; i < CS; i++) EE[i] += (A[i] + B[i]) * ech;
                if (rev > 0) for (i = 0; i < CS; i++) S[i] += (A[i] + B[i]) * rev;
            }
            x->last[0] = l; x->last[1] = r;
        }
        if (!x->on) { x->last[0] = x->last[1] = 0; break; }
    }
}

/* ---- the sequencer ---- */
static struct { int g, n; int16_t note[8]; uint8_t vel[8]; int k; f32 clk; } arp = {-1, 0, {0}, {0}, 0, 0};
static f32 freec, pump_e, pump_s;                    /* the pump as it should be, and as it goes there: in some ms, not at once */
static uint32_t dice = 4711;                         /* another throw for every pass */
static int clk_n = -1;                              /* the click: where in this block it begins */
static f32 clk_f, clk_e, clk_p;
static f32 trig(int s, f32 sw) { return (f32)s + (s & 1 ? sw : 0.0f); }
static int muted(int g) { return T->mute[g] || (om_solo >= 0 && om_solo != g); }
static void kick(void) { pump_e = 1; }

static void arp_step(int c, f32 fps)
{
    static const f32 RATE[4] = {4, 2, 1, 0.5f};
    const uint8_t *a;
    f32 r, q;
    int n, m, i, j, t, no;
    if (arp.g < 0 || !arp.n) { arp.k = 0; return; }
    a = T->arp[arp.g];
    r = RATE[a[1] & 3];
    q = pos_at[c] / r;
    if (ifloor(q) == ifloor(arp.clk) && arp.k) { return; }
    arp.clk = q;
    n = arp.n * iclamp(a[2], 1, 3);
    i = arp.k++;
    m = a[0];
    j = m == 1 ? i % n : m == 2 ? n - 1 - i % n : m == 3 ? (n < 2 ? 0 : (int)absf((f32)(i % (2 * n - 2) - n + 1))) : (int)(hash32((uint32_t)i * 71u + 5u) % (uint32_t)n);
    if (m == 3) j = n - 1 - j;
    no = imin(127, arp.note[j % arp.n] + 12 * (j / arp.n));
    t = playing ? imod((int)(pos + 0.25f), LEN) : 0;
    trigger(arp.g, no, arp.vel[j % arp.n], imax(CS, (int32_t)(fps * r * maxf(0.05f, (f32)a[3] * 0.01f))), 0, c);
    heard(arp.g, no, arp.vel[j % arp.n] | 128 | t << 8);
}
static void arp_key(int g, int n, int v, int on)
{
    int i, j;
    if (arp.g != g) { arp.g = g; arp.n = 0; arp.k = 0; }
    for (i = 0; i < arp.n; i++) if (arp.note[i] == n) { for (j = i; j + 1 < arp.n; j++) { arp.note[j] = arp.note[j + 1]; arp.vel[j] = arp.vel[j + 1]; } arp.n--; break; }
    if (!on || arp.n >= 8) return;
    for (i = arp.n; i > 0 && arp.note[i - 1] > n; i--) { arp.note[i] = arp.note[i - 1]; arp.vel[i] = arp.vel[i - 1]; }
    arp.note[i] = (int16_t)n; arp.vel[i] = (uint8_t)v; arp.n++;
    if (arp.n == 1) arp.k = 0;
}

/* the next tape in: never in the middle of an edit (the panel's functions raise om_editing for a moment) */
static void tape_turn(void)
{
    int w = want_tape;
    if (!sw_now || w < 0) { sw_now = 0; return; }
    if (om_editing) return;
    om_cur = w; T = &om_tapes[w]; want_tape = -1; sw_now = 0;
}
static void prepare(void)
{
    int c, i, j, g;
    f32 ds = (f32)T->tempo * 4.0f / 60.0f * TSTEP, fps = 60.0f / ((f32)T->tempo * 4.0f) * FS, sw, kp, dep;
    if (want_play >= 0) {
        if (want_play) { pos = 0; playing = 1; }
        else { playing = 0; for (i = 0; i < NV; i++) if (vo[i].on && !vo[i].live && vo[i].gate > 0) vo[i].gate = 0; }
        want_play = -1;
    }
    if (want_off) {
        for (i = 0; i < NV; i++) { if (vo[i].on) vo[i].stage = 2; if (want_off > 1) vo[i].on = 0; }
        arp.n = 0;
        if (want_off > 1) for (i = 0; i < 8; i++) dv[0][i].on = dv[1][i].on = dg_[0][i].on = dg_[1][i].on = 0;
        want_off = 0;
    }
    if (!playing) sw_now = 1;
    tape_turn();
    for (g = 0; g < NG; g++) {
        const uint8_t *k = T->k[SL(g, T->snd[g] & (NSND(g) - 1))];
        for (i = 0; i < 4; i++) for (c = 0; c < nc; c++) { gks[g][i] += ((f32)k[i] * 0.01f - gks[g][i]) * 0.09f; GK[g][c][i] = gks[g][i]; }
    }
    for (g = 0; g < 2; g++) {
        const uint8_t *q = T->lfo[SL(g, T->snd[g] & 7)];
        f32 d = (f32)q[2] * 0.01f, u, w;
        dl_on[g] = q[3] == 5 && d > 0.005f;
        if (dl_on[g]) for (c = 0; c < nc; c++) {
            u = dl_ph[g] = fr(dl_ph[g] + TSTEP * 0.05f * exp2x((f32)q[1] * 0.09f));
            w = q[0] == 0 ? sint(u) : q[0] == 1 ? 1 - 4 * absf(fr(u + 0.75f) - 0.5f) : q[0] == 2 ? 1 - 2 * u : u < 0.5f ? 1.0f : -1.0f;
            dshut[g][c] = 0.5f * d * (1 - w);
        }
    }
    for (c = 0; c < nc; c++) dx_ctl(&oc[c], T->snd[ORIG], GK[ORIG][c]);
    bendn += (eng_bend - bendn) * 0.5f; whl += (eng_wheel - whl) * 0.3f;
    for (c = 0; c < nc; c++) { vib_ph = fr(vib_ph + 5.6f * TSTEP); vibr[c] = sint(vib_ph); }
    while (qi_r != qi_w) {
        uint32_t x = q_in[qi_r % QN];
        int n = (int)(x & 127u), v = (int)(x >> 7 & 127u), on = (int)(x >> 18 & 1u);
        qi_r = qi_r + 1;
        g = (int)(x >> 14 & 15u);
        if (g >= NG) continue;
        if (x >> 24) { force = (int)(x >> 19 & 31u); trigger(g, n, v, (int32_t)(x >> 24) * 2700, 0, 0); force = -1; if (g < 2) heard(g, n, v); continue; }
        if (g >= 2 && T->arp[g][0]) { arp_key(g, n, v, on); if (!on) release(g, n); continue; }
        if (arp.g == g && arp.n) arp.n = 0;
        if (on) { trigger(g, n, v, -1, 1, 0); heard(g, n, v); if (g == 0 && (n & 7) == 0) kick(); } else if (g >= 2) release(g, n);
    }
    dep = (f32)T->pump * 0.01f;
    kp = exp2x(-TSTEP * (f32)T->tempo / 60.0f * 4.4f);
    pumpg[0] = 1 - dep * pump_s;
    for (c = 0; c < nc; c++) {
        if (playing) {
            f32 p1 = pos + ds;
            sw = (f32)T->swing * 0.005f;
            for (j = 0; j < 2; j++) {
                int s = ifloor(pos) + j;
                f32 q = trig(s, sw);
                if (q < pos || q >= p1) continue;
                s = imod(s, LEN);
                if ((s & 3) == 0 && (T->click == 1 || (T->click == 0 && om_recording()))) { clk_n = c * CS; clk_f = s & 15 ? 1050 : 1600; }
                if ((s & 15) == 0 && want_tape >= 0) { sw_now = 1; tape_turn(); if (s) { pos -= (f32)s; p1 -= (f32)s; s = 0; } fps = 60.0f / ((f32)T->tempo * 4.0f) * FS; }
                for (i = 0; i < T->nn && i < NMAX; i++) {
                    uint32_t x = T->note[i];
                    int k, l = (int)N_L(x), sk = 0;
                    if ((int)N_T(x) != s) continue;
                    g = (int)N_G(x);
                    if (g >= NG || muted(g)) continue;
                    for (k = 0; k < 4; k++) if (skip[k] == (0x80000000u | (uint32_t)g << 16 | N_N(x) << 8 | N_T(x))) { skip[k] = 0; sk = 1; }
                    if (sk) continue;
                    if (N_P(x) && hash32(dice + (uint32_t)(s * 977 + g * 131 + (g < 2 ? (int)N_N(x) * 7 : 0))) % 100u >= PROB[N_P(x)]) continue;    /* (a chord falls or stands together) */
                    if (g == 0 && N_N(x) == 0) kick();
                    trigger(g, (int)N_N(x), (int)N_V(x), (int32_t)(fps * ((f32)l - (eid(g, sound_of(g)) == 3 && l > 1 ? -0.1f : 0.12f))), 0, c);
                    heard(g, (int)N_N(x), (int)N_V(x));
                }
            }
            pos = p1;
            if (pos >= (f32)LEN) { pos = fmodp(pos, (f32)LEN); dice = hash32(dice + 1u); }
            if (pos < 0) pos = 0;
            pos_at[c] = pos;
            freec = pos;
        } else { freec += ds; if (freec >= 32) freec -= 32; pos_at[c] = freec; }
        arp_step(c, fps);
        pump_e *= kp; pump_s += (pump_e - pump_s) * 0.22f;
        pumpg[c + 1] = 1 - dep * pump_s;
    }
    pos_shown = playing ? pos : 0;
    for (g = 0; g < NG; g++) {
        f32 v = (f32)T->vol[g] * 0.01f, e = (f32)T->echo[g] * 0.01f, s = (f32)T->space[g] * 0.01f, q = v * v, o;
        o = volg[g]; volg[g] += (q - o) * 0.3f; for (c = 0; c <= nc; c++) gv[g][c] = (o + (volg[g] - o) * (f32)c / (f32)nc) * (g ? pumpg[c] : 1.0f); echog[g] = e * e; spaceg[g] = s * s * 1.2f;
        if (muted(g) && g >= 2) for (i = 0; i < NV; i++) if (vo[i].on && vo[i].g == g && !vo[i].live) vo[i].stage = 2;
    }
}

/* ---- the rack: echo and space at half the rate ---- */
#define EN 16384
static int16_t eb[EN] OM_POOL;
static uint32_t ew;
static f32 elp, ehp, eL, eR, etime = 8000;
#define RL 8
static const uint16_t RN[RL] = {571, 691, 797, 919, 1049, 1187, 1319, 1453};
#define RSUM 7986
static int16_t rb[RSUM] OM_POOL;
static uint16_t rp[RL];
static f32 rlp[RL], dcy, efb = 0.52f;
static int16_t ap[2][512];
static uint32_t apw;
static int16_t s16(f32 x) { return (int16_t)(x > 32000.0f ? 32000.0f : x < -32000.0f ? -32000.0f : x == x ? x : 0.0f); }

static f32 fs1[2], fs2[2], fpos = 0.5f, lim = 1;
static volatile f32 loud, cap = 1;
static f32 capn = 1;
#define LDN (3 * CS)
static f32 ldl[2][LDN], lneed[4] = {1, 1, 1, 1};
static int ldn, lheld;
void eng_cap(f32 v) { cap = v * v; }

static int (*c_run)(void (*fn)(uint32_t), uint32_t);
static int (*c_wait)(void);
void om_two_cores(int (*run)(void (*fn)(uint32_t), uint32_t), int (*wait)(void)) { c_run = run; c_wait = wait; }

OM_HOT static void half_(uint32_t core)                     /* one core's share: half the voices, one of the two drum groups */
{
    int i;
    for (i = 0; i < nc * CS; i++) bl[core][i] = br[core][i] = be[core][i] = bs[core][i] = ob[core][i] = 0;
    mb_ok[core] = 0;
    for (i = 0; i < NV; i++) if (vo[i].core == core) voice_run(&vo[i], (int)core);
    for (i = 0; i < 8; i++) if ((uint32_t)(i & 1) == core) { drum_run(&dv[0][i], (int)core, 0, !i); drum_run(&dv[1][i], (int)core, 1, 0); drum_run(&dg_[0][i], (int)core, 0, !i); drum_run(&dg_[1][i], (int)core, 1, 0); }
}

static void (*volatile half)(uint32_t) = half_;       /* (called by its address: it is far away) */

/* the start's weather. A stroke: a tear of bright noise that breaks up into a few more, and a tone that falls through it.
 * The thunder: dark noise and a floor that shakes, rolling in waves of its own */
static f32 cr_e, cr_f, cr_t, ro_e, ro_a, ro_to, ro_1, ro_2, ro_3, ro_l, ro_p, cr_p, cr_h;
static int cr_n, ro_n;
static uint32_t wx = 99;
static f32 lfx;                                     /* the start's big room and slow echo, 1 to 0 in some seconds */
static void storm(f32 *L, f32 *R, f32 *E, f32 *S, int n)
{
    int i;
    if (st_crack < 0) { cr_n = 0; cr_e = cr_t = 0; ro_e *= 0.2f; lfx = 0; st_crack = st_roll = 0; }
    if (st_crack > 0) { if (lfx <= 0) etime = 13900; lfx = 1; cr_e = st_crack; cr_t = st_crack; cr_f = 1; cr_n = 3 + (int)(rng01(&wx) * 3); cr_p = 0; st_crack = 0; }
    if (st_roll > 0) { ro_e = minf(1.2f, ro_e + st_roll); st_roll = 0; }
    if (cr_e < 0.0004f && cr_t < 0.0004f && ro_e < 0.0004f && !cr_n) return;
    for (i = 0; i < n; i++) {
        f32 w = (f32)(int32_t)rng(&wx) * (1.0f / 2147483648.0f), v = (f32)(int32_t)rng(&wx) * (1.0f / 2147483648.0f), c, d, o;
        if (cr_n && rng01(&wx) < 0.0011f) { cr_e = maxf(cr_e, (0.35f + rng01(&wx) * 0.6f) * maxf(cr_t, 0.4f)); cr_n--; }
        cr_e *= 0.99930f; cr_t *= 0.99972f; cr_f *= 0.99925f;
        c = w * cr_e; cr_h += (c - cr_h) * 0.12f; c -= cr_h * 0.8f;                 /* bright */
        cr_p = fr(cr_p + (90.0f + 5200.0f * cr_f * cr_f) / FS);
        d = (cr_p < 0.5f ? 0.30f : -0.30f) * cr_t * cr_f * (0.6f + 0.4f * v);
        if (--ro_n < 0) { ro_n = 1500 + (int)(rng01(&wx) * 5200); ro_to = 0.25f + 0.75f * rng01(&wx); }
        ro_a += (ro_to - ro_a) * 0.0007f; ro_e *= 0.999974f;
        ro_1 += (v - ro_1) * 0.034f; ro_2 += (ro_1 - ro_2) * 0.034f; ro_3 += (ro_2 - ro_3) * 0.07f;
        ro_l += (ro_1 - ro_l) * 0.004f;
        ro_p = fr(ro_p + (41.0f + ro_l * 160.0f) / FS);
        o = clip((ro_3 * 10.0f + sint(ro_p) * 0.34f) * ro_a * minf(1, ro_e * 1.4f) * 1.5f) * 0.62f;
        E[i] += (o * 0.5f + c * 1.1f + d * 1.2f) * 0.85f; S[i] += o * 0.8f + c * 1.6f + d * 1.5f;
        L[i] += o + ro_1 * ro_e * ro_a * 0.35f + (c * 1.7f + d * 1.3f); R[i] += o - ro_1 * ro_e * ro_a * 0.35f + (c * 1.4f + d * 1.2f + w * cr_e * 0.12f);
    }
}

void om_render(int32_t *lr, uint32_t n)
{
    int i, j, k, N, two = 0, load[2] = {0, 0};
    f32 tgt, *L = bl[0], *R = br[0], *E = be[0], *S = bs[0], pk;
    nc = iclamp((int)n / CS, 1, MAXC);
    N = nc * CS;
    prepare();
    for (i = k = 0; i < NV; i++) k += vo[i].on && vo[i].stage != 3;
    for (; k > vmax; k--) {                                  /* the quietest one goes, softly */
        f32 m = 1e9f; int b = -1;
        for (i = 0; i < NV; i++) if (vo[i].on && vo[i].stage != 3) { f32 z = vo[i].amp + (vo[i].stage == 2 ? 0.0f : 4.0f) + (PAT[vo[i].e - 2][vo[i].row].poly == 1 ? 4.0f : 0.0f); if (z < m) { m = z; b = i; } }
        if (b >= 0) vo[b].stage = 3;
    }
    for (i = 0; i < NV; i++) {                       /* shared out by weight */
        const Pat *p = &PAT[vo[i].e >= 2 ? vo[i].e - 2 : 0][vo[i].row];
        int w = !vo[i].on ? 0 : vo[i].g == ORIG ? 16 : (p->n > 1 ? 14 + p->n : 9) + (p->flt == F_VOX ? 14 : p->flt == F_LP4 ? 4 : 0);
        k = load[1] < load[0];
        vo[i].core = (uint8_t)k; load[k] += w;
    }
    if (c_run) two = c_run(half, 1);
    half(0);
    if (!two || c_wait() != 0) half(1);             /* (0: the second core has done it. Read the other way round until 0.07, its half was made twice and every second piece of it lost) */
    for (i = 0; i < N; i++) { L[i] += bl[1][i]; R[i] += br[1][i]; E[i] += be[1][i]; S[i] += bs[1][i]; }
    chorus(L, R, N);
    for (i = 0; i < N; i += 8) { om_scope_at = (om_scope_at + 1) & 255; om_scope[om_scope_at] = (int8_t)clampf((ob[0][i] + ob[1][i]) * 300.0f, -100, 100); }
    storm(L, R, E, S, N);
    if (clk_n >= 0 || clk_e > 0.001f) for (i = 0; i < N; i++) {
        f32 o;
        if (i == clk_n) { clk_e = 0.5f; clk_p = 0; clk_n = -1; }
        clk_e *= 0.9975f; clk_p = fr(clk_p + clk_f / FS); o = sint(clk_p) * clk_e; L[i] += o; R[i] += o;
    }

    /* echo: a dotted eighth, and an eighth on the other side */
    tgt = clampf(60.0f / (f32)T->tempo * 0.75f * (FS / 2), 400, EN - 4);
    if (lfx > 0) { lfx -= (f32)N / (FS * 7.5f); if (lfx <= 0 || playing) lfx = 0; else tgt = 13900; }    /* 0.63 s: slower than any beat here */
    dcy = 0.80f + 0.145f * minf(1, lfx * 3); efb = 0.52f + 0.20f * minf(1, lfx * 3);
    for (i = 0; i < N; i += 2) {
        f32 in = (E[i] + E[i + 1]) * 0.5f, a, b, f, rv = (S[i] + S[i + 1]) * 0.5f, o[RL], sum, l, r;
        int32_t d;
        uint32_t w;
        etime += (tgt - etime) * 0.0004f;
        d = (int32_t)etime; f = etime - (f32)d;
        a = (f32)eb[(ew - (uint32_t)d) & (EN - 1)]; b = (f32)eb[(ew - (uint32_t)d - 1u) & (EN - 1)];
        a = (a + (b - a) * f) * (1.0f / 24000.0f);
        d = (int32_t)(etime * 0.6667f);
        b = (f32)eb[(ew - (uint32_t)d) & (EN - 1)] * (1.0f / 24000.0f);
        elp += (a - elp) * 0.42f + 1e-20f; ehp += (elp - ehp) * 0.03f + 1e-20f;   /* (never the tiny numbers that slow a processor down) */
        eb[ew & (EN - 1)] = s16((in + (elp - ehp) * efb) * 24000.0f);
        ew++;
        l = a * 0.9f + b * 0.15f; r = b * 0.75f + a * 0.15f;
        /* space: two all-passes and eight lines into each other */
        rv = rv * 0.7f + (a + b) * 0.06f;
        w = apw++;
        for (j = 0; j < 2; j++) { f32 z = (f32)ap[j][(w - (j ? 211u : 347u)) & 511u] * (1.0f / 16000.0f), y = rv - 0.6f * z; ap[j][w & 511u] = s16(y * 16000.0f); rv = z + 0.6f * y; }
        sum = 0;
        for (j = k = 0; j < RL; k += RN[j], j++) { o[j] = (f32)rb[k + rp[j]] * (1.0f / 16000.0f); rlp[j] += (o[j] - rlp[j]) * 0.55f + 1e-20f; sum += rlp[j]; }
        sum *= 2.0f / RL;
        for (j = k = 0; j < RL; k += RN[j], j++) { rb[k + rp[j]] = s16((rv + (rlp[(j + 1) & 7] - sum) * dcy) * 16000.0f); if (++rp[j] >= RN[j]) rp[j] = 0; }
        l += (o[0] - o[2] + o[4] - o[6]) * 0.7f; r += (o[1] - o[3] + o[5] - o[7]) * 0.7f;
        L[i] += (eL + l) * 0.5f; R[i] += (eR + r) * 0.5f; L[i + 1] += l; R[i + 1] += r;
        eL = l; eR = r;
    }
    /* FILTER: left of the middle it closes, right of it it thins out */
    fpos += ((f32)T->filter * 0.01f - fpos) * 0.25f;
    if (fpos < 0.485f || fpos > 0.515f) {
        int hp = fpos > 0.5f;
        f32 u = hp ? (fpos - 0.5f) * 2 : fpos * 2, fc = hp ? 24 * exp2x(u * 8.2f) : 90 * exp2x(u * 7.6f), g = tanx(PI * clampf(fc, 20, 16000) / FS), kq = 0.95f, a1 = 1 / (1 + g * (g + kq)), a2 = g * a1, a3 = g * a2;
        for (j = 0; j < 2; j++) {
            f32 *O = j ? R : L, s1 = fs1[j], s2 = fs2[j], v1, v2, v3;
            for (i = 0; i < N; i++) { v3 = O[i] - s2; v1 = a1 * s1 + a2 * v3; v2 = s2 + a2 * s1 + a3 * v3; s1 = 2 * v1 - s1; s2 = 2 * v2 - s2; O[i] = hp ? O[i] - kq * v1 - v2 : v2; }
            if (!(absf(s1) + absf(s2) < 1e6f)) s1 = s2 = 0;
            fs1[j] = s1; fs2[j] = s2;
        }
    } else fs1[0] = fs1[1] = fs2[0] = fs2[1] = 0;
    /* the limiter: what comes out is 2.2 ms old, so it sees a peak coming and is down in time by an even slope; it stays
     * down for a while and lets go slowly. A held chord gets one steady gain and no edges */
    for (k = 0; k < nc; k++) {
        f32 g, d, *l = L + k * CS, *r = R + k * CS;
        pk = 0;
        for (i = 0; i < CS; i++) { l[i] *= 0.5f; r[i] *= 0.5f; pk = maxf(pk, maxf(absf(l[i]), absf(r[i]))); }
        if (!(pk < 1e6f)) { for (i = 0; i < CS; i++) l[i] = r[i] = 0; pk = 0; for (i = 0; i < NV; i++) vo[i].on = 0; }
        lneed[0] = lneed[1]; lneed[1] = lneed[2]; lneed[2] = lneed[3]; lneed[3] = pk > 0.8f ? 0.8f / pk : 1.0f;
        g = lheld ? lim : lim + (1 - lim) * 0.0025f;
        if (lheld) lheld--;
        for (j = 1; j < 4; j++) { f32 q = lim + (lneed[j] - lim) / (f32)j; if (lneed[j] < g) { lheld = 60; g = minf(g, q); } }
        g = minf(g, lneed[0]);
        d = (g - lim) / CS;
        for (i = 0; i < CS; i++) {
            f32 a = ldl[0][ldn + i], b = ldl[1][ldn + i];
            ldl[0][ldn + i] = l[i]; ldl[1][ldn + i] = r[i];
            lim += d; a *= lim; b *= lim;
            if (absf(a) > 0.82f) a = (a > 0 ? 1.0f : -1.0f) * (0.82f + 0.17f * clip((absf(a) - 0.82f) * 4.0f));      /* (never needed, but never wrong) */
            if (absf(b) > 0.82f) b = (b > 0 ? 1.0f : -1.0f) * (0.82f + 0.17f * clip((absf(b) - 0.82f) * 4.0f));
            capn += (cap - capn) * 0.002f;
            lr[2 * (k * CS + i)] = (int32_t)(a * capn * 8300000.0f); lr[2 * (k * CS + i) + 1] = (int32_t)(b * capn * 8300000.0f);
        }
        ldn = ldn + CS < LDN ? ldn + CS : 0;
        lim = g;
        loud = maxf(pk, loud * 0.98f);
    }
}
int om_silent(void) { return !playing && loud < 0.0008f; }

void eng_init(void)
{
    int i, j;
    uint8_t *z = (uint8_t *)vo;
    for (i = 0; i < (int)sizeof vo; i++) z[i] = 0;
    z = (uint8_t *)dv;
    for (i = 0; i < (int)sizeof dv; i++) z[i] = 0;
    z = (uint8_t *)dg_;
    for (i = 0; i < (int)sizeof dg_; i++) z[i] = 0;
    dx_init();
    for (i = 0; i < 6; i++) mb_ph[0][i] = mb_ph[1][i] = 0;
    dl_ph[0] = dl_ph[1] = 0;
    cho_ph = vib_ph = 0; cho_w = 0; bendn = whl = 0;
    for (i = 0; i < CHO_N; i++) cho[i] = 0;
    for (i = 0; i < EN; i++) eb[i] = 0;
    for (i = 0; i < RSUM; i++) rb[i] = 0;
    for (i = 0; i < RL; i++) { rp[i] = 0; rlp[i] = 0; }
    for (j = 0; j < 2; j++) for (i = 0; i < 512; i++) ap[j][i] = 0;
    pos = freec = pump_e = pump_s = 0; playing = 0; want_play = want_tape = -1; want_off = 0; qi_r = qi_w; qo_r = qo_w; arp.g = -1; arp.n = 0; ages = 0; lim = 1; loud = 0; ldn = lheld = 0; for (i = 0; i < LDN; i++) ldl[0][i] = ldl[1][i] = 0; for (i = 0; i < 4; i++) lneed[i] = 1; pos_shown = 0;
    for (i = 0; i < NG; i++) { lastp[i] = 0; volg[i] = 0; for (j = 0; j < 4; j++) gks[i][j] = (f32)T->k[SL(i, T->snd[i] & (NSND(i) - 1))][j] * 0.01f; }
    for (i = 0; i < 4; i++) skip[i] = 0;
}

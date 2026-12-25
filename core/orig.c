/* OM-2 - ORIG: the FM-1 as it came. Six sine operators wired by the DX7's algorithms, playing 32 voices, most of them from
 * the FM-1's own factory bank (core/orig_voices.h). This is OM-1's engine with its corrections: the vibrato at the DX7's
 * speed and after its delay, the pitch envelopes, and VOICE 5 without the beating that is only loud.
 *
 *   K1 BRIGHT  how hard the operators modulate: the middle is the voice as it is made
 *   K2 LENGTH  how long it rings: the middle as it is made
 *   K3 VIBE    vibrato on the voices that are held, tremolo on those that are struck
 *   K4 CHORUS  the eighties: two slow copies, one to each side (synth.c)
 *
 * The envelopes, the levels' scaling and the algorithm table follow Google's music-synthesizer-for-android (msfa)
 * and its version in Dexed, Copyright 2012 Google Inc., 2017 Pascal Gauthier, Apache License 2.0: written anew for
 * floats and steps of 32 frames. */
#define OM_SOUND
#include "state.h"
#include "orig.h"
#include "orig_voices.h"
#define FS 44100.0f
#define CTRL 32
#define SMALL
#define exp2fx exp2x
#define NDX 16
typedef struct DxOp {
    f32 ph, rat;                 /* the phase, in turns; the frequency against the note's */
    f32 lev, to, inc;            /* the envelope, in doublings; where it is going, and how fast (a step) */
    f32 gain;                    /* the gain the last step ended on */
    int32_t hold;                /* samples a stage that goes nowhere still waits */
    int16_t out;                 /* the level it plays at: output level, key scaling, velocity (256 a doubling) */
    uint8_t rs, ix;              /* the key's rate scaling; the stage, 0..3, 4: at its end */
} DxOp;
typedef struct DxVoice { DxOp op[6]; f32 fb0, fb1, low, pit, age; uint8_t voice, off, pix; } DxVoice;
static DxVoice dx[NDX] OM_POOL;
#define SIN_N 2048
static f32 sin_tab[SIN_N + 1] OM_POOL;
#define VOICE5 19

#define V_ALG 110
/* in bus << 4 | out bus (0: the output), 4: added to what is there, 0xC0: the operator that feeds back */
static const uint8_t ALG[32][6] = {              /* operator 6 first */
    {0xc1,0x11,0x11,0x14,0x01,0x14}, {0x01,0x11,0x11,0x14,0xc1,0x14}, {0xc1,0x11,0x14,0x01,0x11,0x14}, {0xc1,0x11,0x94,0x01,0x11,0x14},
    {0xc1,0x14,0x01,0x14,0x01,0x14}, {0xc1,0x94,0x01,0x14,0x01,0x14}, {0xc1,0x11,0x05,0x14,0x01,0x14}, {0x01,0x11,0xc5,0x14,0x01,0x14},
    {0x01,0x11,0x05,0x14,0xc1,0x14}, {0x01,0x05,0x14,0xc1,0x11,0x14}, {0xc1,0x05,0x14,0x01,0x11,0x14}, {0x01,0x05,0x05,0x14,0xc1,0x14},
    {0xc1,0x05,0x05,0x14,0x01,0x14}, {0xc1,0x05,0x11,0x14,0x01,0x14}, {0x01,0x05,0x11,0x14,0xc1,0x14}, {0xc1,0x11,0x02,0x25,0x05,0x14},
    {0x01,0x11,0x02,0x25,0xc5,0x14}, {0x01,0x11,0x11,0xc5,0x05,0x14}, {0xc1,0x14,0x14,0x01,0x11,0x14}, {0x01,0x05,0x14,0xc1,0x14,0x14},
    {0x01,0x14,0x14,0xc1,0x14,0x14}, {0xc1,0x14,0x14,0x14,0x01,0x14}, {0xc1,0x14,0x14,0x01,0x14,0x04}, {0xc1,0x14,0x14,0x14,0x04,0x04},
    {0xc1,0x14,0x14,0x04,0x04,0x04}, {0xc1,0x05,0x14,0x01,0x14,0x04}, {0x01,0x05,0x14,0xc1,0x14,0x04}, {0x04,0xc1,0x11,0x14,0x01,0x14},
    {0xc1,0x14,0x01,0x14,0x04,0x04}, {0x04,0xc1,0x11,0x14,0x04,0x04}, {0xc1,0x14,0x04,0x04,0x04,0x04}, {0xc4,0x04,0x04,0x04,0x04,0x04},
};
static const uint8_t LOW_LEV[20] = {0, 5, 9, 13, 17, 20, 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 42, 43, 45, 46};
static const uint8_t VEL_LEV[64] = {
    0, 70, 86, 97, 106, 114, 121, 126, 132, 138, 142, 148, 152, 156, 160, 163, 166, 170, 173, 174, 178, 181, 184, 186, 189, 190, 194, 196, 198, 200, 202, 205,
    206, 209, 211, 214, 216, 218, 220, 222, 224, 225, 227, 229, 230, 232, 233, 235, 237, 238, 240, 241, 242, 243, 244, 246, 246, 248, 249, 250, 251, 252, 253, 254};
static const uint8_t EXP_LEV[33] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 14, 16, 19, 23, 27, 33, 39, 47, 56, 66, 80, 94, 110, 126, 142, 158, 174, 190, 206, 222, 238, 250};
/* how long a stage whose level does not move lasts, in samples / 4, by its rate (Dexed's measurements) */
static const uint32_t HOLD[77] = {
    441000, 441000, 352800, 352800, 297675, 253575, 248062, 220500, 176400, 176400, 146081, 126787, 125685, 110250, 104737, 88200, 77175, 71662, 63393, 55125,
    55125, 44100, 36382, 36382, 31421, 27562, 27562, 22050, 22050, 18742, 15435, 15435, 13781, 12127, 11025, 9371, 7827, 7717, 6890, 6890, 5512, 4630, 4410,
    3858, 3528, 3307, 2756, 2315, 2315, 1929, 1653, 1653, 1378, 1378, 1102, 992, 992, 859, 716, 672, 562, 496, 474, 452, 352, 341, 308, 286, 231, 209, 209, 176,
    143, 143, 132, 110, 110};

FN int lev_of(int x) { return x >= 20 ? 28 + x : LOW_LEV[x]; }
FN int is_carrier(const uint8_t *a, int k) { return (a[k] & 3) == 0; }

static SMALL int key_scale(int note, const uint8_t *p)   /* an operator's keyboard level scaling */
{
    int off = note - p[8] - 17, left = off < 0, depth = left ? p[9] : p[10], curve = left ? p[11] & 3 : p[11] >> 2 & 3;
    int g = left ? (1 - off) / 3 : (off + 1) / 3, s;
    if (curve == 0 || curve == 3)
        s = g * depth * 329 >> 12;
    else
        s = EXP_LEV[imin(g, 32)] * depth * 329 >> 15;
    return curve < 2 ? -s : s;
}

OM_HOT static SMALL void op_stage(DxOp *o, const uint8_t *p, int ix)
{
    int l, q;
    o->ix = (uint8_t)ix;
    if (ix > 3)
        return;
    l = ((lev_of(p[4 + ix]) >> 1) << 6) + o->out - 4256;
    o->to = (f32)imax(l, 16) * (1.0f / 256.0f);
    q = imin((p[ix] * 41 >> 6) + o->rs, 63);
    /* (doublings a block of CTRL frames) */
    o->inc = (f32)((4 + (q & 3)) << (q >> 2)) * ((f32)CTRL * 4.0f / 16777216.0f);
    o->hold = 0;
    if (o->to == o->lev || (ix == 0 && p[4] == 0)) {
        q = imin(p[ix] + o->rs, 99);
        o->hold = q < 77 ? (int32_t)HOLD[q] * 4 : 20 * (99 - q);
        if (q < 77 && ix == 0 && p[4] == 0)
            o->hold /= 20;
    }
}

/* the LFO's speed, in hundredths of a hertz (Dexed's table, measured on a DX7). Until 0.07 a formula stood here that was
 * six times too slow at the usual speeds: VOICE 5's vibrato is 6 Hz. */
static const uint16_t LFO_HZ[100] = {
    6, 13, 31, 44, 62, 75, 94, 113, 125, 144, 156, 175, 188, 206, 225, 237, 256, 269, 287, 300,
    319, 337, 350, 368, 381, 400, 419, 431, 450, 462, 481, 493, 512, 532, 543, 562, 575, 595, 606, 625,
    643, 656, 675, 687, 705, 725, 738, 756, 769, 788, 799, 818, 837, 850, 869, 881, 899, 912, 930, 950,
    961, 980, 995, 1012, 1125, 1138, 1256, 1368, 1390, 1509, 1637, 1664, 1787, 1919, 1943, 2083, 2103, 2250, 2400, 2426,
    2575, 2717, 2758, 2905, 3069, 3119, 3266, 3432, 3467, 3642, 3820, 3855, 4039, 4075, 4263, 4433, 4488, 4677, 4859, 4926};
static f32 lfo_hz(int s) { return (f32)LFO_HZ[iclamp(s, 0, 99)] * 0.01f; }
/* and how long a note waits for it, and how long it takes to come in (msfa's), 0..1 at age s */
FN f32 lfo_late(int d, f32 age)
{
    int a = 99 - d;
    if (d <= 0)
        return 1.0f;
    a = (16 + (a & 15)) << (1 + (a >> 4));
    return sat((age - 85.25f / (f32)a) * (f32)imax(a & 0xFF80, 128) * (1.0f / 85.25f));
}

/* what a step's knobs and the voice's own LFO make of it; before the voices, once (both cores read it) */
static f32 lfo_ph;
void dx_ctl(DxCtl *G, int snd, const f32 *kn)
{
    static const uint8_t PMS[8] = {0, 10, 20, 33, 55, 92, 153, 255};
    const uint8_t *p = ORIG_VOICE[snd & 31];
    f32 x = kn[0] * 2.0f - 1.0f, v = kn[2];
    int held = ORIG_HELD[snd & 31];
    G->bright = x < 0.0f ? x * 5.0f : x * 1.5f;          /* doublings: up a little, down to nearly sines */
    if (absf(x) < 0.011f) G->bright = 0.0f;
    x = kn[1] * 2.0f - 1.0f;
    G->dec = absf(x) < 0.011f ? 1.0f : exp2fx(-x * 3.0f);
    /* (a voice with a vibrato or tremolo of its own keeps its speed; VIBE brings one to the others) */
    lfo_ph = fr(lfo_ph + (v > 0.01f && !p[114] && !p[115] ? 4.6f + 1.4f * v : lfo_hz(p[112])) * ((f32)CTRL / FS));
    G->lfo = sint(lfo_ph);
    G->pmd = (f32)p[114] * (1.0f / 99.0f) * (f32)PMS[p[116] >> 4 & 7] * (1.0f / 255.0f) + (held ? v * v * 0.05f : 0.0f);
    G->amd = (f32)p[115] * (0.6f / 99.0f);
    G->trem = held ? v * 0.25f : v * 0.8f;
}
OM_HOT f32 dx_gain(int snd) { return ORIG_GAIN[snd & 31]; }
void dx_init(void)
{
    int i;
    uint8_t *z = (uint8_t *)dx;
    for (i = 0; i < (int)sizeof dx; i++) z[i] = 0;
    for (i = 0; i <= SIN_N; i++) sin_tab[i] = sint((f32)i / (f32)SIN_N);
    lfo_ph = 0.0f;
}

/* the pitch envelope: a level's place in octaves, a rate's octaves a second (msfa's tables, by straight pieces) */
FN f32 peg_lev(int l)
{
    static const uint8_t X[9] = {0, 3, 7, 12, 17, 82, 88, 95, 99};
    static const int16_t Y[9] = {-128, -95, -61, -43, -33, 32, 43, 82, 127};
    int i = 0;
    while (i < 7 && l > X[i + 1])
        i++;
    return ((f32)Y[i] + (f32)((Y[i + 1] - Y[i]) * (l - X[i])) / (f32)(X[i + 1] - X[i])) * (1.0f / 32.0f);
}
FN f32 peg_rate(int r) { return (r < 27 ? 1.0f + 0.53f * (f32)r : 15.0f * exp2fx((f32)(r - 27) * 0.0575f)) * (1.0f / 21.3f); }

static void (*volatile far_stage)(DxOp *, const uint8_t *, int) = op_stage;
void dx_note(int idx, int snd, int nt, int velo)
{
    DxVoice *d = &dx[idx & (NDX - 1)];
    const uint8_t *p = ORIG_VOICE[snd & 31], *a = ALG[p[V_ALG] & 31];
    int k, note = iclamp(nt + p[117] - 24, 0, 127), vel = VEL_LEV[velo >> 1] - 239;
    f32 lf = ((f32)note - 69.0f) * (1.0f / 12.0f) + 8.7813597f, det = 0.0209f / 7.0f * exp2fx(-0.396f * 1.442695f * lf) * lf;
    d->voice = (uint8_t)(snd & 31);
    d->off = 0; d->age = 0;
    d->fb0 = d->fb1 = d->low = 0.0f;
    d->pit = peg_lev(ORIG_VOICE[snd & 31][109]);
    d->pix = 0;
    for (k = 0; k < 6; k++, p += 17) {
        DxOp *o = &d->op[k];
        int s = p[13] >> 2 & 7, r = iclamp(note / 3 - 7, 0, 31), c = p[15] >> 1 & 31;
        int out = imin(127, lev_of(p[14]) + key_scale(note, p)) * 32;
        if (!is_carrier(a, k))                   /* (a carrier's loudness by velocity is synth.c's) */
            out += ((s * vel + 7) >> 3) * 16;
        o->out = (int16_t)imax(out, 0);
        o->rs = (uint8_t)((p[12] & 7) * r >> 3);
        if (p[15] & 1)                           /* a fixed frequency, in Hz: kept negative */
            o->rat = -exp2fx(3.3219281f * ((f32)(c & 3) + (f32)p[16] * 0.01f));
        else
            o->rat = (c ? (f32)c : 0.5f) * (1.0f + 0.01f * (f32)p[16]) * exp2fx(det * (f32)((p[12] >> 3 & 15) - 7));
        o->ph = 0.0f;
        o->lev = 0.0f;
        o->gain = 0.0f;
        far_stage(o, p, 0);
    }
}

/* the table's sine without tsin's floor: x in table steps, never below 0 (the bias) */
#define SIN_BIAS (64.0f * (f32)SIN_N)
FN f32 qsin(f32 x)
{
    int32_t i = (int32_t)x;
    f32 fr = x - (f32)i;
    i &= SIN_N - 1;
    return sin_tab[i] + (sin_tab[i + 1] - sin_tab[i]) * fr;
}

/* one step; hz the note's, without its transposition. 0: every carrier has died away */
OM_HOT int dx_run(int idx, f32 hz, int off, const DxCtl *G, f32 *out)
{
    DxVoice *d = &dx[idx & (NDX - 1)];
    const uint8_t *p = ORIG_VOICE[d->voice], *a = ALG[p[V_ALG] & 31];
    f32 bus[2][CTRL], *dst[3], late = lfo_late(p[113], d->age), f, fbk, alive = 0.0f, tr;
    const int n = CTRL;
    int has = 1, k, i, fb = p[111] & 7;          /* has: which buses hold anything (the output starts cleared) */

    dst[0] = out; dst[1] = bus[0]; dst[2] = bus[1];
    for (i = 0; i < n; i++)
        out[i] = 0.0f;
    d->age += (f32)CTRL / FS;
    if (off && !d->off) {
        d->off = 1;
        for (k = 0; k < 6; k++)
            op_stage(&d->op[k], p + 17 * k, 3);
        d->pix = 3;
    }
    if (d->pix < 3 || (d->pix == 3 && d->off)) {
        f32 to = peg_lev(p[106 + d->pix]), go = peg_rate(p[102 + d->pix]) * (f32)n * (1.0f / FS);
        if (absf(to - d->pit) <= go) {
            d->pit = to;
            d->pix++;
        } else
            d->pit += to > d->pit ? go : -go;
    }
    f = hz * exp2fx(((f32)p[117] - 24.0f) * (1.0f / 12.0f)) * exp2fx(G->pmd * G->lfo * late + d->pit) * (1.0f / FS);
    fbk = fb ? exp2fx((f32)(fb - 9)) : 0.0f;
    tr = G->trem * (0.5f - 0.5f * G->lfo) * late;

    for (k = 0; k < 6; k++, p += 17) {
        DxOp *o = &d->op[k];
        int fl = a[k], in = fl >> 4 & 3, ob = fl & 3, add = fl & 4;
        f32 g0 = o->gain, g1, dg, inc, ph = o->ph, x0, *z = dst[ob], L;
        const f32 *m = in ? dst[in] : 0;

        if (o->hold > 0) {                       /* the envelope */
            o->hold -= (int32_t)((f32)n * G->dec + 0.5f);
            if (o->hold <= 0)
                op_stage(o, p, o->ix + 1);
        }
        if (o->hold <= 0 && o->ix < 4 && (o->ix < 3 || d->off)) {
            if (o->to > o->lev) {
                if (o->lev < 6.703125f) o->lev = 6.703125f;
                o->lev += (f32)(int32_t)(17.0f - o->lev) * o->inc;
                if (o->lev >= o->to) {
                    o->lev = o->to;
                    op_stage(o, p, o->ix + 1);
                }
            } else {
                o->lev -= o->inc * G->dec;
                if (o->lev <= o->to) {
                    o->lev = o->to;
                    op_stage(o, p, o->ix + 1);
                }
            }
        }
        L = o->lev;
        if (is_carrier(a, k)) {
            L -= tr + ((p[13] & 3) ? G->amd * (0.5f - 0.5f * G->lfo) * late : 0.0f);
            if (o->lev > alive) alive = o->lev;
        } else
            L = minf(L + G->bright, 15.2f);
        g1 = o->lev < 0.5f ? 0.0f : exp2fx(L - 14.0f);   /* (in turns, for a modulator) */
        o->gain = g1;
        inc = o->rat < 0.0f ? -o->rat * (1.0f / FS) : f * o->rat;
        o->ph = fr(ph + inc * (f32)n);
        if (inc > 0.47f)                         /* (past what the rate holds: left out) */
            g0 = g1 = 0.0f;
        if (g0 < 6.0e-5f && g1 < 6.0e-5f) {
            if (!add)
                has &= ~(1 << ob);
            continue;
        }
        if (!(has >> ob & 1))
            add = 0;
        dg = (g1 - g0) * (1.0f / (f32)n);
        x0 = ph * (f32)SIN_N + SIN_BIAS;
        inc *= (f32)SIN_N;
        if (m && (has >> in & 1)) {
            if (add)
                for (i = 0; i < n; i++) { g0 += dg; z[i] += qsin(x0 + m[i] * (f32)SIN_N) * g0; x0 += inc; }
            else
                for (i = 0; i < n; i++) { g0 += dg; z[i] = qsin(x0 + m[i] * (f32)SIN_N) * g0; x0 += inc; }
        } else if ((fl & 0xC0) == 0xC0 && fb) {
            f32 y0 = d->fb0, y1 = d->fb1, y;
            for (i = 0; i < n; i++) {
                g0 += dg;
                y = qsin(x0 + (y0 + y1) * fbk * (f32)SIN_N) * g0;
                y0 = y1; y1 = y;
                z[i] = add ? z[i] + y : y;
                x0 += inc;
            }
            d->fb0 = y0; d->fb1 = y1;
        } else {
            if (add)
                for (i = 0; i < n; i++) { g0 += dg; z[i] += qsin(x0) * g0; x0 += inc; }
            else
                for (i = 0; i < n; i++) { g0 += dg; z[i] = qsin(x0) * g0; x0 += inc; }
        }
        has |= 1 << ob;
    }
    if (d->voice == VOICE5) {                         /* VOICE 5 beats against itself at a few hertz: not heard, only loud */
        f32 low = d->low;
        for (i = 0; i < n; i++) {
            low += (out[i] - low) * 0.006f;
            out[i] -= low;
        }
        d->low = low;
    }
    return !(d->off && alive < 3.0f);
}


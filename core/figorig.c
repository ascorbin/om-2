/* OM-2 - ORIG's picture, as OM-1 has it: the FM-1 itself in the round, its keys going down as they are played, its knobs
 * where the hand has them and the sound on its display. Each kind of voice makes something else of it: rings of sound
 * round it, a loudspeaker, a horn, bells, bars and mallets, a harmonica's holes, a lid that jumps off its strings, a
 * harp's arm, breath that goes up. Taken from OM-1 (core/solid.c, core/inst_orig.c), drawn here with OM-2's pen. */
#include "gfx.h"
#include "state.h"
#define SCOPE_N 256

/* OM-1's pen on OM-2's screen: one ink, from black (0) to all of it (1) */
static uint32_t ink;
static uint32_t shade(f32 a)
{
    uint32_t k = (uint32_t)(sat(a) * 256.0f);
    return ((ink >> 16 & 255u) * k >> 8) << 16 | ((ink >> 8 & 255u) * k >> 8) << 8 | ((ink & 255u) * k >> 8);
}
enum { G_MAX, G_PAINT };
#define k_mode(m) ((void)0)
static void k_line(f32 x0, f32 y0, f32 x1, f32 y1, f32 w, f32 a) { if (a > 0.07f) g_cap(x0, y0, x1, y1, w * 0.56f, shade(a)); }
static void k_fill(const f32 *q, int n, f32 a) { g_solid((const V2 *)(const void *)q, n, shade(a)); }
static void k_poly(const f32 *q, int n, int closed, f32 w, f32 a) { int i; for (i = 0; i + 1 < n + closed; i++) { int j = i + 1 < n ? i + 1 : 0; k_line(q[2 * i], q[2 * i + 1], q[2 * j], q[2 * j + 1], w, a); } }
static void k_disc(f32 x, f32 y, f32 r, f32 a) { g_cap(x, y, x, y, r, shade(a)); }
static void k_ring(f32 x, f32 y, f32 r, f32 w, f32 a) { int i; for (i = 0; i < 14; i++) { f32 u = (f32)i / 14, v = (f32)(i + 1) / 14; k_line(x + r * sint(u + 0.25f), y + r * sint(u), x + r * sint(v + 0.25f), y + r * sint(v), w, a); } }
typedef struct { f32 dt, level, beat, k[4]; uint32_t notes, held; const int8_t *scope; int scope_pos, algo, fresh; } Vis;
static f32 smooth01(f32 x) { x = sat(x); return x * x * (3.0f - 2.0f * x); }

typedef struct V3 { f32 x, y, z; } V3;
typedef struct P2 { f32 x, y; } P2;
typedef struct Solid {
    f32 c[3][3];                 /* the scene's turn */
    f32 m[3][3], t[3];           /* the object's turn in it, and where it stands */
    f32 s[3], yo;                /* its stretch, and how far it is lifted */
    f32 foc, cx, cy;
    int np;                      /* the outline ext() pulls up: x and z */
    f32 qx[40], qz[40];
} Solid;
static Solid sd;

#define SN(turns) sint(turns)
#define CS(turns) sint((turns) + 0.25f)

static void sd_cam(f32 yaw, f32 pitch, f32 roll, f32 foc, f32 cx, f32 cy);
static void sd_home(void);
static P2 sd_pt(f32 x, f32 y, f32 z);
static inline f32 sd_area(P2 a, P2 b, P2 c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); }
static void sd_fill(const f32 *q, int n, f32 a);
static void sd_quad(P2 a, P2 b, P2 c, P2 d, f32 a1);
static void sd_rrect(f32 cx, f32 cz, f32 w, f32 h, f32 r, int seg);
static void sd_circ(f32 cx, f32 cz, f32 r, int n);
static void sd_ext(f32 y0, f32 y1, f32 side, f32 top, f32 lw, f32 a);
static void sd_loop(f32 y, f32 lw, f32 a);
static void sd_line(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 w, f32 a);
static inline f32 to_ease(f32 x, f32 to, f32 rate, f32 dt) { return to + (x - to) * exp2x(-rate * dt); }   /* rate: halvings a second */

static void mul(f32 o[3][3], f32 a[3][3], f32 b[3][3])
{
    f32 r[3][3];
    int i, j;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            r[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j];
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            o[i][j] = r[i][j];
}
/* a turn by `a` that mixes axis i into axis j */
static void rot(f32 m[3][3], int i, int j, f32 a)
{
    f32 c = CS(a), s = SN(a);
    int k, l;
    for (k = 0; k < 3; k++)
        for (l = 0; l < 3; l++)
            m[k][l] = k == l ? 1.0f : 0.0f;
    m[i][i] = m[j][j] = c;
    m[i][j] = -s;
    m[j][i] = s;
}

static void sd_home(void)
{
    int i, j;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++)
            sd.m[i][j] = sd.c[i][j];
        sd.t[i] = 0.0f;
        sd.s[i] = 1.0f;
    }
    sd.yo = 0.0f;
}

static void sd_cam(f32 yaw, f32 pitch, f32 roll, f32 foc, f32 cx, f32 cy)
{
    f32 a[3][3];
    rot(sd.c, 2, 0, yaw);
    rot(a, 1, 2, pitch);
    mul(sd.c, a, sd.c);
    rot(a, 0, 1, roll);
    mul(sd.c, a, sd.c);
    sd.foc = foc;
    sd.cx = cx;
    sd.cy = cy;
    sd_home();
}





static P2 sd_pt(f32 x, f32 y, f32 z)
{
    f32 k, X, Y;
    P2 p;
    x *= sd.s[0];
    y = (y + sd.yo) * sd.s[1];
    z *= sd.s[2];
    X = sd.m[0][0] * x + sd.m[0][1] * y + sd.m[0][2] * z + sd.t[0];
    Y = sd.m[1][0] * x + sd.m[1][1] * y + sd.m[1][2] * z + sd.t[1];
    k = sd.foc / (sd.foc - (sd.m[2][0] * x + sd.m[2][1] * y + sd.m[2][2] * z + sd.t[2]));
    p.x = sd.cx + X * k;
    p.y = sd.cy - Y * k;
    return p;
}

/* a fan of pieces k_fill takes (eight corners each), their seams closed with a line */
static void sd_fill(const f32 *q, int n, f32 a)
{
    f32 k[16];
    int i = 1, j, m;
    if (n <= 8) {
        k_fill(q, n, a);
        return;
    }
    while (i < n - 1) {
        k[0] = q[0];
        k[1] = q[1];
        for (m = 1, j = i; j < n && m < 8; j++, m++) {
            k[2 * m] = q[2 * j];
            k[2 * m + 1] = q[2 * j + 1];
        }
        k_fill(k, m, a);
        if (j < n)
            k_line(q[0], q[1], q[2 * j - 2], q[2 * j - 1], 1.4f, a);
        i = j - 1;
    }
}

static void sd_quad(P2 a, P2 b, P2 c, P2 d, f32 a1)
{
    f32 q[8];
    q[0] = a.x; q[1] = a.y; q[2] = b.x; q[3] = b.y; q[4] = c.x; q[5] = c.y; q[6] = d.x; q[7] = d.y;
    k_fill(q, 4, a1);
}

static void sd_rrect(f32 cx, f32 cz, f32 w, f32 h, f32 r, int seg)
{
    int c, i;
    sd.np = 0;
    for (c = 0; c < 4; c++)
        for (i = 0; i <= seg; i++) {
            f32 a = ((f32)c + (f32)i / (f32)seg) * 0.25f;
            sd.qx[sd.np] = cx + (c == 0 || c == 3 ? 1.0f : -1.0f) * (w * 0.5f - r) + CS(a) * r;
            sd.qz[sd.np++] = cz + (c < 2 ? 1.0f : -1.0f) * (h * 0.5f - r) + SN(a) * r;
        }
}

static void sd_circ(f32 cx, f32 cz, f32 r, int n)
{
    int i;
    sd.np = n;
    for (i = 0; i < n; i++) {
        f32 a = (f32)i / (f32)n;
        sd.qx[i] = cx + r * CS(a);
        sd.qz[i] = cz + r * SN(a);
    }
}

static void sd_loop(f32 y, f32 lw, f32 a)
{
    f32 q[80];
    int i;
    for (i = 0; i < sd.np; i++) {
        P2 p = sd_pt(sd.qx[i], y, sd.qz[i]);
        q[2 * i] = p.x;
        q[2 * i + 1] = p.y;
    }
    k_poly(q, sd.np, 1, lw, a);
}

static void sd_ext(f32 y0, f32 y1, f32 side, f32 top, f32 lw, f32 a)
{
    f32 q[80];
    P2 *t = (P2 *)q, b[40];
    uint8_t f[40];
    int i, n = sd.np;
    for (i = 0; i < n; i++)
        t[i] = sd_pt(sd.qx[i], y1, sd.qz[i]);
    k_mode(G_PAINT);
    if (y1 - y0 > 0.01f) {
        for (i = 0; i < n; i++)
            b[i] = sd_pt(sd.qx[i], y0, sd.qz[i]);
        for (i = 0; i < n; i++) {
            int j = i + 1 < n ? i + 1 : 0;
            f[i] = sd_area(t[i], b[i], b[j]) > 0.0f;
            if (f[i])
                sd_quad(t[i], b[i], b[j], t[j], side);
        }
        if (a > 0.0f)
            for (i = 0; i < n; i++) {
                int j = i + 1 < n ? i + 1 : 0, h = i ? i - 1 : n - 1;
                if (f[i])
                    k_line(b[i].x, b[i].y, b[j].x, b[j].y, lw, a);
                if (f[i] != f[h])
                    k_line(t[i].x, t[i].y, b[i].x, b[i].y, lw, a);
            }
    }
    sd_fill(q, n, top);
    if (a > 0.0f)
        k_poly(q, n, 1, lw, a);
    k_mode(G_MAX);
}

static void sd_line(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 w, f32 a)
{
    P2 p = sd_pt(x0, y0, z0), q = sd_pt(x1, y1, z1);
    k_line(p.x, p.y, q.x, q.y, w, a);
}

/* ---- picture ---------------------------------------------------------------------------- */
static f32 kd[13], o_ring[5], o_hit, o_amp, o_clk, o_tap, mal_x[2], mal_h[2];
static uint32_t seen_o;
#define BLACKS 0x54Au                            /* C# D# F# G# A# */
#define BLK(i) ((int)(BLACKS >> (i) & 1u))

static f32 scope_at(const Vis *vis, int i)       /* the sound, -1..1, 34 points of it across the display */
{
    return vis->scope ? clampf(vis->scope[(vis->scope_pos + i * 6) & (SCOPE_N - 1)] * (2.9f / 100.0f), -1.0f, 1.0f) : 0.0f;
}

static void o_screen(const Vis *vis, f32 x, f32 z, f32 w, f32 h)
{
    P2 o = {0.0f, 0.0f};
    int i;
    sd_rrect(x, z, w, h, 6.0f, 2);
    sd_ext(0.0f, 1.5f, 0.0f, 0.0f, 2.0f, 1.0f);
    for (i = 0; i < 24; i++) {
        P2 p = sd_pt(x - w * 0.42f + (f32)i * w * (0.84f / 23.0f), 1.5f, z - scope_at(vis, i) * h * 0.33f);
        if (i)
            k_line(o.x, o.y, p.x, p.y, 2.1f, 1.0f);
        o = p;
    }
}

static void o_knob(const Vis *vis, int i, f32 x, f32 z, f32 r, f32 top)
{
    f32 t = (vis->k[i] - 0.5f) * 0.75f, s = SN(t), c = CS(t);
    sd_circ(x, z, r, 12);
    sd_ext(0.0f, 10.0f, 0.05f, top + 0.1f, 2.0f, 1.0f);
    sd_line(x + s * 1.5f, 10.0f, z - c * 1.5f, x + s * r * 0.88f, 10.0f, z - c * r * 0.88f, 2.6f, 1.0f);
}

static f32 key_x(int i)
{
    int w = 0, k;
    for (k = 0; k < i; k++)
        w += !BLK(k);
    return -65.5f + ((f32)w - (BLK(i) ? 0.5f : 0.0f)) * 18.7f;
}

static void o_keys(f32 side)
{
    int row, i;
    for (row = 0; row < 2; row++)
        for (i = 0; i < 13; i++) {
            int b = BLK(i);
            f32 d = kd[i];
            if (b != (row == 0))
                continue;
            sd_rrect(key_x(i), b ? 8.5f : 31.5f, b ? 12.5f : 14.5f, b ? 17.0f : 23.0f, b ? 6.2f : 7.0f, 3);
            sd_ext(0.0f, 4.5f * (1.0f - d) + 0.4f, side, b ? 0.10f + 0.81f * d : 0.30f + 0.63f * d, 1.7f, 1.0f);
        }
}

static void o_name(f32 x)                  /* "OM-2", lying on the case */
{
    static const uint8_t S[19][4] = {            /* (in twentieths) */
        {3, 0, 11, 0}, {11, 0, 14, 4}, {14, 4, 14, 16}, {14, 16, 11, 20}, {11, 20, 3, 20}, {3, 20, 0, 16}, {0, 16, 0, 4}, {0, 4, 3, 0},
        {20, 20, 20, 0}, {20, 0, 28, 11}, {28, 11, 36, 0}, {36, 0, 36, 20}, {43, 10, 52, 10}, {57, 4, 61, 0}, {61, 0, 67, 0}, {67, 0, 70, 4}, {70, 4, 70, 8}, {70, 8, 57, 20}, {57, 20, 71, 20}};
    int i;
    for (i = 0; i < 19; i++)
        sd_line(x + (f32)S[i][0] * 0.32f, 0.0f, -7.2f + (f32)S[i][1] * 0.32f, x + (f32)S[i][2] * 0.32f, 0.0f,
                -7.2f + (f32)S[i][3] * 0.32f, 1.7f, 1.0f);
}

/* the plain layout: the display, four knobs in a row, three buttons and the name */
static void o_top(const Vis *vis, int screen)
{
    int i;
    if (screen)
        o_screen(vis, -49.0f, -23.0f, 38.0f, 36.0f);
    for (i = 0; i < 4; i++)
        o_knob(vis, i, -6.0f + (f32)i * 22.0f, -32.0f, 7.6f, 0.0f);
    for (i = 0; i < 3; i++) {
        sd_rrect(-4.0f + (f32)i * 20.0f, -11.0f, 14.0f, 8.0f, 3.0f, 2);
        sd_ext(0.0f, 2.0f, 0.05f, 0.06f + (i ? 0.0f : 0.7f * o_tap), 1.4f, 0.9f);
    }
    o_name(55.0f);
}

/* a wave that runs up from the case: ring k's outline at y, wider and thinner as it goes */
static void o_wave(f32 x, f32 z, f32 r0, f32 grow, f32 rise, f32 y, f32 w)
{
    int k;
    for (k = 0; k < 5; k++)
        if (o_ring[k] > 0.05f) {
            f32 u = 1.0f - o_ring[k];
            sd_circ(x, z, r0 + u * grow, 24);
            sd_loop(y + u * rise, w * o_ring[k], 0.75f * o_ring[k]);
        }
}

#define O_LIFT 14.0f
enum { EPIANO, BASS1, BRASS1, TUBES, MARIMBA1, HARMONICA1, CLAV1, HARP1, VOICE5 };

static void o_clav(void)                   /* the case opened: its floor and the strings in it */
{
    int i, k;
    sd_rrect(0.0f, 0.0f, 161.5f, 100.0f, 17.0f, 4);
    sd_ext(-24.0f, -14.0f, 0.14f, 0.04f, 2.6f, 1.0f);
    for (i = 0; i < 13; i++) {
        f32 x = key_x(i), d = kd[i], w = d * 2.6f;
        P2 o = sd_pt(x, -13.0f, -42.0f);
        int n = d > 0.05f ? 8 : 1;               /* (one at rest is a straight line) */
        for (k = 1; k <= n; k++) {
            f32 u = (f32)k / (f32)n;
            P2 p = sd_pt(x + w * SN(u * 1.5f + o_clk * 9.0f + (f32)i * 0.16f) * SN(u * 0.5f), -13.0f, -42.0f + u * 84.0f);
            k_line(o.x, o.y, p.x, p.y, 1.2f + d, 0.45f + 0.55f * d);
            o = p;
        }
    }
    sd.yo = 8.0f + 17.0f * minf(1.2f, o_hit);
    sd_rrect(0.0f, 0.0f, 161.5f, 100.0f, 17.0f, 4);
    sd_ext(-6.0f, 0.0f, 0.14f, 0.0f, 2.6f, 1.0f);
}

static void o_harmonica(void)              /* two rows of holes along the front, and the breath from them */
{
    int r, i, k;
    for (r = 0; r < 2; r++)
        for (i = 0; i < 8; i++) {
            static const uint8_t WH[8] = {0, 2, 4, 5, 7, 9, 11, 12};
            f32 x = -59.5f + (f32)i * 17.0f, y = -10.0f - (f32)r * 12.0f, d = kd[WH[i]], q[8];
            static const int8_t C[4][2] = {{-1, 1}, {1, 1}, {1, -1}, {-1, -1}};
            if (r && i < 7 && BLK(WH[i] + 1))
                d = maxf(d, kd[WH[i] + 1]);
            for (k = 0; k < 4; k++) {
                P2 p = sd_pt(x + 5.5f * (f32)C[k][0], y + 3.8f * (f32)C[k][1], 50.0f);
                q[2 * k] = p.x;
                q[2 * k + 1] = p.y;
            }
            k_mode(G_PAINT);
            k_fill(q, 4, 0.95f * d);
            k_mode(G_MAX);
            k_poly(q, 4, 1, 1.6f, 1.0f);
            if (d > 0.1f)
                for (k = 0; k < 3; k++) {
                    f32 u = fr((f32)k * 0.33f + o_clk * 1.6f + (f32)i * 0.21f);
                    sd_line(x + (f32)(k - 1) * 3.0f, y, 60.0f + u * 20.0f, x + (f32)(k - 1) * 7.0f, y - 2.0f, 72.0f + u * 34.0f, 1.6f, d * (1.0f - u));
                }
        }
}

static void o_horn(void)                   /* a bell that opens out of the panel */
{
    P2 a[2][8];
    f32 y = 0.0f, r = 0.0f, fl = 17.0f * (1.0f + 0.25f * o_hit);
    int k, s;
    for (k = 0; k <= 7; k++) {
        f32 u = (f32)k * (1.0f / 7.0f);
        r = 5.0f + fl * u * u * u + 2.0f * u;
        y = u * 42.0f;
        a[0][k] = sd_pt(50.0f + sd.m[0][0] * r, y, -22.0f + sd.m[0][2] * r);
        a[1][k] = sd_pt(50.0f - sd.m[0][0] * r, y, -22.0f - sd.m[0][2] * r);
        if (k < 7) {                             /* (its bands, bottom to top, each hiding the one under it) */
            sd_circ(50.0f, -22.0f, r, 10);
            sd_ext(y, y + 6.0f, 0.10f + 0.05f * (f32)(k & 1), 0.05f, 1.6f, k ? 0.0f : 1.0f);
        }
    }
    for (s = 0; s < 2; s++)
        for (k = 0; k < 7; k++)
            k_line(a[s][k].x, a[s][k].y, a[s][k + 1].x, a[s][k + 1].y, 2.2f, 1.0f);
    sd_circ(50.0f, -22.0f, r, 20);
    sd_ext(y, y, 0.0f, 0.03f + 0.5f * o_hit, 2.6f, 1.0f);
    sd_circ(50.0f, -22.0f, r * 0.45f, 14);
    sd_ext(y - 3.0f, y - 3.0f, 0.0f, 0.0f, 1.5f, 0.8f);
}

static void o_marimba(f32 dt)
{
    int row, i, k, n = 0, tgt[2] = {-1, -1};
    for (row = 0; row < 2; row++)
        for (i = 0; i < 13; i++) {
            int b = BLK(i);
            f32 x = key_x(i), d = kd[i], l = (b ? 22.0f : 36.0f) - (f32)i * 0.9f, up = 2.0f * (1.0f - d);
            if (b != (row == 0))
                continue;
            sd_rrect(x, b ? -4.0f : 28.0f - (f32)i * 0.2f, b ? 12.0f : 15.5f, l, 3.0f, 1);
            sd_ext(1.5f + up, 5.0f + up, 0.0f, (b ? 0.10f : 0.28f) + 0.65f * d, 1.7f, 1.0f);
            if (!b) {
                P2 p = sd_pt(x, 5.0f + up, 28.0f + l * 0.33f);
                k_disc(p.x, p.y, 1.2f, 1.0f);
            }
        }
    for (i = 0; i < 13 && n < 2; i++)
        if (kd[i] > 0.3f)
            tgt[n++] = i;
    for (k = 0; k < 2; k++) {                    /* two mallets, over to what is struck */
        f32 z = tgt[k] >= 0 && BLK(tgt[k]) ? -2.0f : 26.0f, out = k ? 14.0f : -14.0f;
        P2 p;
        if (tgt[k] >= 0) {
            mal_x[k] = to_ease(mal_x[k], key_x(tgt[k]), 30.0f, dt);
            mal_h[k] = to_ease(mal_h[k], 9.0f, 40.0f, dt);
        } else
            mal_h[k] = to_ease(mal_h[k], 30.0f, 10.0f, dt);
        sd_line(mal_x[k], mal_h[k], z, mal_x[k] * 1.1f + out, mal_h[k] + 34.0f, z + 52.0f, 2.6f, 1.0f);
        p = sd_pt(mal_x[k], mal_h[k], z);
        k_mode(G_PAINT);
        k_disc(p.x, p.y, 6.0f, 0.55f);
        k_mode(G_MAX);
        k_ring(p.x, p.y, 6.0f, 2.0f, 1.0f);
    }
}

static f32 arm(f32 u) { return 86.0f - 46.0f * u + 10.0f * SN(u * 0.9f); }
static void o_harp(void)                   /* the arm, and a string to it from every key */
{
    P2 o = {0.0f, 0.0f};
    int i, k;
    for (i = 0; i <= 12; i++) {
        f32 u = (f32)i * (1.0f / 12.0f);
        P2 p = sd_pt(-72.0f + u * 144.0f, arm(u), -6.0f);
        if (i)
            k_line(o.x, o.y, p.x, p.y, 4.4f, 1.0f);
        o = p;
    }
    sd_line(-72.0f, 0.0f, -6.0f, -72.0f, 86.0f, -6.0f, 4.4f, 1.0f);
    sd_line(72.0f, 0.0f, -6.0f, 72.0f, arm(1.0f), -6.0f, 2.4f, 1.0f);
    for (i = 0; i < 13; i++) {
        f32 x = key_x(i), top = arm((x + 72.0f) * (1.0f / 144.0f)), d = kd[i];
        int n = d > 0.05f ? 8 : 1;
        o = sd_pt(x, 1.0f, -2.0f);
        for (k = 1; k <= n; k++) {
            f32 u = (f32)k / (f32)n;
            P2 p = sd_pt(x + 3.4f * d * SN(u * 0.5f) * SN(o_clk * 8.0f + (f32)i * 0.37f + u), 1.0f + (top - 1.0f) * u, -2.0f - 4.0f * u);
            k_line(o.x, o.y, p.x, p.y, 1.1f + 1.2f * d, 0.5f + 0.5f * d);
            o = p;
        }
    }
}

/* VOICE 5: breath. From every key that is held a sheaf of fine lines goes up like warm air: it sways, opens the
 * higher it gets, and is lost at the top */
static void o_breath(void)
{
    int i, j, k, held = 0, ns;
    for (i = 0; i < 13; i++)
        held += kd[i] > 0.05f;
    ns = held > 5 ? 3 : held > 3 ? 4 : 6;        /* (fewer lines each when there are many) */
    for (i = 0; i < 13; i++) {
        f32 d = kd[i], x = key_x(i), z = BLK(i) ? 6.0f : 28.0f, h = (116.0f - 2.0f * (f32)i) * smooth01(d);
        f32 ph = o_clk * 0.22f + (f32)i * 0.19f, sway = 9.0f + 9.0f * o_amp;
        if (d <= 0.05f)
            continue;
        for (j = 0; j < ns; j++) {
            f32 s = ((f32)j + 0.5f) / (f32)ns * 2.0f - 1.0f, own = (f32)j * 0.11f;
            P2 o = sd_pt(x + s * 3.0f, 4.0f, z);
            for (k = 1; k <= 11; k++) {
                f32 u = (f32)k * (1.0f / 11.0f), open = s * (3.0f + 15.0f * u * u);
                P2 p = sd_pt(x + open + sway * u * SN(ph - 0.55f * u) + 4.0f * u * SN(ph * 2.0f + own - 1.1f * u), 4.0f + h * u, z - 14.0f * u);
                f32 pulse = 0.65f + 0.35f * SN(o_clk * 1.3f - u * 1.6f + own);     /* (brighter places travel up it) */
                k_line(o.x, o.y, p.x, p.y, 2.2f - 1.0f * u, minf(1.0f, 1.3f * d * (1.0f - u * u * u) * pulse));
                o = p;
            }
        }
    }
}

static void orig_draw(const Vis *vis)
{
    f32 dt = vis->dt, s5, s10, hit = 0.0f, side, tp;
    int i, k, v = iclamp(vis->algo, 0, 8), down[13] = {0};
    if (vis->fresh) {
        seen_o = vis->notes;
        for (i = 0; i < 13; i++) kd[i] = 0.0f;
        for (i = 0; i < 5; i++) o_ring[i] = 0.0f;
        o_hit = o_amp = o_clk = o_tap = 0.0f;
        mal_x[0] = -20.0f; mal_x[1] = 30.0f;
        mal_h[0] = mal_h[1] = 30.0f;
    }
    o_clk += dt;
    if (o_clk > 1000.0f) o_clk -= 1000.0f;       /* (the sways' whole periods) */
    if (vis->notes != seen_o) {
        seen_o = vis->notes;
        hit = 1.0f;
        for (k = 0; k < 5; k++)
            if (o_ring[k] <= 0.0f || k == 4) {
                o_ring[k] = 1.0f;
                break;
            }
    }
    for (k = 0; k < 5; k++)
        o_ring[k] = maxf(0.0f, o_ring[k] - dt * 0.9f);
    o_hit = maxf(hit, o_hit * exp2x(-6.5f * dt));
    o_amp = to_ease(o_amp, sat(vis->level * 2.4f), 16.0f, dt);
    o_tap = to_ease(o_tap, vis->beat < 0.4f ? 1.0f : 0.0f, 20.0f, dt);
    for (i = 0; i < 24; i++)                     /* the keys held, folded into the one octave there is */
        if (vis->held >> i & 1u)
            down[i > 12 ? i - 12 : i] = 1;
    for (i = 0; i < 13; i++)
        kd[i] = to_ease(kd[i], (f32)down[i], down[i] ? 42.0f : (v == TUBES || v == HARP1 || v == VOICE5 ? 5.5f : 26.0f), dt);

    s5 = SN(o_clk * 0.2f);
    s10 = SN(o_clk * 0.1f);
#define T(rad) ((rad) * (1.0f / TAU))
    switch (v) {
    default: sd_cam(T(-0.42f + 0.06f * s5), T(0.74f), 0.0f, 470.0f, 120.0f, 108.0f); break;
    case BASS1: sd_cam(T(0.07f * s10), T(0.76f), 0.0f, 340.0f, 120.0f, 122.0f + 5.0f * o_hit); sd.s[1] = 1.0f - 0.3f * o_hit; break;
    case BRASS1: sd_cam(T(0.6f * s10 + 0.15f), T(0.70f), 0.0f, 470.0f, 118.0f, 128.0f); break;
    case TUBES: sd_cam(T(-0.30f + 0.10f * s5), T(0.52f), 0.0f, 480.0f, 120.0f, 142.0f); break;
    case MARIMBA1: sd_cam(T(0.30f + 0.10f * s5), T(0.86f), 0.0f, 430.0f, 120.0f, 108.0f); break;
    case HARMONICA1: sd_cam(T(0.40f * s5), T(0.42f), T(0.05f * s5), 400.0f, 120.0f, 112.0f); break;
    case CLAV1: sd_cam(T(-0.38f + 0.08f * s10), T(0.62f), 0.0f, 470.0f, 120.0f, 122.0f); break;
    case HARP1: sd_cam(T(0.34f + 0.10f * s10), T(0.44f), 0.0f, 480.0f, 120.0f, 150.0f); break;
    case VOICE5: sd_cam(T(-0.24f + 0.12f * s10), T(0.50f), T(0.03f * s5), 480.0f, 120.0f, 158.0f); break;
    }
#undef T
    sd.cy -= O_LIFT;                             /* (0.07: all of them a little higher) */
    side = v == BRASS1 || v == HARP1 || v == TUBES || v == VOICE5 ? 0.17f : 0.0f;
    tp = v == BRASS1 ? 0.08f : 0.0f;
    if (v == EPIANO)
        for (k = 0; k < 5; k++)
            if (o_ring[k] > 0.05f) {
                f32 u = 1.0f - o_ring[k];
                sd_rrect(0.0f, 0.0f, 170.0f + u * 90.0f, 108.0f + u * 90.0f, 20.0f + u * 30.0f, 4);
                sd_loop(-22.0f, 1.0f + 3.0f * o_ring[k], 0.8f * o_ring[k]);
            }
    if (v == CLAV1)
        o_clav();
    else {
        sd_rrect(0.0f, 0.0f, 161.5f, 100.0f, 17.0f, 5);
        sd_ext(v == HARMONICA1 ? -32.0f : -22.0f, 0.0f, side, tp, 2.8f, 1.0f);
        if (tp <= 0.0f) {
            sd_rrect(0.0f, 0.0f, 153.0f, 91.5f, 13.0f, 3);
            sd_loop(0.1f, 1.0f, 0.35f);
        }
    }
    switch (v) {
    default: o_top(vis, 1); break;
    case BASS1:                                  /* a loudspeaker for a display */
        for (k = 0; k < 4; k++) {
            f32 y = k ? 2.0f + o_hit * ((f32)k * 2.6f + 3.0f) : 0.0f;
            sd_circ(-47.0f, -22.0f, 24.0f - (f32)k * 5.6f + (k ? o_hit * 1.5f : 0.0f), k < 2 ? 22 : 14);
            sd_ext(y, y, 0.0f, k == 3 ? 0.7f : 0.08f + 0.1f * (f32)k, k ? 1.6f : 2.4f, 1.0f);
        }
        o_wave(-47.0f, -22.0f, 24.0f, 70.0f, 46.0f, 20.0f, 2.2f);
        o_top(vis, 0);
        break;
    case BRASS1:
        o_screen(vis, -45.0f, -24.0f, 46.0f, 36.0f);
        for (i = 0; i < 4; i++)
            o_knob(vis, i, i & 1 ? 12.0f : -6.0f, i & 2 ? -14.0f : -34.0f, 6.6f, tp);
        o_horn();
        break;
    case TUBES:
        for (i = 0; i < 13; i++) {               /* (each a six-sided bar: at this size it is round) */
            f32 d = kd[i];
            sd_circ(-69.0f + (f32)i * 11.5f, -41.0f, 3.9f, 6);
            sd_ext(6.0f - 3.0f * d, 74.0f - (f32)i * 3.1f + 4.0f * d, 0.10f + 0.8f * d, 0.2f + 0.8f * d, 1.5f, 1.0f);
        }
        o_screen(vis, -50.0f, -19.0f, 34.0f, 26.0f);
        for (i = 0; i < 4; i++)
            o_knob(vis, i, -14.0f + (f32)i * 20.0f, -20.0f, 6.6f, 0.0f);
        break;
    case MARIMBA1:
        o_screen(vis, -49.0f, -27.0f, 36.0f, 30.0f);
        for (i = 0; i < 4; i++)
            o_knob(vis, i, -6.0f + (f32)i * 22.0f, -33.0f, 7.0f, 0.0f);
        break;
    case HARMONICA1: o_harmonica(); o_top(vis, 1); break;
    case HARP1:
        o_screen(vis, -52.0f, -24.0f, 32.0f, 30.0f);
        for (i = 0; i < 4; i++)
            o_knob(vis, i, -20.0f + (f32)i * 19.0f, -34.0f, 6.2f, 0.0f);
        break;
    case VOICE5:
        o_screen(vis, -50.0f, -21.0f, 34.0f, 28.0f);
        for (i = 0; i < 4; i++)
            o_knob(vis, i, -14.0f + (f32)i * 20.0f, -22.0f, 6.6f, 0.0f);
        break;
    }
    if (v == MARIMBA1)
        o_marimba(dt);
    else
        o_keys(side);
    if (v == HARP1)
        o_harp();
    if (v == VOICE5)
        o_breath();
}


/* which picture suits which of the 32 */
static const uint8_t PIC[32] = {
    EPIANO, EPIANO, CLAV1, CLAV1, CLAV1, HARP1, TUBES, HARMONICA1,
    BASS1, BASS1, BASS1, BASS1, BASS1, BASS1, BASS1, BASS1,
    BRASS1, BRASS1, HARP1, VOICE5, HARMONICA1, VOICE5, EPIANO, BRASS1,
    TUBES, MARIMBA1, MARIMBA1, EPIANO, HARP1, CLAV1, TUBES, MARIMBA1};
void fig_om1(uint32_t colour, int fresh, f32 dt)
{
    Vis v;
    int i;
    ink = colour;
    v.dt = dt; v.level = vw.hit * 0.5f; v.beat = vw.play ? fr(vw.pos * 0.25f) : 1.0f;
    for (i = 0; i < 4; i++) v.k[i] = vw.k[i] * 0.01f;
    v.notes = (uint32_t)vw.nh; v.held = eng_held(ORIG); v.scope = om_scope; v.scope_pos = om_scope_at; v.fresh = fresh;
    v.algo = PIC[T->snd[ORIG] & 31];
    orig_draw(&v);
}

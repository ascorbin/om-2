/* OM-2's eight figures, after drawings by Owi Mahn (traced), each a puppet of lines that plays with the sound. */
#include "gfx.h"
#include "state.h"
#include "takeo.h"

typedef struct { V2 *p; int n; } Po;
/* every sound its own world: ground, body, second, third and fourth colour */
static const uint32_t WE[8][8][5] = {
    {{0x000000, 0x0FB060, 0x0A8CFF, 0xFF1A1A, 0xFF6A00}, {0xFFE600, 0xFF5A00, 0x0A8CFF, 0xFF1A1A, 0x0FB060}, {0x0A8CFF, 0xFF7800, 0xFFFFFF, 0xFF1A1A, 0x0A50FF}, {0x000000, 0xFF00E6, 0xFF820A, 0x0A9CFF, 0xFF820A}, {0x3214B4, 0xFFC400, 0xFF5A00, 0xFF1A1A, 0x0FB060}, {0xFF1464, 0xC8FF14, 0xFFFFFF, 0x0A50FF, 0x0A50FF}, {0x000000, 0xE81414, 0xFFFFFF, 0xFFE600, 0xFFE600}, {0x00B4A0, 0xFF8CC8, 0xFFE600, 0xFF1A1A, 0x0A50FF}},
    {{0x000000, 0xFF1464, 0xE85A00, 0x0A8CFF, 0xFF7A00}, {0x0A4632, 0xFFC400, 0xFF5A00, 0xC8FF14, 0xFFFFFF}, {0x000000, 0xFFC400, 0x9A28F0, 0x00DCC8, 0xFF3CA6}, {0xFF8C00, 0x1432D2, 0xE8141E, 0xFFE600, 0x00C8DC}, {0xA00A50, 0xFF7A00, 0x0FB060, 0xFFE600, 0xFF3CA6}, {0x000000, 0x00C8DC, 0xFF3CA6, 0xFFE600, 0xFFFFFF}, {0x5046C8, 0xC8D2DC, 0xFF5A00, 0xC8FF14, 0xFFE600}, {0x000000, 0xA0A8B0, 0xE8141E, 0xFFFFFF, 0xFF5A00}},
    {{0x000000, 0xFF6A00, 0x0A8CFF, 0xD81414, 0xFFD800}, {0x1E3CC8, 0xFFC400, 0xFF3CA6, 0xFF1A1A, 0x00DCC8}, {0x000000, 0x9A28F0, 0xC8FF14, 0xFF3CA6, 0xC8FF14}, {0xFFD000, 0xE8141E, 0x0A50FF, 0x0A50FF, 0x0FB060}, {0x000000, 0x00C8A0, 0xFF5A00, 0xFF5A00, 0xFFE600}, {0x96146E, 0x00C8DC, 0xFFE600, 0xFFE600, 0xFF6A00}, {0x0A5046, 0xFF8CB4, 0xFFE600, 0xE8141E, 0xFFE600}, {0x000000, 0x3C78FF, 0xFF1A1A, 0xFF1A1A, 0xFFE600}},
    {{0x000000, 0xFFE600, 0x2A9CF0, 0xFF9A00, 0xFFFFFF}, {0x1E46C8, 0xFFE600, 0xFF3CA6, 0xFF9A00, 0xFFFFFF}, {0x000000, 0x8CE614, 0xFF3CA6, 0x0FB060, 0xFFFFFF}, {0xE81428, 0xFF9A00, 0x00DCFF, 0xFFE600, 0xFFFFFF}, {0x000000, 0xFF3C5A, 0x8CE614, 0xFF9A00, 0xFFFFFF}, {0x14786E, 0xFF8C00, 0xFFE600, 0xFF5A00, 0xFFFFFF}, {0x000000, 0x00C8DC, 0xFFE600, 0x3C78FF, 0xFFFFFF}, {0x000000, 0xFF820A, 0x0A9CFF, 0xFF00E6, 0x0A9CFF}},
    {{0x000000, 0xE83A00, 0x64FF00, 0x7DFF00, 0xFFFFFF}, {0x000000, 0x0A9CFF, 0xFF820A, 0xFFE600, 0xFFFFFF}, {0x000000, 0x0A96C8, 0xFF8C00, 0xFF8C00, 0xFFFFFF}, {0xFFC400, 0xD2146E, 0x00C8DC, 0x00E6FF, 0xFFFFFF}, {0x28288C, 0xFF8C14, 0x00F0C8, 0x00F0C8, 0xFFFFFF}, {0x000000, 0xA03CF0, 0xFFE600, 0xFFE600, 0xFFFFFF}, {0xC81E1E, 0xFFB400, 0x0A50FF, 0x00C8FF, 0xFFFFFF}, {0x000000, 0xFF820A, 0x0A9CFF, 0xFF00E6, 0xFFFFFF}},
    {{0x000000, 0xFF00E6, 0x0A9CFF, 0xFFE600, 0x0A9CFF}, {0x000000, 0xFF820A, 0x000000, 0x0A9CFF, 0x0A14DC}, {0x000000, 0x0A9CFF, 0xFF820A, 0xFF00E6, 0xFF820A}, {0xFFE000, 0x0A8CFF, 0x0FB060, 0xFF1A1A, 0xE8141E}, {0x000000, 0xFF5A00, 0x00C8DC, 0xFFE600, 0x00C8FF}, {0x6E1450, 0xFFB400, 0xFF3CA6, 0x00F0FF, 0x00C8DC}, {0x000000, 0x00BE82, 0x9A28F0, 0xFF8C00, 0xFFE600}, {0xE6320A, 0x282878, 0xFFE600, 0xFFE600, 0xC8FF14}},
    {{0x000000, 0x0A78F0, 0xFF2A14, 0xFFC400, 0xFFFFFF}, {0xFF5078, 0x0A46C8, 0xFFE600, 0xFFFFFF, 0xFFE600}, {0x000000, 0xFF820A, 0x0A9CFF, 0xFF00E6, 0x0A9CFF}, {0x505A64, 0xC8FF14, 0xFF5A00, 0xFFE600, 0xFF5A00}, {0x3C1E78, 0xFFB4DC, 0xFF5A00, 0xFFE600, 0x00DCFF}, {0x000000, 0x0A9CFF, 0xFF00E6, 0xFFE600, 0xFF820A}, {0x000000, 0xB4C8DC, 0x00B4FF, 0xFFFFFF, 0x00B4FF}, {0x000000, 0xFF1E1E, 0xFF8C00, 0xFFE600, 0xFFE600}},
    {{0x000000, 0xE80A14, 0xFF1A1A, 0xFFD000, 0x148C78}, {0x0A3264, 0xFF6E00, 0xFFE600, 0xFFFFFF, 0x00C8DC}, {0xFFD200, 0x28282D, 0xFF1A1A, 0xFF7800, 0x0A8CFF}, {0x000000, 0x00B4C8, 0xFF3CA6, 0xFFE600, 0xFF3CA6}, {0x000000, 0x8C28F0, 0xC8FF14, 0xFFFFFF, 0xC8FF14}, {0xC80F1E, 0x0A50FF, 0xFFC800, 0xFFFFFF, 0xFFC800}, {0x0F5A3C, 0xFF96BE, 0xFF5A00, 0xFFE600, 0x0A8CFF}, {0x000000, 0xFFAA00, 0x0A78FF, 0x00F0FF, 0xE8141E}}};
typedef struct { uint8_t p; uint32_t b, a, s, c[5]; } Gr;
enum { LATTICE, PLUS, ZIGZAG, SQUARES, RINGS, CHEVRON, DASHES, BALLS };
/* VIRUS: eight painted grounds, after Owi Mahn's "Taifun": the dragon, its second colour, a seam along its line (1: none), the pattern's colours */
static const Gr GR[8] = {
    {LATTICE, 0xFF14DC, 0x0A9CFF, 0x0A9CFF, {0x000000, 0xFF820A, 0x0A9CFF}},
    {PLUS, 0xFF820A, 0xFFE600, 1, {0xFF14DC, 0x000000, 0x5A28D2, 0x14C8F0, 0xFFE600}},
    {ZIGZAG, 0x0A9CFF, 0xFF820A, 1, {0x000000, 0xFF820A, 0xFF14DC, 0x3C78F0}},
    {SQUARES, 0x6E28AA, 0xFF820A, 1, {0xFFF000, 0xFF820A, 0x000000}},
    {RINGS, 0xFF14DC, 0x1EDC14, 0x1EC8D2, {0xFF820A, 0x1EC8D2, 0x2832DC, 0xFF3C78, 0x1EDC14}},
    {CHEVRON, 0xFF14DC, 0x1EDC14, 1, {0x000000, 0x0FC814}},
    {DASHES, 0xFF820A, 0xC828E6, 1, {0x0A9CFF, 0x0A14DC, 0x000000, 0xC828E6}},
    {BALLS, 0xFF14DC, 0x1EDC14, 1, {0xFF820A, 0x000000, 0xFF3CA6, 0x1EDC14, 0x0A9CFF}}};
/* and eight of germs, after his "Virus": ground, dragon, seam, a germ's filling, its screen tone, its knobs, how (1 as a colour: none) */
enum { G_PLAIN, G_KNOBS, G_SPIKES, G_RING, G_DASH, G_WORMS };
static const struct { uint32_t g, b, s, f, d, k; uint8_t how; } GE[8] = {
    {0xC80A14, 0x0A9CFF, 1, 0x5A0082, 0xA89A9A, 0xFF3C28, G_KNOBS}, {0x3C1E8C, 0x00C8DC, 1, 1, 0xB49AB4, 0xF032DC, G_SPIKES},
    {0x000000, 0x0A9CFF, 0x3C9C5A, 0x960032, 0xFF2828, 0xFFFFFF, G_RING}, {0xFF8C0A, 0x1E50D2, 1, 0xFFD896, 0xFFFFFF, 1, G_PLAIN},
    {0xFFFFFF, 0x6E6E6E, 1, 0x1E1E3C, 0xFF1464, 0xFF1464, G_KNOBS}, {0xA00A14, 0x5046DC, 1, 0x14D214, 0x0A780A, 1, G_PLAIN},
    {0x000000, 0xF0DC0A, 1, 0x5000A0, 1, 0xE6C800, G_DASH}, {0xC80A14, 0x0A9CFF, 1, 1, 0xFFFFFF, 0x000000, G_WORMS}};
/* ORIG: two worlds a bank: ground, the left player, the right one, the balls that sound, those that drive; the FM-1's body and eyes */
static const uint32_t OC[8][7] = {
    {0x000000, 0x9AA2AC, 0xFF3C14, 0xFFC400, 0x9AA2AC, 0xFFC400, 0xFF3C14}, {0x1E46C8, 0xFFE600, 0xFF3CA6, 0xFFE600, 0xFF3CA6, 0x00C8DC, 0xFF3CA6},
    {0xFFD000, 0x1432D2, 0xE8141E, 0xE8141E, 0x1432D2, 0x0FB060, 0xFFFFFF}, {0x000000, 0xFF820A, 0xFF00E6, 0x0A9CFF, 0xFF00E6, 0x0A9CFF, 0xFF820A},
    {0x000000, 0xFF14A0, 0x00C8DC, 0x00C8DC, 0xFF14A0, 0xFFE600, 0xFF14A0}, {0xA0003C, 0xFFB400, 0x00C8DC, 0xFFB400, 0x00C8DC, 0xFF78AA, 0xFFB400},
    {0x0A5046, 0xFF7A00, 0xC8FF14, 0xC8FF14, 0xFF7A00, 0xFF3CA6, 0xC8FF14}, {0x000000, 0x3C78FF, 0x0FB060, 0xFFE600, 0x3C78FF, 0xFF5A00, 0xFFE600}};
static int fid(void) { return eid(vw.g, T->snd[vw.g] & (NSND(vw.g) - 1)); }        /* the number a picture and its colours go by */
static int two_bars(void) { return (vw.play ? ifloor(vw.pos / 16.0f) : ifloor(vw.t / 2.1f)) & 1; }
uint32_t fig_ground(void) { return 0x111111u; }      /* (all of them have a wild one now) */
uint32_t hue_of(int g, int i)
{
    int k = eid(g, T->snd[g] & (NSND(g) - 1)), n = rid(g, T->snd[g]);
    if (k == 8) { const Gr *q = &GR[n]; return i ? q->a : q->b; }
    if (k == 9) { const uint32_t *q = OC[(T->snd[ORIG] & 31) >> 2]; return i ? q[3] == q[1] ? q[2] : q[3] : q[1]; }
    { const uint32_t *w = WE[k][n]; uint32_t c = i ? w[k < 2 ? 2 : 3] : w[1]; return c == 0x282878 ? 0x5A5AFF : c; }
}
#define C0 (WE[fid() & 7][rid(vw.g, T->snd[vw.g])][1])
#define C2 (WE[fid() & 7][rid(vw.g, T->snd[vw.g])][2])
#define C3 (WE[fid() & 7][rid(vw.g, T->snd[vw.g])][3])
#define C4 (WE[fid() & 7][rid(vw.g, T->snd[vw.g])][4])

/* ---- points: "x,y x,y ..." as traced ---- */
static Po P(const char *s)
{
    Po o;
    const char *q = s;
    int n = 1, i, k, neg, v;
    for (; *q; q++) if (*q == ' ') n++;
    o.p = g_pts(n); o.n = imin(n, 200);
    for (i = 0; i < o.n; i++) {
        for (k = 0; k < 2; k++) {
            neg = 0; v = 0;
            if (*s == '-') { neg = 1; s++; }
            while (*s >= '0' && *s <= '9') v = v * 10 + *s++ - '0';
            if (neg) v = -v;
            if (k) o.p[i].y = (f32)v; else o.p[i].x = (f32)v;
            if (*s) s++;
        }
    }
    return o;
}
static Po cat(Po a, Po b)
{
    Po o;
    int i;
    o.n = a.n + b.n; o.p = g_pts(o.n);
    for (i = 0; i < a.n; i++) o.p[i] = a.p[i];
    for (i = 0; i < b.n; i++) o.p[a.n + i] = b.p[i];
    return o;
}
static Po part(Po a, int i, int n) { a.p += i; a.n = n; return a; }
static Po map(Po a, f32 kx, f32 ky, f32 ox, f32 oy)
{
    Po o;
    int i;
    o.n = a.n; o.p = g_pts(a.n);
    for (i = 0; i < a.n; i++) { o.p[i].x = a.p[i].x * kx + ox; o.p[i].y = a.p[i].y * ky + oy; }
    return o;
}
static Po turn(Po a, f32 x, f32 y, f32 an)
{
    f32 c = cosr(an), s = sinr(an);
    Po o;
    int i;
    o.n = a.n; o.p = g_pts(a.n);
    for (i = 0; i < a.n; i++) { f32 u = a.p[i].x - x, v = a.p[i].y - y; o.p[i].x = x + u * c - v * s; o.p[i].y = y + u * s + v * c; }
    return o;
}
static Po pt(f32 x, f32 y) { Po o; o.p = g_pts(1); o.n = 1; o.p->x = x; o.p->y = y; return o; }
static Po ell(f32 x, f32 y, f32 rx, f32 ry, int n) { Po o; o.p = g_ellp(x, y, rx, ry, n); o.n = n; return o; }
/* a finger: its points turn about the knuckle, and those of its tip about the middle joint as well; the two ends stay */
static Po finger(Po p, f32 kx, f32 ky, f32 mx, f32 my, int t0, int t1, f32 a, f32 b)
{
    Po q = turn(p, kx, ky, a), m = turn(pt(mx, my), kx, ky, a), t = turn(q, m.p->x, m.p->y, b), o;
    int i;
    o.n = p.n; o.p = g_pts(p.n);
    for (i = 0; i < p.n; i++) o.p[i] = i == 0 || i == p.n - 1 ? p.p[i] : i >= t0 && i <= t1 ? t.p[i] : q.p[i];
    return o;
}
static Po zig(f32 ax, f32 ay, f32 bx, f32 by, int n, f32 d)
{
    f32 L = rsqrtf((bx - ax) * (bx - ax) + (by - ay) * (by - ay)), nx = -(by - ay) * L, ny = (bx - ax) * L;
    Po o;
    int i;
    o.n = n * 2 + 1; o.p = g_pts(o.n);
    for (i = 0; i <= n * 2; i++) { f32 t = (f32)i / (f32)(n * 2), k = i & 1 ? d : 0.0f; o.p[i].x = ax + (bx - ax) * t + nx * k; o.p[i].y = ay + (by - ay) * t + ny * k; }
    return o;
}
static void pen(Po p, int cl, f32 w, uint32_t c, f32 a) { g_pen(p.p, p.n, cl, w, c, a); }
static void line(Po p, f32 w) { g_pen(p.p, p.n, 0, w, WHITE, 0.7f); }
static void loop(Po p, f32 w) { g_pen(p.p, p.n, 1, w, WHITE, 0.7f); }
static void paint(Po p, uint32_t c, f32 dx, f32 dy, f32 a) { g_paint(p.p, p.n, c, dx, dy, a); }
static void F(Po p, uint32_t c, f32 dir) { g_dir(dir); g_paint(p.p, p.n, c, 2.0f, -1.5f, 1.3f); }
static void film(Po p, uint32_t c) { g_film(p.p, p.n, c); }
static void blk(Po p, f32 a) { g_paint(p.p, p.n, BLACK, 0, 0, a); }
static void shade(Po p, uint32_t c) { g_dots(p.p, p.n, c); }

/* ---- splashes thrown by a note, and flames ---- */
static struct { f32 x, y, d, spread, far, a; int n, s; uint32_t c[3]; int nc; } spl[4];
static int spl_i;
static struct { uint8_t on, k, ring; f32 x, y, u, v, s, r, cx, t, L; uint32_t c; } fl[14];
static uint32_t seed = 0x1234567;
static int o_fresh = 1;
static f32 o_dt, wspin;
#define RND rng01(&seed)
static void splash(f32 x, f32 y, f32 d, int n, uint32_t a, uint32_t b, uint32_t c, f32 spread, f32 far)
{
    int i = spl_i = (spl_i + 1) & 3;
    spl[i].x = x; spl[i].y = y; spl[i].d = d; spl[i].n = n; spl[i].spread = spread; spl[i].far = far; spl[i].a = 1.0f;
    spl[i].s = (int)(RND * 9999.0f); spl[i].c[0] = a; spl[i].c[1] = b; spl[i].c[2] = c; spl[i].nc = c ? 3 : 2;
}
static void splashes(void)
{
    int j, i;
    for (j = 0; j < 4; j++) if (spl[j].a > 0.0f) for (i = 0; (f32)i < (f32)spl[j].n * spl[j].a; i++) {
        f32 a = spl[j].d + (H0(spl[j].s + i) - 0.5f) * 2.0f * spl[j].spread, r = 6.0f + H0(spl[j].s + i * 3 + 500) * spl[j].far * (1.25f - spl[j].a * 0.45f);
        f32 z = H0(spl[j].s + i * 7 + 900), c = cosr(a), s = sinr(a), x = spl[j].x + c * r, y = spl[j].y + s * r;
        z = z * z * z * 6.0f + 0.8f;
        g_cap(x - c * z * 0.7f, y - s * z * 0.7f, x + c * z * 0.7f, y + s * z * 0.7f, z * 0.8f, spl[j].c[i % spl[j].nc]);
    }
}
static void flame(int k, f32 x, f32 y, f32 u, f32 v, f32 s, uint32_t c, f32 L, f32 cx, f32 r)
{
    int i;
    for (i = 0; i < 14; i++) if (!fl[i].on) {
        fl[i].on = 1; fl[i].ring = 0; fl[i].k = (uint8_t)k; fl[i].x = x; fl[i].y = y; fl[i].u = u; fl[i].v = v; fl[i].s = s; fl[i].c = c; fl[i].L = L; fl[i].cx = cx; fl[i].r = r; fl[i].t = 0.0f;
        return;
    }
}
static void flames(void)
{
    static const char *const FL[3] = {"0,0 6,28 18,50 42,60 70,56 96,48 82,38 70,30 50,40 24,34", "0,0 -12,24 -6,44 16,56 12,30", "0,0 22,10 30,26 18,44 -8,56 -4,36 8,22"};
    int i;
    for (i = 0; i < 14; i++) if (fl[i].on && !fl[i].ring) {
        f32 u = fl[i].t / fl[i].L, s = fl[i].s * (u < 0.25f ? 0.55f + u * 1.8f : 1.0f) * (1.0f - maxf(0.0f, u - 0.55f) * 1.7f);
        Po p;
        if (s < 0.03f) continue;
        p = turn(map(P(FL[fl[i].k]), s, s, fl[i].x - fl[i].cx * s, fl[i].y - 28.0f * s), fl[i].x, fl[i].y, fl[i].r + sinr(fl[i].t * 11.0f) * 0.12f);
        paint(p, fl[i].c, 2, 1, 1.6f);
        pen(p, 1, 2.5f, WHITE, 0.5f);
    }
}
void fig_clear(void)
{
    o_fresh = 1;
    int i;
    for (i = 0; i < 14; i++) fl[i].on = 0;
    for (i = 0; i < 4; i++) spl[i].a = 0.0f;
}
void fig_step(f32 dt)
{
    f32 to = vw.t - vw.bt < vw.bh ? vw.bw : 0.0f;
    int i;
    { static int was; if (vw.nh != was) { wspin += vw.nh & 1 ? 0.35f : 0.2f; was = vw.nh; } } o_dt = dt; wspin = fmodp(wspin, TAU * 4);
    vw.bk += (to - vw.bk) * minf(1.0f, dt * (to > 0.0f ? 13.0f : 7.0f));
    for (i = 0; i < 14; i++) if (fl[i].on) { fl[i].t += dt; fl[i].x += fl[i].u * dt; fl[i].y += fl[i].v * dt; if (fl[i].t >= fl[i].L) fl[i].on = 0; }
    for (i = 0; i < 4; i++) if (spl[i].a > 0.0f) spl[i].a -= dt * 1.5f;
}
void fig_strike(int n, int v)
{
    int i, g = fid();
    {   /* the bird's beak: soft on the hats that count, longer on the open one */
        f32 w = n == 1 ? 0.36f : v > 75 ? 0.2f : 0.05f, q = vw.t - vw.bt;
        if (w >= vw.bw || q > vw.bh) { vw.bw = w; vw.bh = n == 1 ? 0.2f : 0.09f; vw.bt = vw.t; }
        if (v > 75 && q > 0.02f) vw.eb++;
    }
    if (g == 6) {
        flame(0, 58, 90, -44, -8, 0.62f, C2, 1.05f, 96, 0);
        flame(1, 40, 68, -34, -20, 0.5f, C3, 0.85f, 10, 0);
        if (v > 100) flame(2, 34, 104, -50, 5, 0.38f, RND < 0.5f ? C2 : C3, 0.7f, 10, 0);
    }
    if (g == 0) splash(20 + RND * 20, 130, PI, 22, C0, C3, 0, 0.8f, 60);
    if (g == 1 && v > 95) splash(120, 120, -1.2f, 14, C3, C2, C0, 3.1f, 130);
    if (g == 2 || g == 3) splash(150, 165, 0.35f, 40, C0, C2, 0, 0.9f, 100);
    if (g == 5) splash(74, 96, -2.4f, 38, C3, C2, 0, 0.9f, 100);
    if (g == 4) for (i = 0; i < 3; i++) {
        int j;
        for (j = 0; j < 14 && fl[j].on; j++) ;
        if (j < 14) { fl[j].on = fl[j].ring = 1; fl[j].t = 0; fl[j].L = 1.7f; fl[j].x = 60 + RND * 120; fl[j].y = 70; fl[j].u = (RND - 0.5f) * 16; fl[j].v = -30 - RND * 22; fl[j].s = 3 + RND * 5; }
    }
}

/* ---- eyes ---- */
static void iris(f32 x, f32 y, f32 r, f32 look, f32 q1, uint32_t c1, f32 w1, f32 q2, uint32_t c2, f32 w2)
{
    blk(ell(x, y, r, r, 16), 0.5f);
    loop(ell(x, y, r, r, 16), 3.4f);
    if (q1 > 0.0f) pen(ell(x + look * (1 - q1), y, r * q1, r * q1, 12), 1, w1, c1, 0.6f);
    if (q2 > 0.0f) pen(ell(x + look * (1 - q2), y, r * q2, r * q2, 12), 1, w2, c2, 0.6f);
    g_dot(x + look, y, maxf(1.7f, r * 0.16f), WHITE);
}
static f32 lid(int i)                    /* an eye shuts now and then, in a time of its own */
{
    f32 L = 2.4f + H0(i * 5 + 1) * 3.4f, u = fr((vw.t + H0(i * 3 + 200) * 9.0f) / L) * L, a = maxf(0.0f, 1.0f - absf(u - 0.16f) / 0.13f), b = H0(i + 8) < 0.35f ? maxf(0.0f, 1.0f - absf(u - 0.52f) / 0.13f) : 0.0f;
    return 1.0f - maxf(a, b);
}
static void slit(f32 x, f32 y, f32 w, f32 o, uint32_t k, int i)
{
    Po p;
    V2 *q;
    if (i >= 0) o *= lid(i);
    if (o < 0.15f) { p = pt(0, 0); p.p = g_pts(3); p.n = 3; p.p[0].x = x - w; p.p[0].y = y; p.p[1].x = x; p.p[1].y = y + 1.5f; p.p[2].x = x + w; p.p[2].y = y; line(p, 2.6f); return; }
    q = g_pts(6);
    q[0].x = x - w; q[0].y = y; q[1].x = x - w * 0.4f; q[1].y = y - w * 0.42f * o; q[2].x = x + w * 0.4f; q[2].y = q[1].y;
    q[3].x = x + w; q[3].y = y - 0.5f; q[4].x = x + w * 0.4f; q[4].y = y + w * 0.36f * o; q[5].x = x - w * 0.4f; q[5].y = q[4].y;
    p.p = q; p.n = 6;
    blk(p, 0.2f);
    pen(p, 1, 2.2f, WHITE, 0.4f);
    g_dot(x, y, w * 0.34f * o, WHITE);
    g_dot(x, y, w * 0.22f * o, k);
}

#define f(p) map(p, 0.29f, 0.29f, ox, oy)

/* one pull of a broad brush: flat, its ends ragged, a few hairs of the ground left in it */
static void band(const V2 *p, int n, f32 w, uint32_t c, uint32_t bg)
{
    V2 *q = g_pts(n * 2);
    int i, k;
    for (i = 0; i < n; i++) {
        V2 a = p[imax(0, i - 1)], b = p[i], d = p[imin(n - 1, i + 1)];
        f32 x1 = b.x - a.x, y1 = b.y - a.y, x2 = d.x - b.x, y2 = d.y - b.y, l1 = i ? rsqrtf(x1 * x1 + y1 * y1 + 1e-6f) : 0, l2 = i < n - 1 ? rsqrtf(x2 * x2 + y2 * y2 + 1e-6f) : 0, nx, ny, m;
        nx = -(y1 * l1 + y2 * l2); ny = x1 * l1 + x2 * l2;
        m = nx * nx + ny * ny; m = (i && i < n - 1 ? 2.0f : 1.0f) / maxf(m, 0.3f) * (w * 0.5f);
        q[i].x = b.x + nx * m; q[i].y = b.y + ny * m; q[n * 2 - 1 - i].x = b.x - nx * m; q[n * 2 - 1 - i].y = b.y - ny * m;
    }
    g_flat(1); g_paint(q, n * 2, c, 0, 0, 0.8f); g_flat(0);
    for (k = 0; k < (w > 16 ? 3 : 0); k++) {
        V2 *h = g_pts(n);
        f32 u = 0.18f + 0.3f * (f32)k + g_r() * 0.06f;
        for (i = 0; i < n; i++) { h[i].x = mixf(q[i].x, q[n * 2 - 1 - i].x, u); h[i].y = mixf(q[i].y, q[n * 2 - 1 - i].y, u); }
        for (i = 0; i + 1 < n; i++) { f32 a = 0.1f + absf(g_r()) * 0.4f, b = minf(1, a + 0.25f + absf(g_r()) * 0.3f); g_cap(mixf(h[i].x, h[i + 1].x, a), mixf(h[i].y, h[i + 1].y, a), mixf(h[i].x, h[i + 1].x, b), mixf(h[i].y, h[i + 1].y, b), 0.55f, bg); }
    }
}
static void band2(f32 x0, f32 y0, f32 x1, f32 y1, f32 w, uint32_t c, uint32_t bg)
{
    V2 p[2];
    f32 l, dx = x1 - x0, dy = y1 - y0;
    int k;
    p[0].x = x0; p[0].y = y0; p[1].x = x1; p[1].y = y1;
    band(p, 2, w, c, bg);
    if (w > 16) return;                              /* a short one: hairs that stand out at its ends */
    l = rsqrtf(dx * dx + dy * dy + 0.01f); dx *= l; dy *= l;
    for (k = -1; k < 2; k++) { f32 o = (f32)k * w * 0.34f, a = 1.5f + absf(g_r()) * 3.5f, b = 1.5f + absf(g_r()) * 3.5f; g_cap(x0 - dy * o - dx * a, y0 + dx * o - dy * a, x1 - dy * o + dx * b, y1 + dx * o + dy * b, w * 0.16f, c); }
}
/* ---- wild grounds: they turn, burst and jump with the notes ---- */
enum { W_RAYS, W_SHOCK, W_ZIG, W_CHECK, W_SPIRAL, W_BOLTS, W_DOTS, W_TUNNEL, W_BARS, W_SPLAT };
typedef struct { uint8_t k; uint32_t c[3]; } Wild;
static void wild(const Wild *w, f32 t, f32 h, f32 cx, f32 cy)
{
    const uint32_t a = w->c[0], b = w->c[1], c = w->c[2];
    f32 bt = vw.play ? vw.pos / 4 : t * 1.6f, sp = wspin + t * 0.25f;
    int i, k, j;
    g_fill(a);
    g_flat(1);
    switch (w->k) {
    case W_RAYS:
        for (i = 0; i < 13; i++) {
            f32 q = (f32)i / 13 * TAU + sp, e = 0.13f + 0.07f * sinr(t * 3 + (f32)i * 2) + h * 0.07f;
            Po p; p.n = 3; p.p = g_pts(3);
            p.p[0].x = cx; p.p[0].y = cy; p.p[1].x = cx + cosr(q - e) * 290; p.p[1].y = cy + sinr(q - e) * 290; p.p[2].x = cx + cosr(q + e) * 290; p.p[2].y = cy + sinr(q + e) * 290;
            paint(p, i % 3 ? b : c, 0, 0, 1.6f);
        }
        break;
    case W_SHOCK: {                                  /* rings that run outwards; a note throws them */
        f32 u = fr(bt * 0.5f + h * 0.35f);
        for (i = 8; i >= 0; i--) {
            f32 r = ((f32)i + u) * 26 * (1 + h * 0.12f);
            Po p = ell(cx, cy, r, r * 0.94f, 20);
            for (j = 0; j < p.n; j += 2) { p.p[j].x += (p.p[j].x - cx) * (0.07f + h * 0.13f); p.p[j].y += (p.p[j].y - cy) * (0.07f + h * 0.13f); }
            k = imod(i - ifloor(bt * 0.5f + h * 0.35f), 3);
            paint(p, k == 0 ? a : k == 1 ? b : c, 0, 0, 1.4f);
        }
        break; }
    case W_ZIG: {
        f32 d = fmodp(bt * 26, 104);
        for (i = -2; i < 6; i++) { V2 p[8]; for (k = 0; k < 8; k++) { p[k].x = (f32)k * 44 - 40; p[k].y = (f32)i * 52 + d - 20 + (k & 1 ? 34 + h * 26 : -h * 14); } band(p, 8, 24, i & 1 ? b : c, a); }
        g_flat(1);
        break; }
    case W_CHECK:
        for (j = 0; j < 8; j++) for (i = 0; i < 8; i++) if ((i + j + ifloor(bt)) & 1) {
            Po p; p.n = 4; p.p = g_pts(4);
            for (k = 0; k < 4; k++) { f32 x = (f32)(i + (k == 1 || k == 2)) * 32 - 8, y = (f32)(j + (k > 1)) * 32 - 8, z = 7 + h * 9; p.p[k].x = x + sinr(y * 0.035f + t * 2.6f) * z; p.p[k].y = y + sinr(x * 0.04f + t * 2.1f) * z; }
            paint(p, (i * 3 + j) % 5 ? b : c, 0, 0, 0.4f);
        }
        break;
    case W_SPIRAL:
        for (i = 0; i < 4; i++) {
            Po p; p.n = 26; p.p = g_pts(26);
            for (k = 0; k < 13; k++) for (j = 0; j < 2; j++) { f32 r = (f32)k * 17, q = (f32)i / 4 * TAU + sp * 1.8f + (f32)k * (0.30f + h * 0.10f) + (j ? 0.62f : 0); V2 *z = &p.p[j ? 25 - k : k]; z->x = cx + cosr(q) * r; z->y = cy + sinr(q) * r; }
            paint(p, i & 1 ? b : c, 0, 0, 0.9f);
        }
        break;
    case W_BOLTS:
        for (i = 0; i < 6; i++) {
            V2 p[7];
            int s = i * 31 + (vw.nh + i) / 2 * 7;
            f32 x = (f32)i * 46 + H0(s) * 30 - 8;
            for (k = 0; k < 7; k++) { p[k].x = x; p[k].y = (f32)k * 42 - 8; x += (H0(s + k * 3 + 1) - 0.5f) * 74; }
            band(p, 7, 13 + h * 12, i & 1 ? c : b, a);
            if (h > 0.3f) { for (k = 0; k < 6; k++) g_cap(p[k].x, p[k].y, p[k + 1].x, p[k + 1].y, 1.6f, WHITE); }
        }
        g_flat(1);
        break;
    case W_DOTS:
        for (j = 0; j < 9; j++) for (i = 0; i < 9; i++) { f32 x = (f32)i * 30 + (j & 1 ? 15.0f : 0.0f) - 4, y = (f32)j * 27 + 4, d = sqrtfx((x - cx) * (x - cx) + (y - cy) * (y - cy)), r = 9 + 7 * sinr(d * 0.05f - bt * PI) + h * 5; if (r > 1.5f) g_cap(x, y, x, y, r, (i + j * 2) % 5 ? b : c); }
        break;
    case W_TUNNEL: {
        f32 u = fr(bt * 0.5f);
        for (i = 6; i >= 0; i--) {
            f32 z = ((f32)i + u), r = 6 + z * z * 5.4f + z * 9, q = sp * 2 + z * 0.28f + h * 0.3f;
            Po p; p.n = 4; p.p = g_pts(4);
            for (k = 0; k < 4; k++) { p.p[k].x = cx + cosr(q + (f32)k * PI / 2) * r; p.p[k].y = cy + sinr(q + (f32)k * PI / 2) * r; }
            k = imod(i - ifloor(bt * 0.5f), 3);
            paint(p, k == 0 ? a : k == 1 ? b : c, 0, 0, 1.6f);
        }
        break; }
    case W_BARS:
        for (i = 0; i < 12; i++) {
            f32 v = absf(sinr(bt * PI * (0.5f + H0(i + 5) * 1.5f) + (f32)i * 1.9f)), y = 60 + v * 130 + h * 40;
            band2((f32)i * 21 + 5, -6, (f32)i * 21 + 5, y, 15, i & 1 ? b : c, a); band2((f32)i * 21 + 5, 246, (f32)i * 21 + 5, y + 26 + (1 - v) * 20, 15, i & 1 ? c : b, a);
        }
        g_flat(1);
        break;
    default:                                         /* paint thrown at it, elsewhere with every note */
        for (i = 0; i < 9; i++) {
            int s = (vw.nh + i) / 3 * 17 + i * 41;
            f32 x = H0(s) * 250, y = H0(s + 5) * 220, r = 16 + H0(s + 9) * 26 + h * 8;
            Po p = ell(x, y, r, r, 14);
            for (k = 0; k < 14; k++) { f32 z = 0.65f + H0(s + k * 7) * 0.8f; p.p[k].x = x + (p.p[k].x - x) * z; p.p[k].y = y + (p.p[k].y - y) * z; }
            paint(p, i & 1 ? b : c, 0, 0, 1.2f);
            for (k = 0; k < 4; k++) { f32 q = H0(s + k * 13 + 2) * TAU, d = r * (1.3f + H0(s + k) * 1.4f); g_cap(x + cosr(q) * d, y + sinr(q) * d, x + cosr(q) * (d + 5), y + sinr(q) * (d + 5), 2 + H0(s + k * 3) * 4, i & 1 ? b : c); }
        }
        break;
    }
    g_flat(0);
}

static const Wild UW[8] = {
    {W_SHOCK, {0x000000, 0x0A3CDC, 0x7800DC}}, {W_RAYS, {0x000000, 0xFF14A0, 0x5A00C8}}, {W_SPIRAL, {0x000000, 0x00963C, 0xFF14A0}}, {W_TUNNEL, {0x96146E, 0xFF5A00, 0x3C00A0}},
    {W_SPLAT, {0x000000, 0xFF1A1A, 0xFFC800}}, {W_DOTS, {0x000000, 0x6A00E0, 0x00B478}}, {W_SHOCK, {0xE81428, 0x7800C8, 0xFFE600}}, {W_BOLTS, {0xA01EC8, 0x3C0096, 0x00F0FF}}};
static const Wild HW[8] = {
    {W_SPIRAL, {0x000000, 0x5A00C8, 0x0A8CFF}}, {W_CHECK, {0x0A5A46, 0x00C878, 0xFFE600}}, {W_SPLAT, {0x000000, 0xFF14A0, 0xFFC800}}, {W_RAYS, {0xFFC400, 0x00C8DC, 0xFFFFFF}},
    {W_SHOCK, {0x28288C, 0x00B4DC, 0xFF14A0}}, {W_TUNNEL, {0x000000, 0x00B45A, 0xFFE600}}, {W_DOTS, {0xC81E1E, 0x5000A0, 0x00C8FF}}, {W_BOLTS, {0x000000, 0xFF14A0, 0x0A50FF}}};
static const Wild SW[8] = {
    {W_BARS, {0x000000, 0x6A00E0, 0x00A0B4}}, {W_CHECK, {0x0A3CB4, 0x0A8CFF, 0x00F0FF}}, {W_BOLTS, {0x000000, 0x00B45A, 0xFF1464}}, {W_RAYS, {0xFFE000, 0xFF3CA6, 0xFFFFFF}},
    {W_SPIRAL, {0x000000, 0x0050DC, 0x00DCC8}}, {W_SHOCK, {0x6E14A0, 0xFF1464, 0x0A50FF}}, {W_TUNNEL, {0x000000, 0x6A00E0, 0xFF14A0}}, {W_ZIG, {0xFF1E32, 0xFFE600, 0x000000}}};
static const Wild VW[8] = {
    {W_RAYS, {0x000000, 0xFF14A0, 0xFFC400}}, {W_DOTS, {0xFF5078, 0xFFE600, 0x7800C8}}, {W_CHECK, {0x000000, 0xFF14A0, 0x5A00C8}}, {W_ZIG, {0x5A00B4, 0xFF5A00, 0x000000}},
    {W_SPIRAL, {0x3C1E78, 0x00C8DC, 0xFF5A00}}, {W_BOLTS, {0xFFC800, 0x0A50FF, 0x00C8DC}}, {W_SHOCK, {0x000000, 0x0A50FF, 0x00B4FF}}, {W_TUNNEL, {0x000000, 0x0050DC, 0xFFE600}}};
static const Wild OW[8] = {
    {W_DOTS, {0x000000, 0x1E1E96, 0xFF1464}}, {W_RAYS, {0x1E46C8, 0xFF3CA6, 0x00C8FF}}, {W_SHOCK, {0xFFD000, 0xE8141E, 0x1432D2}}, {W_BOLTS, {0x3C00A0, 0xFF14A0, 0x00DCC8}},
    {W_SPIRAL, {0x000000, 0xFF14A0, 0x00A0B4}}, {W_ZIG, {0xA0003C, 0x00C8DC, 0xFFB400}}, {W_TUNNEL, {0x007864, 0xC8FF14, 0xFF14A0}}, {W_CHECK, {0x000000, 0x3C50FF, 0x0FB060}}};

/* grounds with a broad brush, after Owi Mahn's painting of the dragon before crosses: orange, blue and pink on black;
 * teeth, pluses and crosses that turn on the beat */
#define OR 0xFF820A
#define BL 0x0A9CFF
#define PK 0xFF00E6
#define DB 0x0A14DC
static void bru(f32 x0, f32 y0, f32 x1, f32 y1, f32 w, uint32_t c)     /* one pull, its hairs along it and out at its ends */
{
    f32 dx = x1 - x0, dy = y1 - y0, l = rsqrtf(dx * dx + dy * dy + 0.01f);
    V2 p[4];
    int k;
    dx *= l; dy *= l;
    p[0].x = x0 - dy * w * 0.5f; p[0].y = y0 + dx * w * 0.5f; p[1].x = x1 - dy * w * 0.5f; p[1].y = y1 + dx * w * 0.5f; p[2].x = x1 + dy * w * 0.5f; p[2].y = y1 - dx * w * 0.5f; p[3].x = x0 + dy * w * 0.5f; p[3].y = y0 - dx * w * 0.5f;
    g_dir(atan2x(dy, dx)); g_full(1); g_flat(w < 14); g_paint(p, 4, c, 0, 0, 1.0f); g_flat(0); g_full(0);
    for (k = -2; k < 3; k++) { f32 o = (f32)k * w * 0.21f, a = 1 + absf(g_r()) * w * 0.22f, b = 1 + absf(g_r()) * w * 0.22f; g_cap(x0 - dy * o, y0 + dx * o, x0 - dy * o - dx * a, y0 + dx * o - dy * a, w * 0.10f, c); g_cap(x1 - dy * o, y1 + dx * o, x1 - dy * o + dx * b, y1 + dx * o + dy * b, w * 0.10f, c); }
}
static void crs(f32 x, f32 y, f32 r, f32 a, f32 w, uint32_t c)         /* a cross; a 0: a plus, 0.78: an x */
{
    f32 u = cosr(a) * r, v = sinr(a) * r;
    bru(x - u, y - v, x + u, y + v, w, c); bru(x + v, y - u, x - v, y + u, w, c);
}
static void teeth(f32 y, f32 d, f32 st, f32 am, f32 w, uint32_t c)     /* a row of teeth right across */
{
    f32 x = -st * 2 + fmodp(d, st * 2);
    int i;
    for (i = 0; x < 250; i++, x += st) bru(x, y + (i & 1 ? am : -am), x + st, y + (i & 1 ? -am : am), w, c);
}
static void brushed(int n, f32 t, f32 h)
{
    f32 bt = vw.play ? vw.pos / 4 : t * 1.6f, d;
    int b = ifloor(bt), i, j;
    g_flat(0);
    switch (n) {
    case 0:                                          /* SUB ACID FUZZ: pink teeth, blue crosses between them */
        g_fill(BLACK);
        for (j = 0; j < 4; j++) teeth(6 + (f32)j * 72, (j & 1 ? -bt : bt) * 16, 36, 17 + h * 9, 21, j & 1 ? OR : PK);
        for (j = 0; j < 3; j++) for (i = 0; i < 5; i++) crs((f32)i * 56 + (j & 1 ? 4.0f : 30.0f), 42 + (f32)j * 72, 11 + h * 5, 0.78f + (f32)((i + j + b) & 1) * 0.35f, 10, BL);
        break;
    case 1:                                          /* HAUS DUB: great pluses on blue */
        g_fill(DB);
        for (j = 0; j < 4; j++) for (i = 0; i < 4; i++) crs((f32)i * 74 + (j & 1 ? 37.0f : 0.0f), (f32)j * 66 + 8, 25 + h * 7, (i + j) & 1 ? sinr(bt * PI * 0.5f) * 0.15f : (f32)(b & 1) * 0.2f - 0.1f, 17, (i + j) & 1 ? PK : BL);
        for (j = 0; j < 4; j++) for (i = 0; i < 4; i++) crs((f32)i * 74 + (j & 1 ? 0.0f : 37.0f), (f32)j * 66 + 10, 9 + h * 5, 0.78f, 8, i & 1 ? WHITE : OR);
        break;
    case 2:                                          /* SAW SUPER: three great rows of teeth, the saw's own */
        g_fill(BLACK);
        for (j = 0; j < 4; j++) { f32 st = 48, x = -96 + fmodp((j & 1 ? -bt : bt) * 24, 96), y = (f32)j * 62 + 40; for (; x < 250; x += st) { V2 p[3]; p[0].x = x; p[0].y = y; p[1].x = x + st; p[1].y = y; p[2].x = x + 8; p[2].y = y - 44 - h * 14; g_flat(1); g_paint(p, 3, j & 1 ? BL : OR, 0, 0, 1.4f); g_flat(0); } }
        for (i = 0; i < 9; i++) crs(H0(i * 3 + 2) * 230 + 5, H0(i * 5 + 7) * 205 + 5, 11 + h * 6, (f32)((i + b) % 3) * 0.26f, 10, PK);
        break;
    case 3:                                          /* SAW TRANCE: a net of blue on pink, black crosses in it */
        g_fill(PK);
        d = fmodp(bt * 8, 84);
        for (i = -3; i < 5; i++) { f32 x = (f32)i * 84 - 20; bru(x + d, -14, x + d + 254, 240, 19, BL); bru(x + 254 - d, -14, x - d, 240, 19, BL); }
        for (j = 0; j < 5; j++) for (i = 0; i < 4; i++) crs((f32)i * 72 + (j & 1 ? 40.0f : 6.0f), (f32)j * 50 + 12, 12 + h * 5, 0.78f + (f32)((i + j + b) & 1) * 0.78f, 11, BLACK);
        break;
    case 4:                                          /* SAW HOOVER: arrowheads of three colours, one after another */
        g_fill(BLACK);
        d = fmodp(bt * 22, 126);
        for (i = -4; i < 7; i++) { f32 x = (f32)i * 42 + d - 10; uint32_t c = imod(i, 3) == 0 ? OR : imod(i, 3) == 1 ? PK : DB; for (j = 0; j < 4; j++) bru(x + (j & 1 ? 40 + h * 14 : 0), (f32)j * 62 - 6, x + (j & 1 ? 0 : 40 + h * 14), (f32)j * 62 + 56, 22, c); }
        for (i = 0; i < 7; i++) crs(H0(i * 7 + 1) * 230 + 5, (f32)i * 33 + 10, 11 + h * 5, (f32)((i + b) & 1) * 0.78f, 9, BL);
        break;
    case 5:                                          /* VOX TALK: orange, with rows of short strokes and pluses */
        g_fill(OR);
        for (j = 0; j < 5; j++) for (i = 0; i < 10; i++) { int e = i * 7 + j * 23; f32 x = (f32)i * 27 + H0(e) * 12 - 4, y = (f32)j * 52 - 8 + sinr(bt * PI + (f32)i) * (3 + h * 8), l = 18 + H0(e + 1) * 20; if (H0(e + 2) < 0.24f) continue; if (H0(e + 3) < 0.34f) crs(x, y + 18, 13 + h * 5, (f32)((i + j + b) & 1) * 0.78f, 11, BLACK); else bru(x, y, x + 2, y + l, 13, H0(e + 4) < 0.55f ? BL : PK); }
        break;
    case 6:                                          /* ORIG, four of them. SYN BASS 1: one enormous cross and small ones */
        g_fill(BLACK);
        crs(120, 112, 170, 0.78f + sinr(bt * PI * 0.25f) * 0.12f, 50 + h * 12, OR); crs(120, 112, 150, sinr(bt * PI * 0.25f) * 0.12f, 20 + h * 8, PK);
        for (i = 0; i < 14; i++) crs(120 + cosr((f32)i * TAU / 14 + 0.22f) * (i & 1 ? 112.0f : 82.0f), 112 + sinr((f32)i * TAU / 14 + 0.22f) * (i & 1 ? 104.0f : 78.0f), 10 + h * 5, 0.78f + (f32)((i + b) & 1) * 0.35f, 10, BL);
        break;
    case 7:                                          /* SYN BASS 2: teeth standing up */
        g_fill(DB);
        for (i = 0; i < 6; i++) { f32 x = (f32)i * 50 - 6; for (j = -1; j < 6; j++) { f32 y = (f32)j * 48 + fmodp((i & 1 ? -bt : bt) * 16, 96) - 48, a = 13 + h * 8; bru(x + (j & 1 ? a : -a), y, x + (j & 1 ? -a : a), y + 48, 20, i & 1 ? PK : OR); } }
        for (i = 0; i < 10; i++) crs((f32)(i % 5) * 50 + 19, (i / 5 ? 164.0f : 52.0f) + (i & 1 ? 20.0f : 0.0f), 10 + h * 5, (f32)((i + b) & 1) * 0.2f, 9, BLACK);
        break;
    case 8:                                          /* SYN BASS 8: black teeth biting into orange from both sides */
        g_fill(OR);
        for (j = 0; j < 2; j++) for (i = -1; i < 6; i++) { V2 p[3]; f32 x = (f32)i * 50 + (j ? 25.0f : 0.0f) + sinr(bt * PI * 0.5f) * 12, l = 72 + (f32)((i + 2) % 2) * 22 + h * 26; p[0].x = x; p[0].y = j ? 230 : -6; p[1].x = x + 50; p[1].y = p[0].y; p[2].x = x + 25; p[2].y = j ? 230 - l : -6 + l; g_paint(p, 3, BLACK, 0, 0, 1.4f); }
        for (i = 0; i < 12; i++) crs((f32)(i % 6) * 48 + 2 + (i / 6 ? 24.0f : 0.0f), i / 6 ? 206.0f : 20.0f, 12 + h * 5, 0.78f + (f32)((i + b) & 1) * 0.3f, 10, i & 1 ? PK : BL);
        break;
    case 10:                                         /* BOOM GARAGE: lightning aslant, in three colours */
        g_fill(BLACK);
        d = fmodp(bt * 14, 168);
        for (i = -3; i < 5; i++) { f32 x = (f32)i * 56 + d - 60, y = -30; uint32_t c = imod(i, 3) == 0 ? BL : imod(i, 3) == 1 ? OR : DB; for (j = 0; j < 6; j++) { f32 X = x + (j & 1 ? -26 - h * 10 : 58 + h * 10), Y = y + 48; bru(x, y, X, Y, 24, c); x = X; y = Y; } }
        for (i = 0; i < 8; i++) crs(H0(i * 11 + 3) * 230 + 5, (f32)i * 28 + 12, 10 + h * 6, 0.78f + (f32)((i + b) & 1) * 0.4f, 9, WHITE);
        break;
    case 11:                                         /* HAUS ORGAN: black teeth on pink, pluses between them */
        g_fill(PK);
        for (j = 0; j < 4; j++) for (i = -1; i < 7; i++) { V2 p[3]; f32 x = (f32)i * 46 + sinr(bt * PI * 0.5f + (f32)j * 1.5f) * 14 + (j & 1 ? 23.0f : 0.0f), y = (f32)j * 64 + 52; p[0].x = x; p[0].y = y; p[1].x = x + 40; p[1].y = y; p[2].x = x + 20; p[2].y = y - 34 - h * 16; g_flat(1); g_paint(p, 3, BLACK, 0, 0, 1.4f); g_flat(0); }
        for (j = 0; j < 4; j++) for (i = 0; i < 6; i++) crs((f32)i * 46 + (j & 1 ? 20.0f : 43.0f), (f32)j * 64 + 26, 12 + h * 5, (f32)((i + j + b) & 1) * 0.78f, 11, j & 1 ? OR : BL);
        break;
    case 12:                                         /* VOX CHOP: a zigzag cut in pieces */
        g_fill(BLACK);
        for (j = 0; j < 5; j++) for (i = -1; i < 5; i++) { f32 e = j & 1 ? -1.0f : 1.0f, x = (f32)i * 62 + fmodp(e * bt * 20, 62) + 10, y = (f32)j * 50 + 12, z = 17 + h * 7; uint32_t c = (i + j + 2) % 3 == 0 ? PK : (i + j + 2) % 3 == 1 ? OR : DB; bru(x - e * 14, y - z, x + e * 14, y, 17, c); bru(x + e * 14, y, x - e * 14, y + z, 17, c); }
        for (i = 0; i < 9; i++) crs((f32)(i % 3) * 84 + 34, (f32)(i / 3) * 78 + 38, 10 + h * 5, (f32)((i + b) & 1) * 0.78f, 9, BL);
        break;
    default:                                         /* MONO M: strokes aslant, crosses and pluses in turn */
        g_fill(BL);
        d = fmodp(bt * 12, 88);
        for (i = -4; i < 5; i++) { bru((f32)i * 88 + d, 250, (f32)i * 88 + d + 170, -20, 26, DB); }
        for (j = 0; j < 5; j++) for (i = 0; i < 5; i++) crs((f32)i * 54 + (j & 1 ? 27.0f : 0.0f), (f32)j * 52 + 6, 14 + h * 5, (i + j + b) & 1 ? 0.78f : 0, 12, (i + j) & 1 ? OR : PK);
        break;
    }
}

/* BOOM, the horned one, gone mad: the kick throws the whole beast about, the head flies up, the horns flap, the eyes start
 * out of their holes and the tongue whips behind the teeth */
static const Wild BW[8] = {
    {W_RAYS, {0x000000, 0x6A00E0, 0xFF1464}}, {W_SHOCK, {0xFFE600, 0xFF3CA6, 0x00C8FF}}, {W_ZIG, {0x0A50FF, 0x00DCFF, 0x000000}}, {W_CHECK, {0x000000, 0x00B4DC, 0x7DFF00}},
    {W_SPLAT, {0x3214B4, 0x00E6A0, 0xFF14A0}}, {W_SPIRAL, {0xFF1464, 0x5A00C8, 0x000000}}, {W_BOLTS, {0x000000, 0xFFE600, 0x0A50FF}}, {W_TUNNEL, {0x00B4A0, 0x0A50FF, 0xFFE600}}};
static f32 b_up, b_sw, b_a, b_x, b_y, b_j;
static Po lurch(Po p) { int i; f32 c = cosr(b_a), s = sinr(b_a); for (i = 0; i < p.n; i++) { f32 x = p.p[i].x - 110, y = p.p[i].y - 245; p.p[i].x = 110 + x * c - y * s + b_x; p.p[i].y = 245 + x * s + y * c + b_y; } return p; }
#define bf(p) lurch(map(p, 0.29f, 0.29f, 6, 13))
#define bj(p) lurch(map(p, 0.29f, 0.29f, 6, 13 + b_j))
static Po bh(Po p) { return lurch(map(turn(p, 320, 330, b_sw), 0.29f, 0.29f, 6, 13 + b_up)); }
static void fig_boom(f32 t, f32 h, f32 sw)
{
    static const char *const BODY = "105,330 515,300 560,300 605,315 660,330 672,375 662,420 740,428 758,470 750,520 730,550 790,600 775,650 735,695 765,730 785,800 48,800 52,745 78,680 100,575";
    static const char *const HORN[2] = {"50,90 150,80 302,92 306,162 252,192 250,130 110,112", "728,92 600,82 540,72 470,76 468,125 455,168 515,176 520,130 600,115"};
    int i, sd = vw.nh & 1 ? 1 : -1;
    uint32_t col = C0;
    f32 beat = vw.play ? vw.pos / 4 : t * 0.7f, hh = h * h, bob = sinr(beat * PI);
    Po head, tg, lo, hi, p;
    if ((T->snd[0] & 7) == 3) brushed(10, t, h); else wild(&BW[T->snd[0] & 7], t, h, 120, 110);
    b_a = (f32)sd * hh * 0.13f + bob * 0.035f; b_x = (f32)sd * hh * 15 + g_r() * hh * 4; b_y = -h * 6 + g_r() * hh * 4;
    b_up = -h * 25 + bob * 2; b_sw = -(f32)sd * h * 0.17f + sw * 0.03f; b_j = hh * 9;
    splashes();
    if (h > 0.2f) for (i = 2; i > 0; i--) {          /* where it was a moment ago */
        f32 a = b_a, x = b_x; b_a = a - (f32)(sd * i) * h * 0.10f; b_x = x - (f32)(sd * i) * h * 16;
        pen(bf(P(BODY)), 1, 3.2f, i == 1 ? C3 : C2, 1.5f);
        b_a = a; b_x = x;
    }
    p = bf(P(BODY)); pen(p, 1, 11, BLACK, 0.5f);
    F(p, col, 0.6f);
    film(bf(P("610,560 728,556 788,600 773,650 733,695 660,680 590,625")), col);
    film(bf(P("60,745 80,690 250,680 330,800 48,800")), col);
    line(bf(P("603,316 660,330 672,375 662,420 740,428 758,470 750,520 730,550 790,600 775,650 735,695 765,730 785,800")), 4.2f);
    line(bf(P("100,575 98,612 78,680 52,745 48,800")), 4.2f);
    head = bh(P("105,318 100,252 128,208 165,203 190,232 194,282 250,292 380,250 515,245 560,250 592,266 606,318"));
    blk(cat(bh(P("100,318 520,318")), bj(P("530,580 100,578"))), 0.4f);
    pen(head, 1, 10, BLACK, 0.4f);
    F(head, col, 0.1f);
    line(part(head, 0, 7), 4);
    line(part(head, 8, 4), 4);
    for (i = 0; i < 2; i++) {                        /* the horns flap */
        f32 a = (i ? -1.0f : 1.0f) * (0.34f * h + 0.07f * sinr(t * 6 + (f32)i * 2));
        p = bh(turn(P(HORN[i]), i ? 490 : 280, 150, a));
        pen(p, 1, 9, BLACK, 0.4f);
        F(p, C2 == WHITE ? C3 : C2, 1.4f + a);
        loop(p, 3.4f);
    }
    tg.n = 15; tg.p = g_pts(15);
    for (i = 0; i <= 14; i++) { f32 u = 1 - (f32)i / 14; tg.p[i].x = 516 - u * (472 + h * 60); tg.p[i].y = 465 + sinr((f32)i * 1.15f - t * 11) * (22 + hh * 62) * (0.35f + u) - (i < 2 ? 14.0f : 0.0f); }
    lo = zig(104, 580, 526, 578, 6, -165 - h * 16); hi = zig(104, 320, 520, 320, 7, 185 + h * 12);
    pen(bf(tg), 0, 7 + h * 3, C3, 0.6f);
    for (i = 0; i < 6; i++) { lo.p[i * 2 + 1].x += sinr(t * 13 + (f32)i * 2.1f) * h * 16; p = bj(part(lo, i * 2, 3)); paint(p, WHITE, 0, 0, 0.7f); pen(p, 1, 1.6f, BLACK, 0.6f); }
    for (i = 0; i < 7; i++) { hi.p[i * 2 + 1].x += sinr(t * 12 + (f32)i * 1.7f) * h * 18; p = bh(part(hi, i * 2, 3)); paint(p, WHITE, 0, 0, 0.7f); pen(p, 1, 1.8f, BLACK, 0.6f); }
    line(bj(P("98,580 300,590 530,574")), 3.6f);
    line(bh(P("100,320 300,324 522,318")), 3.6f);
    p = bh(P("310,238 448,228"));
    for (i = 0; i < 2; i++) {                        /* the eyes: out on a stalk, rolling */
        f32 r = (i ? 18 : 19) * (1 + h * 0.42f), x = p.p[i].x + (i ? 1.0f : -1.0f) * h * 7, y = p.p[i].y - h * 9, q = t * 9 + (f32)i * 2;
        if (h > 0.12f) g_line(p.p[i].x, p.p[i].y, x, y + r * 0.6f, 6, WHITE, 0.6f);
        iris(x, y, r, h > 0.12f ? cosr(q) * r * 0.3f : sinr(t + (f32)i) * 3, 0.62f, i ? C3 : C4, 4.4f + h * 2, 0.3f, WHITE, 1.6f);
    }
    pen(bh(ell(132, 240, 10 + h * 9, 16 + h * 12, 8)), 1, 1.8f, WHITE, 0.3f);
    pen(bh(ell(162, 246, 10 + h * 9, 16 + h * 12, 8)), 1, 1.8f, WHITE, 0.3f);
    if (h > 0.35f) for (i = 0; i < 5; i++) { f32 q = -PI + 0.3f + (f32)i * 0.6f, r = 34 + (1 - h) * 60; g_cap(120 + b_x + cosr(q) * r * 1.5f, 62 + sinr(q) * r, 120 + b_x + cosr(q) * (r + 16) * 1.5f, 62 + sinr(q) * (r + 16), 2.2f, WHITE); }
}

/* TSS, the bird with eyes for feathers: every hat opens another. While it plays the wheel of eyes turns and whips, the
 * stalks wave, the head bobs; the beak is small, in the world's colour */
static f32 bx, by, bnod;
#define HX (485 + bx)
#define HY (405 + by)
static Po mv(Po p) { return map(turn(map(p, 1, 1, bx, by), HX, HY, bnod), 0.29f, 0.29f, 4, 15); }
static Po small(Po p) { return map(p, 0.68f, 0.68f, 446 * 0.32f, 480 * 0.32f); }     /* the beak, about its root */
static void fig_tss(f32 t, f32 h)
{
    static const int16_t E[14][3] = {{120, 182, 66}, {275, 80, 58}, {442, 50, 52}, {602, 66, 60}, {727, 165, 60}, {278, 250, 42}, {412, 188, 42}, {583, 208, 50}, {677, 325, 42}, {768, 292, 34}, {758, 402, 42}, {678, 477, 46}, {736, 556, 36}, {607, 577, 48}};
    const f32 ox = 4, oy = 15;
    f32 bk = vw.bk + 0.03f + 0.025f * sinr(t * 1.5f), up = bk * 0.46f, dn = -bk * 0.6f, go = vw.play ? 1.0f : 0.25f, beat = vw.play ? vw.pos / 4 : t * 0.5f, hh = h * h, sdn = vw.nh & 1 ? 1.0f : -1.0f;
    uint32_t bc = C4 == WHITE ? C3 : C4;
    V2 e[14], z[8];
    Po hp, ub, lb, m, q;
    int i, j;
    g_fill(WE[1][T->snd[TSS] & 7][0]);
    /* rings leave the head with the hats */
    for (i = 3; i >= 0; i--) { f32 u = ((f32)i + fr(beat * 2)) / 4; pen(ell(HX * 0.29f + ox, HY * 0.29f + oy, 30 + u * 150, 30 + u * 140, 18), 1, (1 - u) * (4 + h * 9) + 1.2f, i & 1 ? C3 : C2, 2 + h * 3); }
    splashes();
    bnod = bk * 0.09f * sdn + sinr(beat * PI) * 0.05f * go; bx = -bk * 12 + sinr(beat * PI * 0.5f) * 20 * go; by = bk * 10 - absf(sinr(beat * PI)) * 26 * go;
    for (i = 0; i < 14; i++) {
        f32 a, r, w = sinr(t * 7 + (f32)i * 1.3f) * (0.03f * go + h * 0.10f), dx = E[i][0] - 485, dy = E[i][1] - 405, l, c, s;
        r = 1 + (H0(i + vw.nh * 3) - 0.35f) * hh * 0.42f + sinr(beat * TAU + (f32)i * 0.9f) * 0.06f * go;
        a = w + sinr(beat * PI * 0.5f) * 0.20f * go + sdn * hh * 0.09f; c = cosr(a) * r; s = sinr(a) * r;
        e[i].x = HX + dx * c - dy * s; e[i].y = HY + dx * s + dy * c;
        a = atan2x(e[i].y - HY, e[i].x - HX); c = cosr(a); s = sinr(a); l = sqrtfx((e[i].x - HX) * (e[i].x - HX) + (e[i].y - HY) * (e[i].y - HY));
        for (j = 0; j < 8; j++) { f32 u = (f32)j / 7, k = mixf(80, l, u), y = sinr(u * 7 - t * 12 + (f32)i) * sinr(u * PI) * (10 * go + h * 46); z[j].x = (HX + c * k - s * y) * 0.29f + ox; z[j].y = (HY + s * k + c * y) * 0.29f + oy; }
        for (j = 0; j < 7; j++) g_cap(z[j].x, z[j].y, z[j + 1].x, z[j + 1].y, 2.5f, BLACK);
        for (j = 0; j < 7; j++) g_cap(z[j].x, z[j].y, z[j + 1].x, z[j + 1].y, 1.2f, WHITE);
    }
    q = f(P("432,530 436,650 380,690 250,735 215,810 760,810 690,745 600,682 512,656 500,525"));
    for (i = 0; i < q.n; i++) if (q.p[i].y < 195) q.p[i].x += bx * 0.29f * (195 - q.p[i].y) / 28;
    pen(q, 1, 9, BLACK, 0.4f); F(q, C0, -0.6f);
    film(f(P("470,600 502,590 512,656 600,690 690,760 470,760")), C0);
    line(part(q, 0, 5), 3.8f);
    line(part(q, 5, 5), 3.8f);
    hp = f(ell(HX, HY, 84 + h * 12, 88 - h * 6, 14));
    pen(hp, 1, 9, BLACK, 0.3f); F(hp, C0, 1.2f);
    loop(hp, 3.8f);
#define U(p) mv(small(turn(p, 452, 470, up)))
#define D(p) mv(small(turn(p, 452, 486, dn)))
    ub = U(P("440,478 432,440 420,395 385,362 250,390 150,440 104,482 112,492 300,480"));
    lb = D(P("440,478 437,525 330,562 200,580 126,556 110,506 300,492"));
    blk(cat(U(P("440,470 150,482")), D(P("150,506 440,500"))), 0);
    if (bk > 0.2f) {                                 /* the tongue cracks like a whip */
        Po a = mv(P("410,490"));
        m.n = 7; m.p = g_pts(7);
        for (i = 0; i < 7; i++) { f32 u = (f32)i / 6; m.p[i].x = a.p->x - u * (36 + bk * 60); m.p[i].y = a.p->y + sinr(u * 8 - t * 26) * u * (6 + bk * 16); }
        pen(m, 0, 4.5f, bc == 0xFF1A1A ? 0x00C8FF : 0xFF1A1A, 0.5f);
    }
    pen(lb, 1, 9, BLACK, 0.3f); g_dir(0.2f); paint(lb, bc, 0, 0, 0.8f); pen(lb, 1, 3.4f, WHITE, 0.7f);
    pen(ub, 1, 9, BLACK, 0.3f); g_dir(-0.35f); paint(ub, bc, 0, 0, 0.8f); film(U(P("385,362 420,395 436,470 330,474 300,384")), bc); pen(ub, 1, 3.4f, WHITE, 0.7f);
    for (i = 0; i < 6; i++) {
        f32 x = 150 + (f32)i * 44, l = 26 - (f32)(i & 1) * 7;
        pen(U(cat(cat(pt(x, 486), pt(x + 13, 486 + l)), pt(x + 26, 485))), 0, 2.2f, WHITE, 0.3f);
        pen(D(cat(cat(pt(x + 16, 500), pt(x + 28, 500 - l)), pt(x + 42, 498))), 0, 2.2f, WHITE, 0.3f);
    }
    hp = f(pt(HX, HY));
    iris(hp.p->x, hp.p->y, 14 + bk * 5, h > 0.15f ? cosr(t * 11) * 4 : -h * 3, 0.62f, C3, 3.4f, 0.9f, bc, 2);
    for (i = 0; i < 14; i++) {
        f32 a = e[i].x * 0.29f + ox, b = e[i].y * 0.29f + oy, R = (f32)E[i][2] * 0.29f, o, w;
        int eb = vw.eb * 5, on = eb % 14 == i || (eb + 9) % 14 == i || (eb + 4) % 14 == i;
        uint32_t ec = on ? C3 : C2;
        o = on ? minf(1, 0.6f + bk) : fr(t * 0.23f + (f32)i * 0.37f) < 0.06f ? 0.05f : i % 3 ? 1.0f : 0.5f;
        if (on) R *= 1 + h * 0.45f;
        w = t * 3 * (i & 1 ? 1.0f : -1.0f) * go + (f32)i;
        for (j = 0; j < 5; j++) { f32 c = cosr(w + (f32)j * TAU / 5), s = sinr(w + (f32)j * TAU / 5), l = R + 5 + h * (on ? 9 : 4); g_cap(a + c * R, b + s * R, a + c * l, b + s * l, 0.95f, WHITE); }
        F(ell(a, b, R, R, 14), ec, w);
        if (i % 4 == 1) film(ell(a, b, R, R, 12), ec);
        loop(ell(a, b, R, R, 12), 2.8f);
        if (o < 0.8f) slit(a, b, R * 0.82f, o, on ? C2 : C3, -1);
        else { pen(ell(a, b, R * 0.52f, R * 0.52f, 10), 1, 2.4f, on ? C2 : C3, 0.7f); g_dot(a + cosr(t * 4 + (f32)i) * h * R * 0.25f, b + sinr(t * 4 + (f32)i) * h * R * 0.25f, R * 0.22f, WHITE); }
    }
}

/* SUB, the grabber: the jaw crashes down, the arm swings right over and snatches, the eyes start out. */
static Po jaw(Po p, f32 j) { int i; for (i = 0; i < p.n; i++) if (p.p[i].y > 480) p.p[i].y += j; return p; }
#define f3(p) lurch(map(p, 0.345f, 0.345f, 0, 9))
static void fig_sub(f32 t, f32 h, f32 sw)
{
    static const char *const BODY = "-20,250 18,290 38,240 70,288 98,238 125,285 240,330 345,345 385,338 388,320 432,312 446,392 100,410 105,600 415,590 420,640 -20,652";
    int s = T->snd[SUB] & 7, i, sd = vw.nh & 1 ? 1 : -1;
    f32 hh = h * h, beat = vw.play ? vw.pos / 4 : t * 0.7f, j = -62 + h * 118, A = sw * 0.05f + sinr(beat * PI) * 0.07f - h * 0.42f, b[3], reach = 1 + hh * 0.10f;
    Po tg, a, p;
    if (s == 7) brushed(0, t, h); else wild(&UW[s], t, h, 150, 120);
    b_a = (f32)sd * hh * 0.09f + sinr(beat * PI) * 0.03f; b_x = hh * 14 + g_r() * hh * 4; b_y = -h * 5 + g_r() * hh * 4;
    for (i = 0; i < 3; i++) b[i] = sinr(t * 7 + (f32)i * 1.3f) * 0.2f + h * 0.62f * ((f32)i - 0.5f);
    splashes();
    if (h > 0.2f) for (i = 2; i > 0; i--) { f32 k = b_a, x = b_x; b_a -= (f32)(sd * i) * h * 0.09f; b_x += (f32)i * h * 15; pen(f3(jaw(P(BODY), j)), 1, 3, i == 1 ? C3 : C2, 1.4f); b_a = k; b_x = x; }
    p = f3(jaw(P(BODY), j)); pen(p, 1, 11, BLACK, 0.4f); F(p, C0, -0.7f);
    film(f3(jaw(P("-10,440 90,440 100,590 -10,620"), j * 0.5f)), C0);
    line(f3(P("-6,248 18,290 38,240 70,288 98,238 124,282")), 4);
    line(f3(P("345,342 385,338 388,320 432,312 446,392 100,410")), 4.2f);
    line(f3(jaw(P("100,410 92,432 105,600 415,590 420,640 0,652"), j)), 4.2f);
    tg.n = 13; tg.p = g_pts(13);
    for (i = 0; i <= 12; i++) { f32 u = (f32)i / 12; tg.p[i].x = 108 + u * (330 + h * 190); tg.p[i].y = 506 + j * 0.55f + sinr((f32)i * 1.05f - t * 11) * (10 + h * 46) * (0.3f + u); }
    tg = f3(tg); pen(tg, 0, 11, BLACK, 0.3f); pen(tg, 0, 8, WHITE, 0.4f); pen(tg, 0, 4.2f, C3 == WHITE ? 0xFF1A1A : C3, 0.4f);
    for (i = 0; i < 2; i++) {                        /* teeth, solid, chattering */
        Po z = i ? jaw(zig(112, 596, 410, 588, 6, -34 - h * 26), j) : zig(106, 412, 440, 398, 6, 66 + h * 20);
        int k;
        for (k = 1; k < z.n; k += 2) z.p[k].x += sinr(t * 14 + (f32)k) * h * 9;
        z = f3(z); g_flat(1); paint(z, WHITE, 0, 0, 0.3f); g_flat(0); pen(z, 0, 1.8f, BLACK, 0.4f);
    }
    for (i = 0; i < 2; i++) {
        f32 r = (i ? 21 : 20) * (1 + h * 0.38f), q = t * 10 + (f32)i * 2;
        p = f3(pt(i ? 292 : 182, (i ? 295 : 305) - h * 34));
        if (h > 0.12f) { Po o = f3(pt(i ? 292 : 182, 335)); g_line(o.p->x, o.p->y, p.p->x, p.p->y, 7, WHITE, 0.5f); }
        if (i) iris(p.p->x, p.p->y, r, h > 0.12f ? cosr(q) * r * 0.28f : 0, 0.6f, WHITE, 3.6f, 0.42f, C4 == WHITE ? C2 : C4, 4);
        else iris(p.p->x, p.p->y, r, h > 0.12f ? cosr(q) * r * 0.28f : 0, 0.76f, C3, 4.6f, 0.44f, WHITE, 3);
    }
    a = cat(P("-60,148 380,145 440,180"), finger(P("505,232 588,228 628,265 622,325 600,325 600,288 568,268 528,275"), 520, 252, 605, 262, 3, 4, b[0] * 0.6f, b[0]));
    a = cat(a, finger(P("528,275 578,290 592,325 560,388 535,375 555,340 545,310 512,290"), 520, 283, 565, 318, 3, 5, b[1] * 0.7f, b[1]));
    a = cat(a, finger(P("512,290 535,335 470,395 452,368 507,325 450,285"), 495, 290, 515, 332, 2, 3, b[2] * 0.6f, b[2]));
    a = cat(a, P("450,250 370,195 -60,198"));
    for (i = 0; i < a.n; i++) a.p[i].x = -60 + (a.p[i].x + 60) * reach;
    a = f3(turn(a, -60, 170, A));
    pen(a, 1, 11, BLACK, 0.4f);
    F(a, C0, 0.3f);
    loop(a, 4);
}

/* HAUS, the toadstool: a keyboard for a mouth, seven eyes */
static void fig_haus(f32 t, f32 h, f32 sw)
{
    static const int16_t D1[13][3] = {{170, 652, 10}, {280, 650, 14}, {355, 633, 9}, {440, 655, 16}, {600, 660, 20}, {225, 694, 25}, {360, 680, 16}, {540, 692, 22}, {168, 736, 14}, {308, 734, 18}, {415, 748, 14}, {490, 740, 18}, {598, 742, 14}};
    static const int16_t D2[17][3] = {{270, 262, 12}, {375, 238, 14}, {520, 262, 14}, {618, 335, 14}, {165, 385, 10}, {648, 400, 10}, {315, 285, 15}, {383, 280, 15}, {470, 297, 19}, {283, 362, 19}, {205, 383, 13}, {558, 335, 15}, {388, 390, 11}, {490, 403, 21}, {192, 450, 13}, {340, 480, 20}, {605, 457, 15}};
    static const int16_t EY[7][2] = {{360, 336}, {470, 352}, {278, 412}, {395, 440}, {578, 402}, {500, 452}, {262, 476}};
    const f32 ox = 5, oy = 12;
    int sd = vw.nh & 1 ? 1 : -1;
    f32 beat = vw.play ? vw.pos / 4 : t * 0.7f, hh = h * h, hop = absf(sinr(beat * PI)) * (vw.play ? 5.0f : 1.5f), ux = 5 + sw * 2 + (f32)sd * hh * 13, uy = 12 - h * 26 - hop, tip = (f32)sd * hh * 0.24f + sinr(beat * PI) * 0.05f;
    uint32_t col = C0;
    int i, l0 = vw.nh * 5 % 18, l1 = (vw.nh * 5 + 4) % 18, l2 = (vw.nh * 5 + 7) % 18;
    Po cap;
    if ((T->snd[HAUS] & 7) == 7) brushed(1, t, h); else if ((T->snd[HAUS] & 7) == 1) brushed(11, t, h); else wild(&HW[T->snd[HAUS] & 7], t, h, 120, 110);
    b_a = -(f32)sd * hh * 0.06f; b_x = g_r() * hh * 4; b_y = 0;
    for (i = 0; i < 14; i++) if (fl[i].on && fl[i].ring) { f32 z = fl[i].t / fl[i].L, r = fl[i].s * (1 - z * 0.4f); loop(ell(fl[i].x, fl[i].y, r, r, 9), 2.6f * (1 - z * 0.5f)); }
    for (i = 0; i < 6; i++) {
        f32 x = 34 + (f32)i * 34, y = 64 - fmodp((f32)i * 23 + t * 9, 46);
        if ((x > 90 && x < 196) || y > 44) { if (i % 3) loop(ell(x, y, 3 + (f32)(i % 3) * 1.5f, 3 + (f32)(i % 3) * 1.5f, 8), 2.2f); else { g_line(x - 5, y, x + 5, y - 1, 2, WHITE, 0.7f); g_line(x, y - 5, x + 1, y + 5, 2, WHITE, 0.7f); } }
    }
    pen(f(P("150,612 300,603 645,610 648,800 146,800")), 1, 11, BLACK, 0.4f);
    F(f(P("150,612 300,603 645,610 648,800 146,800")), col, 0.4f);
    film(f(P("575,612 645,611 648,800 600,800 555,700")), col);
    for (i = 0; i < 13; i++) g_dot(D1[i][0] * 0.29f + ox, D1[i][1] * 0.29f + oy, D1[i][2] * 0.29f, WHITE);
    line(f(P("148,800 150,612 300,603 645,610 648,800")), 4.2f);
#define u_(p) turn(map(p, 0.29f, 0.29f, ux, uy), 120 + ux, 150 + uy, tip)
    blk(cat(u_(P("145,512 655,488")), f(P("645,610 300,603 150,612"))), 0);
    for (i = 0; i < 18; i++) {
        Po kt = u_(pt(150 + (f32)i * 27.6f, 512 - (f32)i * 1.3f));
        f32 x = 150 + (f32)i * 27.6f, ax = kt.p->x, ay = kt.p->y, cx = x * 0.29f + ox, cy = 610 * 0.29f + oy;
        if ((i == l0 || i == l1 || i == l2) && h > 0.12f) { Po k; k.n = 4; k.p = g_pts(4); k.p[0].x = ax; k.p[0].y = ay; k.p[1].x = ax + 8; k.p[1].y = ay; k.p[2].x = cx + 8; k.p[2].y = cy; k.p[3].x = cx; k.p[3].y = cy; paint(k, i == l0 ? C2 : i == l1 ? C3 : WHITE, 0, 0, 0.4f); }
        g_line(ax, ay, cx, cy, 1.8f, WHITE, 0.5f);
    }
    cap = u_(P("145,515 150,430 185,350 240,285 330,245 420,238 520,265 590,330 635,420 648,488 400,508"));
    pen(cap, 1, 11, BLACK, 0.4f);
    F(cap, col, 0.3f + tip);
    film(u_(P("545,285 590,330 635,420 648,486 560,494 585,410")), col);
    for (i = 0; i < 17; i++) { Po z = u_(pt(D2[i][0], D2[i][1])); g_dot(z.p->x, z.p->y, D2[i][2] * 0.31f * (1 + h * 0.5f * (f32)((i + vw.nh) & 1)), WHITE); }
    loop(cap, 4.2f);
    for (i = 0; i < 7; i++) {                        /* seven eyes, some of them wide open with every chord */
        Po z = u_(pt(EY[i][0], EY[i][1]));
        if (h > 0.15f && (i + vw.nh) % 3 == 0) iris(z.p->x, z.p->y - h * 5, 13 + h * 8, cosr(t * 9 + (f32)i) * 4, 0.6f, C2, 4, 0, 0, 0);
        else slit(z.p->x, z.p->y, 12.5f, 0.85f + h * 0.6f, C2, i + 40);
    }
}

/* SAW, the box-head: its tongue is the saw wave, and the ground shows through its mouth */
static Po lift(Po p, f32 e) { int i; for (i = 0; i < p.n; i++) if (p.p[i].y < 200) p.p[i].y += e; return p; }
static void fig_saw(f32 t, f32 h)
{
    const f32 ox = 8, oy = 16;
    f32 e = -h * 16, amp = 46 + h * 54 + vw.k[1] * 0.3f, ph = fr(t * (vw.play ? 0.9f : 0.35f));
    uint32_t col = C0;
    V2 *up = g_pts(30), *b;
    Po band, p;
    int i, n = 0, k;
    if ((T->snd[SAW] & 7) < 3) brushed(2 + (T->snd[SAW] & 7), t, h); else wild(&SW[T->snd[SAW] & 7], t, h, 110, 130);
    for (i = 0; i < 9; i++) {
        f32 x = 10 + H0(i * 3) * 80, y = 50 + H0(i * 5) * 70, r = 3 + H0(i + 2) * 5;
        g_line((270 + H0(i) * 60) * 0.29f + ox, (330 + H0(i + 4) * 90) * 0.29f + oy, x, y, 1.2f, C2, 0.7f);
        pen(ell(x, y, r, r, 9), 1, 1.7f, C2, 0.7f);
        g_dot(x, y, 2 + H0(i) * 2.5f, C3);
    }
    splashes();
    pen(f(lift(P("268,405 265,275 300,260 480,258 595,250 590,135 632,62 645,245 695,245 695,125 742,68 748,240 810,238 810,810 290,810 285,685 645,668 640,395"), e)), 1, 11, BLACK, 0.4f);
    F(f(lift(P("268,405 265,275 300,260 480,258 595,250 590,135 632,62 645,245 695,245 695,125 742,68 748,240 810,238 810,810 290,810 285,685 645,668 640,395"), e)), col, -0.7f);
    film(f(P("700,430 810,400 810,560 740,600 680,540")), col);
    p.n = 13; p.p = g_pts(13);
    for (i = 0; i < 13; i++) { p.p[i].x = 530 + (f32)i * 8.5f; p.p[i].y = i & 1 ? 415.0f : 632.0f; }
    p = f(p); for (i = 0; i < 12; i++) g_cap(p.p[i].x, p.p[i].y, p.p[i + 1].x, p.p[i + 1].y, 1.4f, C2);
    for (i = 0; i <= 11; i++) {
        f32 x = 640 - maxf(0, ((f32)i - ph * 2) * 62), z = minf(1, (640 - x) / 90), y = 505 + (i & 1 ? amp : -amp) * z + (640 - x) * -0.02f;
        if (x < 20) break;
        up[n].x = x; up[n].y = y; n++;
    }
    b = g_pts(n * 2 + 1);
    for (i = k = 0; i < n; i++, k++) { b[k].x = up[i].x; b[k].y = up[i].y - 25; }
    b[k].x = up[n - 1].x - 34; b[k].y = up[n - 1].y - 75; k++;
    for (i = n - 1; i >= 0; i--, k++) { b[k].x = up[i].x; b[k].y = up[i].y + 25; }
    band.p = b; band.n = k; band = f(band);
    pen(band, 1, 7, BLACK, 0.4f); g_dir(0.4f); paint(band, C4, 0, 0, 0.5f);
    pen(band, 1, 2.1f, WHITE, 0.4f);
    line(f(lift(P("595,250 590,135 632,62 645,245"), e)), 3.6f);
    line(f(lift(P("695,245 695,125 742,68 748,240 810,238"), e)), 3.6f);
    line(f(P("268,405 265,275 300,260 480,258 595,250")), 3.8f);
    line(f(P("645,245 695,245")), 3.6f);
    line(f(P("640,362 640,668")), 3.6f);
    line(f(P("285,685 292,810")), 3.8f);
    for (k = 0; k < 2; k++) {
        p = P(k ? "280,650 645,635 645,668 285,685" : "268,370 640,360 640,395 268,405");
        blk(f(p), 0.2f);
        loop(f(p), 2.8f);
        for (i = 1; i < 15; i++) { f32 z = (f32)i / 15, x = mixf(p.p[0].x, p.p[1].x, z); g_line(x * 0.29f + ox, mixf(p.p[0].y, p.p[1].y, z) * 0.29f + oy, (x + 2) * 0.29f + ox, mixf(p.p[3].y, p.p[2].y, z) * 0.29f + oy, 1.7f, WHITE, 0.3f); }
    }
    for (k = 0; k < 2; k++) { p = f(P(k ? "380,640 403,580 414,638" : "305,404 365,520 372,404")); blk(p, 0.2f); line(p, 3); }
    for (k = 0; k < 2; k++) {
        f32 x = k ? 660.0f : 520.0f, y = k ? 314.0f : 321.0f;
        p.n = 4; p.p = g_pts(4);
        p.p[0].x = x - 56; p.p[0].y = y - 28; p.p[1].x = x + 56; p.p[1].y = y - 32; p.p[2].x = x + 55; p.p[2].y = y + 26; p.p[3].x = x - 55; p.p[3].y = y + 30;
        p = f(p);
        blk(p, 0.3f);
        loop(p, 2.8f);
        g_line((x - 48) * 0.29f + ox, (y + 2) * 0.29f + oy, (x + 48) * 0.29f + ox, (y - 2) * 0.29f + oy, 2.6f + h * 7, C3, 0.5f);
    }
    for (k = 0; k < 2; k++) g_line((298 + (f32)k * 18) * 0.29f + ox, 288 * 0.29f + oy, (300 + (f32)k * 18) * 0.29f + ox, 318 * 0.29f + oy, 2.6f, WHITE, 0.7f);
}

/* VOX, the fire-snorter: fingers drum, fire leaves the nose */
static f32 drum(int n, f32 t, f32 h) { return sinr(t * 4.2f - (f32)n * 1.1f) * 0.16f + (vw.nh % 3 == n ? h * 0.42f : h * 0.12f); }
#define vf(p) lurch(map(p, 0.29f, 0.29f, 4, 14))
static void fig_vox(f32 t, f32 h, f32 sw)
{
    static const char *const BODY = "230,315 232,262 250,250 305,252 318,282 430,280 520,270 625,155 665,65 712,135 765,38 850,170 850,615 395,617 395,547 655,547 655,460 235,445";
    f32 hh = h * h, beat = vw.play ? vw.pos / 4 : t * 0.7f;
    int sd = vw.nh & 1 ? 1 : -1;
    f32 nz = 2.6f + h * 2.2f, a = drum(0, t, h) * 1.6f, b = drum(1, t, h) * 1.6f, c = drum(2, t, h) * 1.6f;
    Po m, A, B, C;
    int i;
    if ((T->snd[VOX] & 7) == 5) brushed(5, t, h); else if ((T->snd[VOX] & 7) == 2) brushed(12, t, h); else wild(&VW[T->snd[VOX] & 7], t, h, 60, 90);
    b_a = (f32)sd * hh * 0.12f - h * 0.05f + sinr(beat * PI) * 0.035f; b_x = hh * 17 + g_r() * hh * 4; b_y = sw - absf(sinr(beat * PI)) * 3 - h * 5;
    if (h > 0.2f) for (i = 2; i > 0; i--) { f32 k = b_a, x = b_x; b_a -= (f32)(sd * i) * h * 0.08f; b_x -= (f32)i * h * 15; pen(vf(P(BODY)), 1, 3, i == 1 ? C2 : C3, 1.4f); b_a = k; b_x = x; }
    pen(vf(P(BODY)), 1, 11, BLACK, 0.4f);
    F(vf(P(BODY)), C0, -0.6f);
    film(vf(P("690,350 830,310 830,470 760,520 680,450")), C0);
    line(vf(P("620,160 665,65 712,135 765,38 815,150")), 4.2f);
    m = vf(P("228,315 612,308 620,425 235,408"));
    blk(m, 0.3f);
    loop(m, 4.2f);
    line(vf(P("232,325 278,408 335,318 362,410 412,318 462,410 512,318 556,412 610,315")), 3.4f);
    line(vf(P("230,315 232,262 250,250 305,252 318,282 430,280")), 4.2f);
    line(vf(P("235,408 235,445 480,455 655,460 655,547 395,547")), 4.2f);
    A = finger(P("395,547 352,485 255,502 230,565 258,570 280,520 335,515 365,572"), 385, 545, 265, 508, 3, 4, a, a * 1.4f);
    B = finger(P("365,572 290,580 250,640 278,685 300,672 285,635 305,605 365,602"), 368, 588, 268, 638, 3, 4, b, b * 1.5f);
    C = finger(P("365,602 305,720 360,765 382,738 345,705 395,617"), 382, 612, 325, 712, 2, 3, -c * 0.6f, c * 1.6f);
    m = vf(cat(cat(A, part(B, 1, 7)), part(C, 1, 5)));
    blk(m, 0);
    pen(m, 1, 9, BLACK, 0.3f); g_dir(0.9f); paint(m, C0, 1, 0, 0.6f);
    line(m, 4);
    line(vf(P("395,617 830,615")), 4.2f);
    { Po z = vf(P("473,232 588,218 258,279 288,279")); f32 q = t * 9;
    iris(z.p[0].x, z.p[0].y - h * 6, 13 * (1 + h * 0.4f), h > 0.12f ? cosr(q) * 4 : 0, 0, 0, 0, 0, 0, 0);
    iris(z.p[1].x, z.p[1].y - h * 8, 20 * (1 + h * 0.4f), h > 0.12f ? cosr(q + 2) * 7 : 0, 0.56f, C4, 3, 0, 0, 0);
    pen(ell(z.p[2].x, z.p[2].y, nz, nz, 8), 1, 2, WHITE, 0.2f);
    pen(ell(z.p[3].x, z.p[3].y, nz, nz, 8), 1, 2, WHITE, 0.2f); }
    flames();
    if (h > 0.15f) for (i = 0; i < 3; i++) g_line(62 - h * 6 - (f32)i * 3, 90 + (f32)i * 5, 52 - h * 16 - (f32)i * 4, 88 + (f32)i * 7, 1.8f, WHITE, 0.7f);
}

/* ---- VIRUS ---- */
static void drips(const uint32_t *c, int nc, f32 step, f32 t)
{
    f32 x = 0;
    int i;
    for (i = 0; x < 242; i++) {
        f32 w = 2 + H0(i * 2 + 40) * step, y = H0(i * 3 + 90) < 0.35f ? H0(i * 7) * 150 : -4, l = H0(i * 4 + 11) < 0.5f ? 260 : 74 + H0(i * 5) * 150 + 14 * sinr(t * 0.8f + (f32)i);
        uint32_t k = c[(int)(H0(i * 11 + 2) * (f32)nc * 0.999f)];
        g_rect((int)x, (int)y, (int)(w + 1), (int)l, k);
        if (l < 250) g_cap((f32)(int)x + (f32)(int)(w + 1) * 0.5f, y + l, (f32)(int)x + (f32)(int)(w + 1) * 0.5f, y + l, (f32)(int)(w + 1) * 0.5f, k);
        x += w * 0.82f;
    }
}
static void cross(f32 x, f32 y, f32 s, f32 a, uint32_t c, uint32_t bg)
{
    int k;
    for (k = 0; k < 2; k++) { f32 q = a + (f32)k * PI / 2, u = cosr(q) * s, v = sinr(q) * s; band2(x - u, y - v, x + u, y + v, 8, c, bg); }
}
static void pattern(const Gr *g, f32 t, f32 h)
{
    static const int16_t XS[16][2] = {{29, 48}, {67, 70}, {64, 115}, {18, 154}, {16, 219}, {187, 22}, {223, 21}, {165, 81}, {225, 83}, {139, 189}, {189, 176}, {225, 157}, {178, 216}, {218, 209}, {110, 24}, {96, 206}};
    static const int16_t PL[9][2] = {{214, 46}, {193, 74}, {221, 107}, {191, 178}, {224, 191}, {150, 28}, {30, 62}, {44, 128}, {22, 196}};
    static const int16_t SQ[21][2] = {{18, 38}, {54, 38}, {35, 80}, {20, 132}, {70, 110}, {66, 72}, {174, 70}, {218, 24}, {186, 22}, {224, 100}, {195, 145}, {224, 134}, {210, 182}, {167, 196}, {228, 222}, {100, 206}, {130, 226}, {26, 212}, {70, 160}, {140, 24}, {98, 16}};
    static const int16_t RI[22][3] = {{8, 12, 13}, {58, 14, 11}, {118, 12, 15}, {146, 10, 8}, {206, 24, 16}, {28, 72, 17}, {78, 68, 10}, {128, 58, 13}, {176, 64, 13}, {212, 118, 12}, {8, 136, 14}, {128, 180, 13}, {166, 194, 12}, {206, 194, 16}, {186, 172, 7}, {220, 168, 8}, {168, 222, 10}, {222, 224, 10}, {8, 222, 12}, {66, 230, 11}, {96, 206, 9}, {226, 60, 9}};
    const uint32_t *c = g->c;
    int beat = ifloor((vw.play ? vw.pos : t * 8) / 4), i, k;
    f32 d;
    g_fill(c[0]);
    switch (g->p) {
    case LATTICE:
        d = fmodp(t * 5, 112);
        for (i = -2; i < 4; i++) { f32 x = (f32)i * 112 - 20; band2(x + d, -14, x + d + 254, 240, 27, c[1], c[0]); band2(x + 254 - d, -14, x - d, 240, 27, c[1], c[0]); }
        for (i = 0; i < 16; i++) cross(XS[i][0], XS[i][1], 11 + (f32)(i % 3) * 2 + h * 5, (f32)((i + beat) & 1) * 0.35f + 0.78f, c[2], c[0]);
        break;
    case PLUS: { uint32_t z[6]; for (i = 0; i < 4; i++) z[i] = c[i]; z[4] = z[5] = c[0]; drips(z, 6, 6, t); }
        for (i = 0; i < 9; i++) cross(PL[i][0], PL[i][1], 11 + h * 6, (f32)(imod(i + beat, 3)) * 0.2f - 0.1f, c[4], c[0]);
        break;
    case ZIGZAG:
        d = fmodp(t * 14, 78);
        for (i = -2; i < 8; i++) { V2 p[8]; for (k = 0; k < 8; k++) { p[k].x = (f32)i * 39 - d + (k & 1 ? 0 : 46); p[k].y = (f32)(k - 1) * 44 - 10; } band(p, 8, 23, c[1 + imod(i + ifloor(t * 14 / 78) * 2, 3)], c[0]); }
        break;
    case SQUARES:
        for (i = 0; i < 26; i++) g_rect((int)((H0(i + 30) < 0.5f ? -10 : 190) + H0(i) * 20), (int)(H0(i * 2 + 60) * 240), (int)(20 + H0(i * 6 + 5) * 45), 1 + (int)(H0(i * 4) * 2), c[2]);
        for (i = 0; i < 21; i++) {
            f32 s = 9 + (f32)(i % 3) + h * 4, a = 0.3f + (f32)(i % 5) * 0.25f + (f32)((beat + i) & 1) * 0.4f;
            V2 q[4];
            for (k = 0; k < 4; k++) { q[k].x = SQ[i][0] + cosr(a + (f32)k * PI / 2) * (s + 5); q[k].y = SQ[i][1] + sinr(a + (f32)k * PI / 2) * (s + 5); }
            g_flat(1); g_paint(q, 4, c[1], 0, 0, 1.2f);
            for (k = 0; k < 4; k++) { q[k].x = SQ[i][0] + cosr(a + (f32)k * PI / 2) * (s - 5); q[k].y = SQ[i][1] + sinr(a + (f32)k * PI / 2) * (s - 5); }
            g_paint(q, 4, c[0], 0, 0, 0.8f); g_flat(0);
        }
        break;
    case RINGS:
        g_flat(1);
        for (i = 0; i < 22; i++) { static const f32 Z[4] = {1.5f, 1.1f, 0.78f, 0.46f}; f32 z = RI[i][2] * (1 + 0.1f * sinr(t * 2 + (f32)i) + h * 0.35f * (f32)((i + vw.nh) & 1)); for (k = 0; k < 4; k++) g_ellf(RI[i][0], RI[i][1], z * Z[k], z * Z[k] * 0.94f, 11, c[k + 1], 0, 0, 1.0f); }
        g_flat(0);
        break;
    case CHEVRON:
        d = fmodp(t * 16, 58);
        for (i = -2; i < 5; i++) { V2 p[5]; for (k = 0; k < 5; k++) { p[k].x = (f32)i * 58 + d - 10 + (k & 1 ? 52 : 0); p[k].y = (f32)k * 56 - 20; } band(p, 5, 25, c[1], c[0]); }
        break;
    case DASHES: { uint32_t z[5]; z[0] = z[1] = c[0]; z[2] = z[3] = c[1]; z[4] = c[2]; drips(z, 5, 7, t); }
        for (i = 0; i < 20; i++) { f32 x = H0(i * 2 + 300) * 240, y = fmodp(H0(i * 3 + 400) * 215 + t * (6 + (f32)(i % 4) * 5), 262) - 20; band2(x, y, x + 2, y + 12 + (f32)(i % 4) * 9 + h * 10, 7, c[3], c[0]); }
        break;
    default: { uint32_t z[5]; z[0] = z[1] = z[2] = c[0]; z[3] = c[1]; z[4] = c[2]; drips(z, 5, 5, t); }
        for (i = 0; i < 26; i++) { f32 x = H0(i * 2 + 500) * 96 + (i % 3 ? 150 : 0), y = H0(i * 3 + 600) * 215; band2(x, y, x + g_r(), y + 9 + (f32)(i % 3) * 4 + h * 6, 8, c[3], c[0]); }
        break;
    }
}
/* germs made of screen tone, drifting; every note makes some of them swell */
static void germs(int n, f32 t, f32 h)
{
    const uint32_t d = GE[n].d, k = GE[n].k;
    int i, q, how = GE[n].how;
    g_fill(GE[n].g);
    if (how == G_WORMS) {
        for (i = 0; i < 16; i++) {
            Po p;
            f32 u = H0(i * 3 + 9) * 250 - 5, v = H0(i * 2 + 505) * 215, a = H0(i * 7 + 1) * TAU + sinr(t * 0.7f + (f32)i) * 0.3f;
            p.n = 9; p.p = g_pts(9);
            for (q = 0; q < 9; q++) { p.p[q].x = u; p.p[q].y = v; a += (H0(i * 5 + q / 3) - 0.5f) * 2.2f + 0.25f * sinr(t * 2 + (f32)(q + i)); u += cosr(a) * 11; v += sinr(a) * 11; }
            pen(p, 0, (i % 3 ? 2.6f : 4.6f) + h * 2, i & 1 ? k : d, 0.6f);
        }
        return;
    }
    if (n == 6) { static const int16_t FA[4][3] = {{60, 20, 46}, {196, 60, 44}, {30, 150, 50}, {150, 190, 40}}; g_flat(1); for (i = 0; i < 4; i++) g_ellf(FA[i][0] + sinr(t * 0.3f + FA[i][1]) * 6, FA[i][1], FA[i][2], FA[i][2], 18, 0x145A6E, 0, 0, 1); g_flat(0); }
    for (i = 0; i < 27; i++) {                       /* spread evenly, not in rows */
        f32 x = fr((f32)i * 0.618034f) * 262 - 11 + sinr(t * 0.7f + (f32)i * 2) * 3, y = ((f32)i + 0.5f) / 27 * 232 + cosr(t * 0.6f + (f32)i) * 3, r = H0(i * 3 + n * 50), a0 = t * (i & 1 ? 0.35f : -0.35f) + (f32)i;
        Po e;
        int m;
        r = (8 + r * r * 15) * (1 + (i % 3 == vw.nh % 3 ? h * 0.28f : 0));
        e = ell(x, y, r, r, 14); m = imax(7, (int)(r * 0.75f + 0.5f));
        if (GE[n].f != 1) { g_flat(1); paint(e, GE[n].f, 0, 0, 0.7f); g_flat(0); }
        if (d != 1) shade(e, d);
        if (how == G_DASH) m *= 2;
        if (how) for (q = 0; q < m; q++) {
            f32 a = a0 + (f32)q / (f32)m * TAU, c = cosr(a), s = sinr(a);
            if (how == G_KNOBS) { f32 z = 1.5f + r * 0.07f; g_cap(x + c * (r + 1.5f), y + s * (r + 1.5f), x + c * (r + 1.5f), y + s * (r + 1.5f), z, k); if (q % 3 == 0) g_cap(x + c * r * 0.5f, y + s * r * 0.5f, x + c * r * 0.5f, y + s * r * 0.5f, z, k); }
            else if (how == G_SPIKES) g_cap(x + c * r * 0.9f, y + s * r * 0.9f, x + cosr(a + 0.12f) * (r + 6), y + sinr(a + 0.12f) * (r + 6), 0.85f, k);
            else if (how == G_RING) g_cap(x + c * (r + 4), y + s * (r + 4), x + cosr(a + 0.28f) * (r + 4), y + sinr(a + 0.28f) * (r + 4), 0.85f, k);
            else { f32 z = r * sqrtfx(((f32)q + 0.5f) / (f32)m) * 1.05f, b = a0 + (f32)q * 2.4f; c = cosr(b) * z; s = sinr(b) * z; g_cap(x + c - 1.6f, y + s, x + c + 1.6f, y + s + 0.8f, 1.2f, k); }
        }
    }
}
/* the dragon: thirty drawings, once round a bar, as fast as they were drawn at 124; the ground changes with the bar */
static void fig_virus(f32 t, f32 h)
{
    int n = T->snd[VIRUS] & 7, two = two_bars(), i, k, body = 0;
    const Gr *g = &GR[n];
    f32 u = fr(vw.play ? vw.pos / 16 : t / 2.1f), mx = 120, my = 60;
    const int16_t *q = TAKEO + TAKEO_AT[imin(29, (int)(u * 30))];
    uint32_t b = two ? g->b : GE[n].b, s = two ? g->s : GE[n].s, a = g->a;
    if (two) pattern(g, t, h); else germs(n, t, h);
    if (s != 1) {                                    /* the seam lies under all of it */
        const int16_t *z = q;
        for (; z[0]; z += 2 + 2 * z[1]) if (z[0] == 4 && z[1] > 2) for (i = 0; i + 1 < z[1]; i++) g_cap(z[2 + 2 * i] * 0.125f, z[3 + 2 * i] * 0.125f, z[4 + 2 * i] * 0.125f, z[5 + 2 * i] * 0.125f, 4.6f + h * 1.6f, s);
    }
    for (; q[0]; q += 2 + 2 * q[1]) {
        Po p;
        p.n = q[1]; p.p = g_pts(p.n);
        for (i = 0; i < p.n; i++) { p.p[i].x = q[2 + 2 * i] * 0.125f; p.p[i].y = q[3 + 2 * i] * 0.125f; }
        if (q[0] == 1) { blk(p, 0.3f); g_dir(1.2f); g_full(1); paint(p, b, 0.8f, -0.4f, 0.5f); g_full(0); if (!body++) { V2 lo = p.p[0]; for (i = 1; i < p.n; i++) if (p.p[i].y > lo.y) lo = p.p[i]; mx = lo.x; my = lo.y; } }
        else if (q[0] == 2) film(p, b);
        else if (q[0] == 3) {
            f32 cx = (p.p[0].x + p.p[2].x) / 2 - 17, cy = (p.p[0].y + p.p[2].y) / 2 - 5;
            if (two && g->p == BALLS) for (k = 0; k < 3; k++) { f32 z = (f32)k / 2; Po e = ell(mixf(cx, mx - 14, z) - sinr(z * PI) * 22, mixf(cy, my - 14, z), 20 + h * 5, 20 + h * 5, 14); g_dir(0.4f + (f32)k); g_tint(e.p, e.n, b, g->c[4]); }
            if (two && g->p == LATTICE) { V2 z[4]; z[0].x = 6; z[0].y = 226; z[1].x = 34; z[1].y = 238; z[2].x = 130; z[2].y = 100; z[3].x = 106; z[3].y = 90; g_dir(-0.9f); g_tint(z, 4, b, g->c[1]); }
            blk(p, 0.3f);
        }
        else if (q[0] == 4) pen(p, 0, 2.9f, WHITE, 0.35f);
        else for (i = 0; i < p.n; i++) {
            f32 x = p.p[i].x, y = p.p[i].y;
            Po e;
            e.n = 4; e.p = g_pts(4);
            e.p[0].x = x - 5.4f; e.p[0].y = y + 1.6f; e.p[1].x = x - 1.6f; e.p[1].y = y - 2.2f; e.p[2].x = x + 2.7f; e.p[2].y = y - 2; e.p[3].x = x + 5.4f; e.p[3].y = y + 1.6f;
            blk(e, 0.1f);
            pen(e, 1, 2, WHITE, 0.2f);
            g_dot(x + 0.6f, y, 1.5f, a);
        }
    }
}

/* ---- ORIG: OM-1's drawing of the FM-1 in the round (figorig.c) before a wild ground, each world its own ---- */
static void fig_orig(f32 t, f32 h) { if ((T->snd[ORIG] & 31) >> 2 == 3) brushed(6 + (T->snd[ORIG] & 3), t, h); else wild(&OW[(T->snd[ORIG] & 31) >> 2], t, h, 120, 116); fig_om1(0xF0F0FF, o_fresh, o_dt); o_fresh = 0; }

void fig_draw(void)
{
    f32 t = vw.t, h = vw.hit, sw = sinr(t * 1.7f);
    switch (fid()) {
    case 0: fig_boom(t, h, sw); break;
    case 1: fig_tss(t, h); break;
    case 2: fig_sub(t, h, sw); break;
    case 3: fig_sub(t, h, sw); break;
    case 4: fig_haus(t, h, sw); break;
    case 5: fig_saw(t, h); break;
    case 6: fig_vox(t, h, sw); break;
    case 8: fig_virus(t, h); break;
    default: fig_orig(t, h); break;
    }
}

/* his cloud: black, its underside in dots, four white lines */
#define cq_(p) map(p, s, s, ox, oy)
static void cloud_lines(f32 oy, f32 s, f32 ox, f32 w)
{
    blk(cq_(P("140,440 140,310 170,270 230,240 290,255 280,245 295,180 330,130 385,105 450,105 510,120 560,160 588,210 640,175 700,168 770,180 830,215 850,265 840,340 880,360 905,410 905,460 870,520 820,560 600,558 380,572 190,580 150,520")), 0.4f);
    shade(cq_(P("150,490 820,490 900,400 905,460 870,520 820,556 600,554 380,568 190,576 150,520")), WHITE);
    shade(cq_(P("770,190 830,215 850,265 820,350 760,410 805,300")), WHITE);
    shade(cq_(P("510,140 560,160 578,215 560,280 530,300 545,220")), WHITE);
    pen(cq_(P("140,320 170,270 230,240 290,255 340,300 340,345 310,378 265,380 245,355 245,325 262,320")), 0, w, WHITE, 0.5f);
    pen(cq_(P("280,245 295,180 330,130 385,105 450,105 510,120 560,160 578,215 560,280 520,308 480,290 462,250 475,220 500,212 512,222")), 0, w, WHITE, 0.5f);
    pen(cq_(P("588,210 640,175 700,168 770,180 830,215 850,265 820,350 760,415 700,435 655,415 640,375 655,330 700,310 740,330 736,362 700,372")), 0, w, WHITE, 0.5f);
    pen(cq_(P("840,340 880,360 905,410 905,460 870,520 820,560 600,558 380,572 190,580 150,520 135,440 140,310")), 0, w, WHITE, 0.5f);
}
/* GLOBAL: the thundercloud, lightning on every beat */
#define cl(p) map(p, 0.12f, 0.12f, 123, cy)
void fig_cloud(int bpm)
{
    f32 b = fr(vw.pos / 4), fla = vw.play ? maxf(0, 1 - b * 2.6f) : 0.4f, cy = 34 - fla * 2;
    char s[8];
    Po z;
    int i;
    g_num(s, bpm);
    g_say(s, 10, 60, bpm > 199 ? 6.4f : 6.8f, vw.hue[0], 0, 0);
    g_say("BPM", 11, 112, 1.5f, WHITE, 0, 0);
    for (i = 0; i < 6; i++) { f32 x = 142 + (f32)i * 16, y = 104 + fmodp((f32)i * 17 + vw.t * 42, 22); if (x < 160 || x > 204) g_line(x, y, x - 2, y + 5, 1.5f, WHITE, 0.3f); }
    z = cl(P("425,580 352,680 530,705 465,828 690,655 578,618 610,580"));
    for (i = 2; i < 5; i++) z.p[i].x += g_r() * fla * 3;
    z.p[3].y += fla * 5;
    g_flat(1); paint(z, fla > 0.25f ? 0xFFC400 : 0x32325A, 0, 0, 0.5f); g_flat(0);
    if (fla > 0.25f) loop(z, 2);
    cloud_lines(cy, 0.12f, 123, 3);
}

/* MIDI: sixteen channels round the plug, lit as they are heard, and the note that came last */
void fig_midi(uint32_t lit, int n, int v, const uint8_t *o)
{
    static const char *const NN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    uint32_t a = vw.hue[0], b = vw.hue[1];
    f32 t = vw.t;
    char s[16], *e;
    int i, k;
    for (i = 0; i < 16; i++) {
        f32 x = 16 + (f32)(i & 7) * 13.6f, y = i > 7 ? 104 : 62, r = lit >> i & 1u ? 6.6f : 5;
        int mine = !o[0] ? i <= NG : o[0] == i + 1;
        g_flat(1); g_ellf(x, y, r, r, 9, lit >> i & 1u ? b : mine ? a : BLACK, 0, 0, 0.5f); g_flat(0); g_ell(x, y, r, r, 9, 2, WHITE, 0.5f);
        g_num(s, i + 1); g_say(s, x, y + 10, i > 8 ? 0.84f : 1.05f, WHITE, 1, 0);
    }
    { Po p = ell(176, 84, 33, 33, 18); g_dir(0.4f); paint(p, lit ? b : a, 0, 0, 0.8f); pen(p, 1, 4, WHITE, 0.6f); }     /* the socket */
    g_flat(1); g_quad(168, 47, 16, 9, BLACK, 0.4f); g_flat(0);
    for (k = 0; k < 5; k++) { f32 q = PI * (0.0f + 0.25f * (f32)k); g_dot(176 + cosr(q) * 20, 82 + sinr(q) * 20 + (lit ? g_r() * 1.5f : 0), 4.4f, BLACK); g_dot(176 + cosr(q) * 20, 82 + sinr(q) * 20, 2, WHITE); }
    if (lit) for (k = 0; k < 6; k++) { f32 q = (f32)k * TAU / 6 + t * 3; g_cap(176 + cosr(q) * 39, 84 + sinr(q) * 39, 176 + cosr(q) * 46, 84 + sinr(q) * 46, 1.4f, b); }
    if (n >= 0) { const char *z = NN[n % 12]; e = s; while (*z) *e++ = *z++; g_num(e, n / 12 - 1); g_say(s, 232, 10, 2, b, 2, 0); g_num(s, v); g_say(s, 232, 118, 1.2f, WHITE, 2, 0); }
}

/* PLAY: four little pictures over its four columns: the effects for one or all, the loudest it may get, how hard a key
 * is, the keys moved up or down */
void fig_play(const uint8_t *o)
{
    uint32_t a = vw.hue[0], b = vw.hue[1];
    f32 t = vw.t, x, r;
    int i;
    for (i = 0; i < 9; i++) {                        /* one lit, or all */
        x = 14 + (f32)(i % 3) * 19; r = 56 + (f32)(i / 3) * 24;
        g_flat(1); g_ellf(x, r, 7, 7, 10, i == 4 || o[0] ? b : BLACK, 0, 0, 0.6f); g_flat(0); g_ell(x, r, 7, 7, 10, 2.4f, WHITE, 0.6f);
    }
    r = 1 - 0.1f * (f32)o[1];
    { V2 p[3]; p[0].x = 68; p[0].y = 120; p[1].x = 114; p[1].y = 120; p[2].x = 114; p[2].y = 48; g_flat(1); { V2 q[4]; q[0] = p[0]; q[1].x = 68 + 46 * r; q[1].y = 120; q[2].x = 68 + 46 * r; q[2].y = 120 - 72 * r; q[3] = q[2]; g_paint(q, 4, a, 0, 0, 0.5f); } g_flat(0); g_pen(p, 3, 1, 3, WHITE, 0.6f); }
    x = 68 + 46 * r; g_line(x, 124, x, 116 - 72 * r, 4, b, 0.6f);
    {   /* a finger on a key */
        static const uint8_t V[10] = {60, 90, 120, 127, 112, 96, 80, 64, 48, 32};
        f32 v = V[o[2]] / 127.0f, z = (o[2] < 3 ? absf(sinr(t * 3)) : 0.6f + 0.4f * absf(sinr(t * 3))) * v * 11;
        Po p = map(P("0,0 0,40 4,48 12,50 20,47 23,40 23,0"), 1, 1, 138, 50 + z);
        g_dir(1.4f); paint(p, a, 0, 0, 0.6f); line(p, 3.4f);
        p = map(P("5,42 7,33 17,33 19,42"), 1, 1, 138, 50 + z); line(p, 2);
        g_box(128, 106 + z * 0.5f, 44, 14, 1, WHITE, 0, 0.5f); g_box(128, 106 + z * 0.5f, 44, 14, 0, 0, 3, 0.6f);
        for (i = -1; i < 2; i++) if (z > 4) g_line(150 + (f32)i * 20, 102, 150 + (f32)i * (22 + z), 102 - z * 0.7f, 2.4f, b, 0.6f);
    }
    i = o[3] - 12;                                   /* a note that has moved */
    g_line(188, 85, 236, 85, 1.8f, WHITE, 0.5f);
    r = 85 - (f32)i * 2.9f;
    g_ell(201, 85, 6, 5, 9, 2, WHITE, 0.5f);
    g_flat(1); g_ellf(222, r, 8, 6.5f, 10, b, 0, 0, 0.6f); g_flat(0); g_ell(222, r, 8, 6.5f, 10, 2.6f, WHITE, 0.6f);
    if (i) g_line(209, 85 - (f32)i * 0.4f, 213, r + (i > 0 ? 3.0f : -3.0f), 2.6f, a, 0.5f);
}

/* the start: Owi Mahn's thundercloud alone on black, its lightning striking with every note */
#define kl(p) map(p, 0.165f, 0.165f, 34, cy)
void fig_intro(f32 zap, int k)
{
    f32 z1 = minf(1, zap), cy = 18 + sinr(vw.t * 1.3f) * 1.5f - z1 * 4;
    int i, on = zap > 0.3f;
    Po z = kl(P("425,580 352,680 530,705 465,828 690,655 578,618 610,580"));
    if (on) { for (i = 2; i < 5; i++) { z.p[i].x += g_r() * z1 * 4; z.p[i].y += g_r() * z1 * 2; } z.p[3].x -= z1 * 3; z.p[3].y += z1 * 9 + (k > 6 ? 6 : 0); }
    if (on) { g_flat(1); paint(z, 0xFFE600, 0, 0, 0.5f); g_flat(0); }        /* (between the strokes there is none) */
    if (on) loop(z, k > 6 ? 4 : 2.8f);
    cloud_lines(cy, 0.165f, 34, 3.6f);
    g_sayh("OM-2", 41, 183, 6.6f, WHITE, -0.12f, 0);
    g_say(OM2_SHOWN, 198, 221, 1.6f, WHITE, 2, 0);
}

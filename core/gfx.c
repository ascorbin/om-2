#include "gfx.h"
#include "brush.h"

uint16_t om_fb[2][W * H] __attribute__((aligned(4))) OM_POOL;
static uint16_t *fb = om_fb[0];
static uint32_t bright = 256, bri_ = 256;
static uint32_t jq, boil;
static f32 bdx = 0.62f, bdy = -0.78f;
static int flat, full;
void (*g_idle)(void);                    /* asked often while a picture is drawn: the last one is on its way out */

void g_target(int which) { fb = om_fb[which & 1]; }
void g_bright(int pct) { bright = bri_ = (uint32_t)(64 + iclamp(pct, 0, 100) * 192 / 100); }
void g_fade(f32 a) { bright = (uint32_t)((f32)bri_ * sat(a)); }
void g_dir(f32 a) { bdx = cosr(a); bdy = sinr(a); }
void g_flat(int on) { flat = on; }
void g_full(int on) { full = on; }
void g_mark(uint32_t *q, int put) { if (put) jq = *q; else *q = jq; }

/* ---- colour ---- */
static uint32_t native(Ink c)
{
    uint32_t r = (c >> 16 & 255u) * bright >> 8, g = (c >> 8 & 255u) * bright >> 8, b = (c & 255u) * bright >> 8;
    return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3;
}
static inline uint16_t sw(uint32_t c) { return (uint16_t)(c >> 8 | c << 8); }
#define SPREAD(c) (((c) | (c) << 16) & 0x07E0F81Fu)
static inline void blend(uint16_t *p, uint32_t s, uint32_t a)       /* s spread, a 0..32 */
{
    uint32_t d = sw(*p);
    d = SPREAD(d);
    d = (d + ((s - d) * a >> 5)) & 0x07E0F81Fu;
    *p = sw((d | d >> 16) & 0xFFFFu);
}
static void ramp(uint16_t *lut, uint32_t from, uint32_t to)         /* 17 steps */
{
    uint32_t i, f = SPREAD(from), s = SPREAD(to);
    for (i = 0; i <= 16u; i++) {
        uint32_t d = (f + ((s - f) * (i * 2u) >> 5)) & 0x07E0F81Fu;
        lut[i] = sw((d | d >> 16) & 0xFFFFu);
    }
}

/* ---- the frame ---- */
void g_start(f32 t) { boil = (uint32_t)ifloor(t * 7.0f) & 3u; jq = 0; flat = full = 0; g_dir(-0.9f); }
f32 g_r(void) { return (f32)(hash32(++jq * 40503u + boil * 0x9E3779B1u) >> 8) * (1.0f / 8388608.0f) - 1.0f; }

static V2 ring[3300] OM_POOL;
static int ring_at;
V2 *g_pts(int n)
{
    V2 *p;
    if (n > 300) n = 300;
    if (ring_at + n > 3300) ring_at = 0;
    p = ring + ring_at;
    ring_at += n;
    return p;
}

void g_fill(Ink c)
{
    uint32_t v = sw(native(c)), i, *d = (uint32_t *)(void *)fb;     /* (the buffer is word-aligned: 115200 bytes) */
    v |= v << 16;
    for (i = 0; i < W * H / 2; i += 4) { d[i] = v; d[i + 1] = v; d[i + 2] = v; d[i + 3] = v; }
}
void g_rect(int x, int y, int w, int h, Ink c)
{
    uint16_t v = sw(native(c));
    int x1 = imin(W, x + w), y1 = imin(H, y + h), i, j;
    x = imax(0, x);
    for (j = imax(0, y); j < y1; j++) { uint16_t *d = fb + j * W; for (i = x; i < x1; i++) d[i] = v; }
}

/* ---- filled shapes: one pass over the rows with the edges in play ---- */
enum { FLAT, DRY, FILM, DOTS, TINT };
#define EMAX 340
static struct edge { f32 y0, y1, x, dx; int8_t w; } ed[EMAX];
static uint16_t ord[EMAX];
static uint32_t tint_from;
static uint8_t DOT9[81];                /* the screen tone's tile, 0..16 */
static int dot_ready, tone_x, tone_y;
static f32 tone_r = 1.55f;
static void dot_tile(void)
{
    int x, y;
    for (y = 0; y < 9; y++) for (x = 0; x < 9; x++) {
        f32 b = 0.0f;
        int i, j, k;
        for (k = 0; k < 2; k++) for (j = -1; j < 2; j++) for (i = -1; i < 2; i++) {
            f32 dx = (f32)x + 0.5f - (2.25f + 4.5f * (f32)k + 9.0f * (f32)i), dy = (f32)y + 0.5f - (2.25f + 4.5f * (f32)k + 9.0f * (f32)j);
            b = maxf(b, sat(tone_r + 0.5f - sqrtfx(dx * dx + dy * dy)));
        }
        DOT9[y * 9 + x] = (uint8_t)(b * 16.0f + 0.5f);
    }
    dot_ready = 1;
}

static void poly(const V2 *p, int n, Ink c, int mode)
{
    uint16_t lut[17];
    uint32_t col = native(c), sp = SPREAD(col);
    uint16_t v = sw(col);
    int i, j, ne = 0, next = 0, na = 0, y, ylo, yhi;
    static uint16_t act[EMAX];
    f32 top = 1e9f, bot = -1e9f, xs[24], left = 1e9f;
    int8_t ws[24];
    uint32_t tu, tv;
    int32_t du = (int32_t)(bdx * 47000.0f), dv = (int32_t)(-bdy * 47000.0f);
    if (!dot_ready) dot_tile();
    if (g_idle) g_idle();
    for (i = 0; i < n && ne < EMAX; i++) {
        V2 a = p[i], b = p[i + 1 < n ? i + 1 : 0];
        struct edge *e = &ed[ne];
        top = minf(top, a.y); bot = maxf(bot, a.y); left = minf(left, a.x);
        if (absf(a.y - b.y) < 1e-4f) continue;
        e->w = a.y < b.y ? 1 : -1;
        if (a.y > b.y) { V2 t = a; a = b; b = t; }
        if (b.y < 0.0f || a.y > (f32)H) continue;
        e->y0 = a.y; e->y1 = b.y; e->dx = (b.x - a.x) / (b.y - a.y); e->x = a.x;
        ord[ne] = (uint16_t)ne;
        ne++;
    }
    if (!ne) return;
    for (i = 1; i < ne; i++) {                      /* by where they start */
        uint16_t k = ord[i];
        for (j = i; j > 0 && ed[ord[j - 1]].y0 > ed[k].y0; j--) ord[j] = ord[j - 1];
        ord[j] = k;
    }
    ylo = imax(0, ifloor(clampf(top, -9.0f, 999.0f))); yhi = imin(H - 1, ifloor(clampf(bot, -9.0f, 999.0f)));
    if (mode == DRY || mode == FILM) { if (mode == DRY) ramp(lut, 0, col); else ramp(lut, col, 0); }
    tu = hash32((uint32_t)(ifloor(left) >> 4) * 77u + (uint32_t)(ylo >> 4) * 991u + boil * 7919u);
    tv = (tu >> 16) << 16; tu <<= 16;
    for (y = ylo; y <= yhi; y++) {
        f32 yc = (f32)y + 0.5f;
        int nx = 0, wind = 0;
        uint16_t *row = fb + y * W;
        while (next < ne && ed[ord[next]].y0 <= yc) act[na++] = ord[next++];
        for (i = 0; i < na; ) {
            const struct edge *e = &ed[act[i]];
            if (e->y1 <= yc) { act[i] = act[--na]; continue; }
            if (nx < 24) {
                f32 x = e->x + (yc - e->y0) * e->dx;
                for (j = nx; j > 0 && xs[j - 1] > x; j--) { xs[j] = xs[j - 1]; ws[j] = ws[j - 1]; }
                xs[j] = x; ws[j] = e->w; nx++;
            }
            i++;
        }
        for (i = 0; i + 1 < nx; i++) {
            f32 xa = xs[i], xb = xs[i + 1];
            int x0, x1, x;
            wind += ws[i];
            if (!wind) continue;
            while (i + 2 < nx && wind + ws[i + 1] != 0) { i++; wind += ws[i]; xb = xs[i + 1]; }
            xa = clampf(xa, 0.0f, (f32)W); xb = clampf(xb, 0.0f, (f32)W);
            if (xb <= xa) continue;
            if (mode == FLAT) {
                f32 ca, cb;
                x0 = (int)xa; x1 = (int)xb;
                if (x0 == x1) { if (x0 < W) blend(row + x0, sp, (uint32_t)((xb - xa) * 32.0f)); continue; }
                ca = 1.0f - (xa - (f32)x0); cb = xb - (f32)x1;
                blend(row + x0, sp, (uint32_t)(ca * 32.0f));
                if (x1 < W && cb > 0.03f) blend(row + x1, sp, (uint32_t)(cb * 32.0f));
                for (x = x0 + 1; x < x1; x++) row[x] = v;
                continue;
            }
            x0 = (int)(xa + 0.5f); x1 = (int)(xb + 0.5f);
            if (mode == DRY) {                      /* the brush, along its direction; sparser towards the bottom */
                uint32_t a = tu + (uint32_t)(du * x0) - (uint32_t)(dv * y), b = tv + (uint32_t)(dv * x0) + (uint32_t)(du * y);
                int thr = (full ? 26 : 92) + (int)((yc - top) / (bot - top + 1.0f) * (full ? 44.0f : 76.0f));
                for (x = x0; x < x1; x++, a += (uint32_t)du, b += (uint32_t)dv) {
                    int q = ((int)BRUSH[(b >> 16 & 127u) << 7 | (a >> 16 & 127u)] - thr);
                    row[x] = lut[q < 0 ? 0 : q > 16 ? 16 : q];
                }
            } else if (mode == TINT) {
                uint16_t f = sw(tint_from);
                uint32_t a = tu + (uint32_t)(du * x0) - (uint32_t)(dv * y), b = tv + (uint32_t)(dv * x0) + (uint32_t)(du * y);
                for (x = x0; x < x1; x++, a += (uint32_t)du, b += (uint32_t)dv) if (row[x] == f && BRUSH[(b >> 16 & 127u) << 7 | (a >> 16 & 127u)] > 70) row[x] = v;
            } else {
                const uint8_t *t = DOT9 + ((y + tone_y) % 9) * 9;
                int m = (x0 + tone_x) % 9;
                if (mode == FILM) for (x = x0; x < x1; x++) { row[x] = lut[t[m]]; if (++m == 9) m = 0; }
                else for (x = x0; x < x1; x++) { if (t[m]) blend(row + x, sp, (uint32_t)t[m] * 2u); if (++m == 9) m = 0; }
            }
        }
    }
}

/* ---- one stroke, round at both ends ---- */
static f32 CH[66];                       /* sqrt(1 - i/64) */
static int ch_ready;
static inline f32 chord(f32 d, f32 r)
{
    f32 q = d * d / (r * r) * 64.0f;
    int i = (int)q;
    if (i > 63) i = 63;
    return r * (CH[i] + (CH[i + 1] - CH[i]) * (q - (f32)i));
}
static void capm(f32 x0, f32 y0, f32 x1, f32 y1, f32 r, uint32_t col, uint32_t noise)
{
    f32 ro = r + 0.5f, ri = maxf(r - 0.5f, 0.0f), dx, dy, len, nx, ny, peak = minf(1.0f, r * 2.0f), ig;
    uint32_t sp = SPREAD(col);
    uint16_t v = sw(col);
    int y, ya, yb;
    if (!ch_ready) { int i; for (i = 0; i <= 64; i++) CH[i] = sqrtfx(1.0f - (f32)i / 64.0f); CH[65] = 0.0f; ch_ready = 1; }
    if (y0 > y1) { f32 t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
    if (!(y1 + ro > 0.0f && y0 - ro < (f32)H && maxf(x0, x1) + ro > 0.0f && minf(x0, x1) - ro < (f32)W)) return;
    dx = x1 - x0; dy = y1 - y0; len = dx * dx + dy * dy;
    if (len < 0.01f) { nx = 0.0f; ny = 0.0f; len = 0.0f; } else { f32 q = rsqrtf(len); nx = -dy * q; ny = dx * q; }
    ig = dy > 0.001f ? dx / dy : 0.0f;
    ya = imax(0, ifloor(y0 - ro)); yb = imin(H - 1, ifloor(y1 + ro));
    for (y = ya; y <= yb; y++) {
        f32 yc = (f32)y + 0.5f, lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
        f32 da = yc - y0, db = yc - y1;
        uint16_t *row = fb + y * W;
        int k, x, xa, xb;
        for (k = 0; k < 2; k++) {
            f32 q = k ? ri : ro, h;
            if (q <= 0.0f) break;
            if (absf(da) < q) { h = chord(da, q); lo[k] = x0 - h; hi[k] = x0 + h; }
            if (absf(db) < q) { h = chord(db, q); lo[k] = minf(lo[k], x1 - h); hi[k] = maxf(hi[k], x1 + h); }
            if (len > 0.0f) {
                f32 ey = ny * q, ex = nx * q;       /* the two straight sides */
                if (dy > 0.001f) {
                    if (da >= ey && db <= ey) { h = x0 + ex + (da - ey) * ig; lo[k] = minf(lo[k], h); hi[k] = maxf(hi[k], h); }
                    if (da >= -ey && db <= -ey) { h = x0 - ex + (da + ey) * ig; lo[k] = minf(lo[k], h); hi[k] = maxf(hi[k], h); }
                }
            }
        }
        if (lo[0] > hi[0]) continue;
        xa = imax(0, ifloor(lo[0])); xb = imin(W - 1, ifloor(hi[0]));
        if (lo[1] > hi[1]) {                        /* only the soft rim: how near the middle of the line is */
            f32 mx = (lo[0] + hi[0]) * 0.5f, u = len > 0.0f ? sat(((mx - x0) * dx + da * dy) / len) : 0.0f;
            f32 ax = mx - x0 - u * dx, ay = da - u * dy, a = sat(ro - sqrtfx(ax * ax + ay * ay)) * peak;
            uint32_t al = (uint32_t)(a * 32.0f);
            if (al) for (x = xa; x <= xb; x++) {
                f32 e = minf((f32)x + 1.0f - lo[0], hi[0] - (f32)x);
                if (!noise || (hash32((uint32_t)(y * 251 + x) + boil * 65537u) & 255u) < noise) blend(row + x, sp, e < 1.0f ? (uint32_t)(maxf(e, 0.0f) * (f32)al) : al);
            }
            continue;
        }
        {
            f32 gl = 32.0f / maxf(1.0f, lo[1] - lo[0]), gr = 32.0f / maxf(1.0f, hi[0] - hi[1]);
            int ia = imax(xa, ifloor(lo[1] + 0.5f)), ib = imin(xb, ifloor(hi[1] - 0.5f));
            if (noise) {
                for (x = xa; x <= xb; x++) if ((hash32((uint32_t)(y * 251 + x) + boil * 65537u) & 255u) < noise) row[x] = v;
                continue;
            }
            for (x = xa; x < ia && x <= xb; x++) blend(row + x, sp, (uint32_t)clampf(((f32)x + 1.0f - lo[0]) * gl, 0.0f, 32.0f));
            for (; x <= ib; x++) row[x] = v;
            for (; x <= xb; x++) blend(row + x, sp, (uint32_t)clampf((hi[0] - (f32)x) * gr, 0.0f, 32.0f));
        }
    }
}
void g_cap(f32 x0, f32 y0, f32 x1, f32 y1, f32 r, Ink c) { capm(x0, y0, x1, y1, r, native(c), 0); }

/* ---- the hand ---- */
#define WMAX 330
static V2 wb[WMAX + 4] OM_POOL;
int g_wob(V2 *o, const V2 *p, int n, int closed, f32 a)
{
    int i, j, k = 0, e = n - (closed ? 0 : 1);
    for (i = 0; i < e && k < WMAX; i++) {
        V2 s = p[i], q = p[i + 1 < n ? i + 1 : 0];
        f32 dx = q.x - s.x, dy = q.y - s.y;
        int m = imax(1, (int)(sqrtfx(dx * dx + dy * dy) * (1.0f / 16.0f) + 0.5f));
        if (m > 24) m = 24;
        for (j = 0; j < m && k < WMAX; j++, k++) {
            f32 u = (f32)j / (f32)m;
            o[k].x = s.x + dx * u + g_r() * a;
            o[k].y = s.y + dy * u + g_r() * a;
        }
    }
    if (!closed && n > 0) { o[k].x = p[n - 1].x + g_r() * a; o[k].y = p[n - 1].y + g_r() * a; k++; }
    return k;
}
static void track(const V2 *p, int n, int closed, f32 w, uint32_t col, uint32_t noise)
{
    int i;
    if (g_idle) g_idle();
    if (n == 1) { capm(p[0].x, p[0].y, p[0].x, p[0].y, w * 0.5f, col, noise); return; }
    for (i = 0; i + 1 < n; i++) capm(p[i].x, p[i].y, p[i + 1].x, p[i + 1].y, w * 0.5f, col, noise);
    if (closed && n > 2) capm(p[n - 1].x, p[n - 1].y, p[0].x, p[0].y, w * 0.5f, col, noise);
}
void g_pen(const V2 *p, int n, int closed, f32 w, Ink c, f32 a)
{
    uint32_t col = native(c);
    if (c == BLACK && w >= 5.0f) { track(p, n, closed, w, col, 0); return; }     /* a rim under a line: the line's tremble is enough */
    track(wb, g_wob(wb, p, n, closed, a), closed, w, col, 0);
    if (w > 2.6f && w < 6.0f && c == WHITE) track(wb, g_wob(wb, p, n, closed, a * 0.9f), closed, w * 0.62f, col, 0);
}
void g_spray(const V2 *p, int n, int closed, f32 w, Ink c, f32 density, f32 a)
{
    track(wb, g_wob(wb, p, n, closed, a), closed, w, native(c), (uint32_t)(density * 255.0f));
}
static int off(const V2 *p, int n, f32 dx, f32 dy, f32 a)
{
    int i, k = g_wob(wb, p, n, 1, a);
    for (i = 0; i < k; i++) { wb[i].x += dx; wb[i].y += dy; }
    return k;
}
void g_paint(const V2 *p, int n, Ink c, f32 dx, f32 dy, f32 a)
{
    f32 x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
    int i, m = FLAT;
    if (!flat && c != BLACK && c != WHITE) {
        for (i = 0; i < n; i++) { x0 = minf(x0, p[i].x); x1 = maxf(x1, p[i].x); y0 = minf(y0, p[i].y); y1 = maxf(y1, p[i].y); }
        if (minf(x1 - x0, y1 - y0) >= 13.0f) m = DRY;
    }
    i = off(p, n, dx, dy, a);
    poly(wb, i, c, m);
}
void g_solid(const V2 *p, int n, Ink c) { poly(p, n, c, FLAT); }
void g_tone(f32 x, f32 y, f32 r) { tone_x = imod(ifloor(x), 9); tone_y = imod(ifloor(y), 9); if (absf(r - tone_r) > 0.02f) { tone_r = r; dot_ready = 0; } }
void g_film(const V2 *p, int n, Ink c) { int k = off(p, n, 0, 0, 0.8f); poly(wb, k, c, FILM); }
void g_tint(const V2 *p, int n, Ink from, Ink to) { tint_from = native(from); poly(p, n, to, TINT); }
void g_dots(const V2 *p, int n, Ink c) { poly(p, n, c, DOTS); }
V2 *g_ellp(f32 x, f32 y, f32 rx, f32 ry, int n)
{
    V2 *p = g_pts(n);
    int i;
    for (i = 0; i < n; i++) { p[i].x = x + rx * sint((f32)i / (f32)n + 0.25f); p[i].y = y + ry * sint((f32)i / (f32)n); }
    return p;
}
void g_ell(f32 x, f32 y, f32 rx, f32 ry, int n, f32 w, Ink c, f32 a) { g_pen(g_ellp(x, y, rx, ry, n), n, 1, w, c, a); }
void g_ellf(f32 x, f32 y, f32 rx, f32 ry, int n, Ink c, f32 dx, f32 dy, f32 a) { g_paint(g_ellp(x, y, rx, ry, n), n, c, dx, dy, a); }
void g_dot(f32 x, f32 y, f32 r, Ink c)
{
    if (r < 4.0f) capm(x + g_r() * r * 0.1f, y + g_r() * r * 0.1f, x, y, r, native(c), 0);
    else { int f = flat; flat = 1; g_ellf(x, y, r, r, 9, c, 0, 0, r * 0.12f); flat = f; }
}
void g_line(f32 x0, f32 y0, f32 x1, f32 y1, f32 w, Ink c, f32 a) { V2 p[2]; p[0].x = x0; p[0].y = y0; p[1].x = x1; p[1].y = y1; g_pen(p, 2, 0, w, c, a); }
static V2 *four(f32 x, f32 y, f32 w, f32 h) { V2 *p = g_pts(4); p[0].x = p[3].x = x; p[1].x = p[2].x = x + w; p[0].y = p[1].y = y; p[2].y = p[3].y = y + h; return p; }
void g_quad(f32 x, f32 y, f32 w, f32 h, Ink c, f32 a) { g_paint(four(x, y, w, h), 4, c, 0, 0, a); }
void g_box(f32 x, f32 y, f32 w, f32 h, int fill, Ink c, f32 lw, f32 a)
{
    V2 *p = four(x, y, w, h);
    if (fill) g_paint(p, 4, c, 1.0f, -0.6f, 0.6f);
    if (lw > 0.0f) g_pen(p, 4, 1, lw, WHITE, a);
}

/* ---- letters: strokes on a 5 x 7 grid ---- */
static const char *glyph(char c)
{
    static const char *const AZ[26] = {"060110304146 0343", "06003041423303 3344453606", "4130100105163645", "00063645413000", "40000646 0333", "400006 0333", "41301001051636454323", "0006 4046 0343", "0006", "4045361605", "0006 400346", "000646", "0600234046", "06004640", "100105163645413010", "06003041423303", "100105163645413010 2446", "06003041423303 2346", "413010010213334445361605", "0040 2026", "000516364540", "002640", "0006234640", "0046 4006", "002340 2326", "00400646"};
    static const char *const N[10] = {"100105163645413010", "0120 2026 0646", "01103041420646", "0110304142334445361605 1333", "36300444", "400002324345361605", "4130100105163645443303", "004016", "13020110304142331304051636454433", "4313020110304145361605"};
    if (c >= 'A' && c <= 'Z') return AZ[c - 'A'];
    if (c >= '0' && c <= '9') return N[c - '0'];
    switch (c) {
    case '-': return "0343";
    case '+': return "0343 2125";
    case '/': return "0640";
    case '#': return "1016 3036 0242 0444";
    case '%': return "0640 0000 4646";
    case '>': return "004306";
    case '<': return "400346";
    default: return "";
    }
}
static f32 adv(char c, f32 u) { return c == ' ' ? 3.0f * u : c == '.' || c == ':' ? 2.4f * u : c == 'I' ? 2.0f * u : 6.0f * u; }
f32 g_tw(const char *s, f32 u) { f32 w = -u; for (; *s; s++) w += adv(*s, u); return w; }
static f32 rc = 1.0f, rs, rx0, ry0;
static void say1(const char *s, f32 X, f32 y, f32 u, f32 w, uint32_t col)
{
    f32 h = u * 0.5f, a = minf(0.55f, u * 0.2f);
    for (; *s; s++) {
        const char *z = glyph(*s);
        f32 ox, oy, lx = 0, ly = 0;
        int first = 1;
        if (*s == '.' || *s == ':') {
            f32 r = w * 0.62f;
            if (*s == ':') capm(X + h, y + 2.5f * u, X + h, y + 2.5f * u, r, col, 0);
            { f32 px = X + h - rx0, py = y + (*s == ':' ? 6.0f : 6.5f) * u - ry0; f32 qx = rx0 + px * rc - py * rs, qy = ry0 + px * rs + py * rc; capm(qx, qy, qx, qy, r, col, 0); }
            X += adv(*s, u);
            continue;
        }
        if (*s == ' ') { X += 3.0f * u; continue; }
        ox = g_r() * a * 0.8f; oy = g_r() * a;
        for (; *z; ) {
            f32 gx, gy, qx, qy;
            if (*z == ' ') { z++; first = 1; continue; }
            gx = X + h + (f32)(z[0] - '0') * u + ox + g_r() * a - rx0;
            gy = y + h + (f32)(z[1] - '0') * u + oy + g_r() * a - ry0;
            qx = rx0 + gx * rc - gy * rs; qy = ry0 + gx * rs + gy * rc;
            if (!first) capm(lx, ly, qx, qy, w * 0.5f, col, 0);
            lx = qx; ly = qy; first = 0; z += 2;
        }
        X += adv(*s, u);
    }
}
void g_say(const char *s, f32 x, f32 y, f32 u, Ink c, int al, f32 halo)
{
    f32 w = maxf(1.45f, u * 1.25f);
    if (al) x -= g_tw(s, u) * (al == 1 ? 0.5f : 1.0f);
    if (halo > 0.0f) { uint32_t m = jq; say1(s, x, y, u, w + halo, 0); jq = m; }
    say1(s, x, y, u, w, native(c));
}
void g_sayr(const char *s, f32 x, f32 y, f32 u, Ink c, int al, f32 rot)
{
    rc = cosr(rot); rs = sinr(rot); rx0 = x; ry0 = y;
    g_say(s, x, y, u, c, al, 0.0f);
    rc = 1.0f; rs = 0.0f; rx0 = ry0 = 0.0f;
}
void g_sayh(const char *s, f32 x, f32 y, f32 u, Ink c, f32 rot, f32 halo)
{
    rc = cosr(rot); rs = sinr(rot); rx0 = x; ry0 = y;
    g_say(s, x, y, u, c, 0, halo);
    rc = 1.0f; rs = 0.0f; rx0 = ry0 = 0.0f;
}
char *g_num(char *d, int v)
{
    char b[12];
    int n = 0;
    if (v < 0) { *d++ = '-'; v = -v; }
    do b[n++] = (char)('0' + v % 10); while ((v /= 10) != 0);
    while (n) *d++ = b[--n];
    *d = 0;
    return d;
}

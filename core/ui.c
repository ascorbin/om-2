/* OM-2's pages and its panel */
#include "gfx.h"
#include "state.h"

enum { HOME, FX, KEYS, ENV, LFO, GLO, ARP, MIDIP, PLAYS, ROLL, TOOLS, TRACKS, TAPES, INTRO };
View vw;
#define G vw.g
#define SND (T->snd[G] & (NSND(G) - 1))
#define SET SL(G, SND)
static const char *sname(int g, int s) { return g == ORIG ? ON[s & 31] : SN[g][s & 15]; }
static const char *const *kname(void) { return KN[eid(vw.g, T->snd[vw.g] & (NSND(vw.g) - 1))]; }
static int page = INTRO, act = -1, oct, bars = 1, grab = -1, trk, rec, pick = -1, low = 52, lowg = -1, pinned, tape_at;
static struct { int t, n; } cur = {6, 0};
static f32 fade_t = 9;                              /* since the start went dark */
static f32 name_t, strip_t, toast_t, intro_t, list_t, zap;
static int intro_k;
static char toast[24];
static uint32_t down, tdown, now, last_ms, gen[8], saved[8];
static uint8_t urgent;
static int mst = -1, st_fps, st_pct, st_cores;
static uint32_t bdown;
void om_stats(int fps, int pct, int cores) { st_fps = fps; st_pct = pct; st_cores = cores; }

static void touched(void) { gen[om_cur]++; T->used |= 1; }
static char *str(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
void om_toast(const char *s) { int i; for (i = 0; i < 23 && s[i]; i++) toast[i] = s[i]; toast[i] = 0; toast_t = 1.1f; }
static void tnum(const char *a, int v, const char *b) { char s[24], *e = str(s, a); e = g_num(e, v); str(e, b); om_toast(s); }

/* ---- the notes: this side writes them, the sequencer only reads ---- */
#define UNDOS 4
static struct { uint16_t nn; uint32_t note[NMAX]; } un[UNDOS] OM_POOL;
static int un_n, un_at, un_tape;
static uint32_t clipb[NMAX / 2];
static int clip_n = -1;
static void keep(void)
{
    int i, k = un_at = (un_at + 1) % UNDOS;
    if (un_tape != om_cur) { un_n = 0; un_tape = om_cur; }
    if (un_n < UNDOS) un_n++;
    un[k].nn = T->nn;
    for (i = 0; i < T->nn; i++) un[k].note[i] = T->note[i];
}
static void undo(void)
{
    int i;
    if (!un_n || un_tape != om_cur) return;
    T->nn = 0;
    for (i = 0; i < un[un_at].nn; i++) T->note[i] = un[un_at].note[i];
    T->nn = un[un_at].nn;
    un_at = (un_at + UNDOS - 1) % UNDOS; un_n--;
    touched();
}
static int note_add(int g, int t, int l, int n, int v)
{
    if (T->nn >= NMAX) { om_toast("TAPE FULL"); return -1; }
    T->note[T->nn] = N_mk(g, t, l, n, v);
    T->nn++;
    touched(); T->used = 1;                          /* (2: a demo as it came; with a note changed it is one's own) */
    return T->nn - 1;
}
static void note_copy(uint32_t x, int t, int l) { int i = note_add(G, t, l, (int)N_N(x), (int)N_V(x)); if (i >= 0) T->note[i] = N_wp(T->note[i], (int)N_P(x)); }
static void note_del(int i) { T->note[i] = T->note[T->nn - 1]; T->nn--; touched(); T->used = 1; }
static int at(int g, int t, int n)                 /* the note under a place: one that begins there first */
{
    int i, b = -1;
    for (i = 0; i < T->nn; i++) {
        uint32_t x = T->note[i];
        if ((int)N_G(x) != g || (int)N_N(x) != n) continue;
        if ((int)N_T(x) == t) return i;
        if ((int)N_T(x) < t && (int)(N_T(x) + N_L(x)) > t) b = i;
    }
    return b;
}
static void set(int i, int t, int l, int n, int v)
{
    t = iclamp(t, 0, LEN - 1);
    T->note[i] = N_wp(N_mk((int)N_G(T->note[i]), t, iclamp(l, 1, imin(16, LEN - t)), iclamp(n, 0, 127), iclamp(v, 1, 127)), (int)N_P(T->note[i]));
    touched();
}
static void go_home(void)                          /* the cursor onto the group */
{
    int i;
    cur.n = G < 2 ? 0 : 60;
    if (G >= 2) for (i = 0; i < T->nn; i++) if ((int)N_G(T->note[i]) == G) { cur.n = (int)N_N(T->note[i]); break; }
}
static void group(int g)
{
    G = trk = g; name_t = 0; list_t = 0; strip_t = pinned ? 1e9f : 0; grab = -1; vw.nh = vw.eb = 0; vw.hit = 0;
    fig_clear();
    go_home();
}

/* ---- the settings pages ---- */
static const char *const NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char *const SCN[6] = {"CHROM", "MAJOR", "MINOR", "PENTA", "BLUES", "DORIAN"}, *const CHN[6] = {"OFF", "MIN", "MAJ", "MIN7", "MAJ7", "SUS4"};
static const char *const SHN[4] = {"SINE", "TRI", "RAMP", "SQUARE"}, *const TON[6] = {"PITCH", "KNOB 1", "KNOB 2", "LEVEL", "PAN", "LOWPASS"};
static const char *const MON[5] = {"OFF", "UP", "DOWN", "UP-DN", "RANDOM"}, *const RAN[4] = {"1/4", "1/8", "1/16", "1/32"};
typedef struct { const char *n; const char *const *list; int lo, hi, off; } Par;
static const char *const FXA[2] = {"EACH", "ALL"}, *const MXV[9] = {"100%", "90%", "80%", "70%", "60%", "50%", "40%", "30%", "20%"};
static const char *const KVN[10] = {"SOFT", "TOUCH", "HARD", "127", "112", "96", "80", "64", "48", "32"};
static const uint8_t KEYVEL[10] = {0, 0, 0, 127, 112, 96, 80, 64, 48, 32};
static const char *const MCH[17] = {"ALL", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"}, *const MBD[3] = {"OFF", "2", "12"}, *const ONF[2] = {"OFF", "ON"};
static uint8_t mopt[4];                             /* MIDI, from OM-1: channel, bend, wheel, pedal */
static uint32_t m_lit;                              /* the channels heard lately, and the last note */
static uint32_t m_at[16];
static int m_n = -1, m_v;
static uint8_t opt[4] = {0, 0, 3, 12};             /* PLAY, from OM-1: belongs to the FM-1, not to a tape */
static const Par PG[8][4] = {
    {{"ECHO", 0, 0, 100, 0}, {"SPACE", 0, 0, 100, 0}, {"FILTER", 0, 0, 100, -50}, {"PUMP", 0, 0, 100, 0}},
    {{"ROOT", NOTE, 0, 11, 0}, {"SCALE", SCN, 0, 5, 0}, {"GLIDE", 0, 0, 100, 0}, {"CHORD", CHN, 0, 5, 0}},
    {{"ATTACK", 0, 0, 100, 0}, {"DECAY", 0, 0, 100, 0}, {"SUSTAIN", 0, 0, 100, 0}, {"RELEASE", 0, 0, 100, 0}},
    {{"SHAPE", SHN, 0, 3, 0}, {"RATE", 0, 0, 100, 0}, {"DEPTH", 0, 0, 100, 0}, {"TO", TON, 0, 5, 0}},
    {{"TEMPO", 0, 60, 200, 0}, {"SWING", 0, 0, 100, 0}, {"TUNE", 0, 0, 100, -50}, {"BRIGHT", 0, 0, 100, 0}},
    {{"MODE", MON, 0, 4, 0}, {"RATE", RAN, 0, 3, 0}, {"RANGE", 0, 1, 3, 0}, {"GATE", 0, 0, 100, 0}},
    {{"CHAN", MCH, 0, 16, 0}, {"BEND", MBD, 0, 2, 0}, {"WHEEL", ONF, 0, 1, 0}, {"PEDAL", ONF, 0, 1, 0}},
    {{"FX", FXA, 0, 1, 0}, {"MAX VOL", MXV, 0, 8, 0}, {"KEY VEL", KVN, 0, 9, 0}, {"TRANSP", 0, 0, 24, -12}}};
static const char *const PT[8] = {"FX", "KEYS", "ENV", "LFO", "GLOBAL", "ARP", "MIDI", "PLAY"};
static int pget(int p, int i)
{
    switch (p) {
    case FX: return i == 0 ? T->echo[G] : i == 1 ? T->space[G] : i == 2 ? T->filter : T->pump;
    case KEYS: return i == 0 ? T->root : i == 1 ? T->scale : i == 2 ? T->glide[G] : T->chord[G];
    case ENV: return T->env[SET][i];
    case LFO: return T->lfo[SET][i];
    case GLO: return i == 0 ? T->tempo : i == 1 ? T->swing : i == 2 ? T->tune : om_bright;
    case MIDIP: return mopt[i];
    case PLAYS: return opt[i];
    default: return T->arp[G][i];
    }
}
static void fx_all(void) { int g; for (g = 0; g < NG; g++) { T->echo[g] = T->echo[G]; T->space[g] = T->space[G]; } }
static void pset(int p, int i, int v)
{
    uint8_t b = (uint8_t)v;
    switch (p) {
    case FX: *(i == 0 ? &T->echo[G] : i == 1 ? &T->space[G] : i == 2 ? &T->filter : &T->pump) = b; if (opt[0] && i < 2) fx_all(); break;
    case KEYS: *(i == 0 ? &T->root : i == 1 ? &T->scale : i == 2 ? &T->glide[G] : &T->chord[G]) = b; break;
    case ENV: T->env[SET][i] = b; break;
    case LFO: T->lfo[SET][i] = b; break;
    case GLO: if (i == 3) { om_bright = v; g_bright(v); } else *(i == 0 ? &T->tempo : i == 1 ? &T->swing : &T->tune) = b; break;
    case MIDIP: mopt[i] = b; eng_all_off(); eng_bend = 0; eng_wheel = 0; eng_pedal(0); return;
    case PLAYS: opt[i] = b; if (i == 1) eng_cap((100 - 10 * v) * 0.01f); if (i || !v) return; fx_all(); break;
    default: T->arp[G][i] = b; break;
    }
    touched();
}

/* ---- furniture ---- */
#define C0 (vw.hue[0])
#define C1 (vw.hue[1])
#define RED 0xFF1A1Au
static void say(const char *s, f32 x, f32 y, f32 u, uint32_t c, int al) { g_say(s, x, y, u, c, al, 0.0f); }
static int step_now(void) { return (int)vw.pos; }
static void ticks(void)
{
    int a = step_now() & ~15, i, j;
    uint32_t on = 0;
    for (j = 0; j < T->nn; j++) if ((int)N_G(T->note[j]) == G) if ((int)N_T(T->note[j]) >> 4 == a >> 4) on |= 1u << (N_T(T->note[j]) & 15u);
    for (i = 0; i < 16; i++) {
        f32 x = 12 + (f32)i * 14.4f + (f32)(i >> 2);
        if (vw.play && step_now() == a + i) g_dot(x, 232, 5.4f, C1);
        else g_dot(x, 232, on >> i & 1u ? 3.4f : 1.3f, WHITE);
    }
}
static void bar(f32 x, f32 y, f32 w, f32 h, const Par *p, int val, int on)
{
    uint32_t k = on ? C1 : C0;
    int n = p->hi - p->lo + (p->list ? 1 : 0), j;
    g_flat(1);
    if (p->list || n < 12) {
        f32 s;
        if (!p->list) n = p->hi;
        s = w / (f32)n;
        for (j = 0; j < n; j++) if (p->list ? j == val : j < val) g_quad(x + (f32)j * s, y, s, h, k, 0.5f);
        if (n < 9) for (j = 1; j < n; j++) g_line(x + (f32)j * s, y + h - 6, x + (f32)j * s, y + h, 1.3f, WHITE, 0.3f);
    } else if (p->off < 0) {
        f32 m = x + w / 2, e = x + w * (f32)val / (f32)p->hi;
        if (absf(e - m) > 1) g_quad(minf(m, e), y, absf(e - m), h, k, 0.8f);
        g_line(m, y - 3, m, y + h + 3, 2.4f, WHITE, 0.3f);
    } else {
        f32 v = (f32)(val - p->lo) / (f32)(p->hi - p->lo);
        if (v > 0.02f) g_quad(x + 1, y - 0.5f, w * v, h, k, 0.8f);
    }
    g_flat(0);
    g_box(x, y, w, h, 0, 0, 2.4f, 0.6f);
}
static void strips(void)
{
    static const Par KP = {"", 0, 0, 100, 0};
    int i;
    g_rect(0, 183, 240, 57, BLACK);
    for (i = 0; i < 4; i++) {
        f32 x = 6 + (f32)i * 58.5f;
        say(kname()[i], x + 26, 187, 1.15f, WHITE, 1);
        bar(x, 202, 52, 17, &KP, T->k[SET][i], act == i);
    }
}
static void four1(int i, const char *n, const char *v)
{
    f32 x = 4 + (f32)i * 58.5f;
    if (act == i) { g_flat(1); g_quad(x, 200, 56, 22, C0, 0.8f); g_flat(0); }
    else g_line(x + 2, 200, x + 54, 200, 1.8f, WHITE, 0.6f);
    say(v, x + 28, 206, 1.6f, WHITE, 1);
    say(n, x + 28, 226, 1.1f, WHITE, 1);
}
static void five1(int i, const char *n, const char *v)
{
    f32 x = 3 + (f32)i * 47;
    if (act == i) { g_flat(1); g_quad(x, 200, 45, 22, C0, 0.8f); g_flat(0); }
    else g_line(x + 2, 200, x + 43, 200, 1.8f, WHITE, 0.6f);
    say(v, x + 22.5f, 206.5f, 1.38f, WHITE, 1);
    say(n, x + 22.5f, 226, 1.05f, WHITE, 1);
}
static void head(const char *s, const char *r, f32 u) { say(s, 9, 10, u, WHITE, 0); if (r) say(r, 230, 15, 1.5f, C0, 2); }
static void mark(f32 x, f32 y) { g_dot(x, y, 6.4f, BLACK); g_ell(x, y, 6, 6, 10, 2.6f, WHITE, 0.7f); g_dot(x, y, 2.2f, C1); }

static int is_black(int n) { return 0x54A >> imod(n, 12) & 1; }

#define Y0 46.0f
#define Y1 122.0f
#define HH 76.0f
static f32 lfo_shape(int s, f32 x) { x = fr(x); return s == 0 ? sint(x) : s == 1 ? 1.0f - 4.0f * absf(fr(x - 0.25f + 1.0f) - 0.5f) : s == 2 ? 1.0f - 2.0f * x : x < 0.5f ? 1.0f : -1.0f; }
static f32 cv(int p, f32 x)
{
    if (p == LFO) return 0.5f + lfo_shape(pget(LFO, 0), x * (f32)(1 + pget(LFO, 1) / 16)) * (f32)pget(LFO, 2) / 210.0f;
    return 0.9f * (1.0f - (f32)T->pump / 100.0f * exp2x(-7.2f * fr(x * 4)));
}
static void curve(int p, int n)
{
    V2 *q = g_pts(n + 3);
    int i;
    q[0].x = 9; q[0].y = Y1; q[n + 2].x = 231; q[n + 2].y = Y1;
    for (i = 0; i <= n; i++) { q[i + 1].x = 9 + (f32)i / (f32)n * 222; q[i + 1].y = Y1 - sat(cv(p, (f32)i / (f32)n * 0.9999f)) * HH; }
    g_paint(q, n + 3, C0, 2, 1, 0.8f);
    g_pen(q + 1, n + 1, 0, 3.6f, WHITE, 0.6f);
}
static void settings(int p)
{
    f32 t = vw.t, x;
    int i;
    head(PT[p - FX], p == MIDIP ? 0 : GN[G], 3);
    if (p == ENV) {
        f32 a = 0.02f + (f32)pget(ENV, 0) * 0.0025f, d = 0.03f + (f32)pget(ENV, 1) * 0.003f, s = (f32)pget(ENV, 2) / 100, r = 0.03f + (f32)pget(ENV, 3) * 0.003f, X[5], Yv[5];
        V2 *q = g_pts(6);
        X[0] = 0; X[1] = a; X[2] = a + d; X[3] = X[2] + 0.18f; X[4] = X[3] + r;
        Yv[0] = 0; Yv[1] = 1; Yv[2] = Yv[3] = s; Yv[4] = 0;
        for (i = 0; i < 5; i++) { q[i].x = 9 + X[i] * 222; q[i].y = Y1 - Yv[i] * HH; }
        q[5].x = 231; q[5].y = Y1;
        g_paint(q, 5, C0, 2, -1.5f, 1.3f);
        g_pen(q, 6, 0, 3.8f, WHITE, 0.7f);
        x = fr(t * 0.55f);
        s = 0;
        for (i = 1; i < 5; i++) if (x <= X[i]) { s = Yv[i - 1] + (x - X[i - 1]) / (X[i] - X[i - 1] + 1e-6f) * (Yv[i] - Yv[i - 1]); break; }
        mark(9 + x * 222, Y1 - s * HH);
    } else if (p == LFO) {
        curve(LFO, pget(LFO, 0) > 1 ? 80 : 44);
        x = fr(t * 0.4f);
        mark(9 + x * 222, Y1 - cv(LFO, x) * HH);
    } else if (p == FX) {
        curve(FX, 64);
        for (i = 0; i < 4; i++) { int on = (step_now() >> 2 & 3) == i; g_line(12 + (f32)i * 55.5f, Y0 - 2, 12 + (f32)i * 55.5f, Y1, on ? 4.4f : 2.4f, on ? C1 : WHITE, 0.7f); }
        x = fr(vw.pos / 16);
        mark(9 + x * 222, Y1 - cv(FX, x) * HH);
    } else if (p == KEYS) {
        int n, w, pass, s = T->scale % 6, j;
        for (pass = 0; pass < 2; pass++) for (n = w = 0; n < 24; n++) {
            int on = 0, root = n % 12 == T->root;
            for (j = 0; j < SCALE_N[s]; j++) if (imod(n - T->root, 12) == SCALES[s][j]) on = 1;
            g_flat(1);
            if (!is_black(n)) {
                if (!pass) { x = 9 + (f32)w * 15.8f; g_box(x, Y0, 15.4f, HH, 1, on ? C0 : BLACK, 2, 0.5f); if (root) { g_dot(x + 7.7f, Y1 - 11, 5.4f, BLACK); g_dot(x + 7.7f, Y1 - 11, 4, C1); } }
                w++;
            } else if (pass) { x = 9 + (f32)w * 15.8f - 5.4f; g_box(x, Y0, 10.4f, HH * 0.58f, 1, on ? C1 : BLACK, 2, 0.4f); if (root) g_dot(x + 5, Y0 + HH * 0.45f, 3, BLACK); }
            g_flat(0);
        }
    } else if (p == GLO) fig_cloud(T->tempo);
    else if (p == PLAYS) fig_play(opt);
    else if (p == MIDIP) { for (i = 0, m_lit = 0; i < 16; i++) if (m_at[i] && now - m_at[i] < 400u) m_lit |= 1u << i; fig_midi(m_lit, m_n, m_v, mopt); }
    else {
        int m = T->arp[G][0], n = 4 * T->arp[G][2];
        f32 gt = clampf((f32)T->arp[G][3] / 100, 0.3f, 1);
        for (i = 0; i < 16; i++) {
            int j = !m ? 0 : m == 1 ? i % n : m == 2 ? n - 1 - i % n : m == 3 ? n - 1 - (int)absf((f32)(i % (2 * n - 2) - n + 1)) : (i * 7) % n;
            if (m || i % 4 == 0) { g_flat(1); g_box(10 + (f32)i * 13.9f, Y1 - 14 - (f32)j / (f32)imax(3, n - 1) * (HH - 16), maxf(4, 13.4f * gt), 11, 1, (step_now() & 15) == i ? C1 : C0, 2, 0.5f); g_flat(0); }
        }
        g_line(9, Y1 + 4, 231, Y1 + 3, 2.4f, WHITE, 0.7f);
    }
    for (i = 0; i < 4; i++) {
        const Par *a = &PG[p - FX][i];
        int v = pget(p, i), n;
        char s[10], *e = s;
        const char *q = s;
        x = 4 + (f32)i * 58.5f;
        if (a->list) q = a->list[iclamp(v, a->lo, a->hi)];
        else { if (v + a->off > 0 && a->off < 0) *e++ = '+'; g_num(e, v + a->off); }
        for (n = 0; q[n]; n++) ;
        say(q, x + 28, 137, n > 5 ? 1.35f : 2, WHITE, 1);
        bar(x + 3, 160, 50, 28, a, v, act == i);
        for (n = 0; a->n[n]; n++) ;
        say(a->n, x + 28, 199, n > 6 ? 1.12f : 1.25f, WHITE, 1);
    }
    ticks();
}

/* ---- SEQ: the pianoroll ---- */
static void nname(char *d, int n) { d = str(d, NOTE[imod(n, 12)]); g_num(d, n / 12 - 1); }
static void roll(void)
{
    int dr = G < 2, N = 16 * imin(bars, T->bars), rows = dr ? 8 : 16, b0 = cur.t / N * N, i, s, hit = grab >= 0 ? grab : at(G, cur.t, cur.n), hn, lo;
    f32 x0 = dr ? 48 : 26, Y = 34, HT = 124, w = (236 - x0) / (f32)N, h = HT / (f32)rows, t = vw.t, y, a, b, cw, cy, cl_, e;
    char st[24], *q;
    if (!dr) {
        if (lowg != G) { int mn = 128, mx = -1; for (i = 0; i < T->nn; i++) if ((int)N_G(T->note[i]) == G) { mn = imin(mn, (int)N_N(T->note[i])); mx = imax(mx, (int)N_N(T->note[i])); } low = mx >= 0 ? (mn + mx) / 2 - 7 : 52; lowg = G; }
        low = iclamp(low, cur.n - 14, cur.n - 1);
    } else lowg = G;
    lo = dr ? 0 : low;
#define YY(n) (Y + HT - (f32)((n) - lo + 1) * h)
#define XX(s) (x0 + ((s) - (f32)b0) * w)
    say(GN[G], 7, 8, 2.4f, WHITE, 0);
    q = str(st, "BAR "); q = g_num(q, cur.t / 16 + 1); *q++ = '/'; g_num(q, T->bars);
    say(st, 232, 12, 1.4f, WHITE, 2);
    if (rec) g_dot(160, 17, 5 + sinr(t * 8), RED); else say(sname(G, SND), 18 + g_tw(GN[G], 2.4f), 14, 1.15f, WHITE, 0);
    g_flat(1);
    for (i = 0; i < rows; i++) {
        int n = lo + i, me = cur.n == n, dk = is_black(n);
        y = YY(n);
        if (dr) { if (me) g_quad(1, y + 1, 44, h - 3, C0, 0.6f); say(LANE[G][i], 4, y + 4.5f, 1.1f, WHITE, 0); }
        else {
            g_quad(2, y + 0.8f, dk ? 12 : 21, h - 1.6f, me ? C1 : dk ? BLACK : WHITE, 0.35f);
            if (dk && !me) g_line(2, y + h / 2, 13, y + h / 2, 1.3f, WHITE, 0.3f);
            if (imod(n, 12) == 0) say("C", 14, y + 0.8f, 0.85f, BLACK, 0);
            if (me) g_dot(29, y + h / 2, 2.2f, WHITE);
        }
        for (s = 0; s < N; s += N > 16 ? 2 : 1) { int z = s % 4 ? 1 : 2; g_rect((int)XX((f32)(b0 + s)), (int)(y + h / 2) - z / 2, z, z, s % 4 ? 0x777777 : WHITE); }
    }
    { V2 p[3]; p[0].x = p[1].x = x0 - 1.5f; p[0].y = Y; p[1].y = p[2].y = Y + HT; p[2].x = 237; g_pen(p, 3, 0, 2.4f, WHITE, 0.6f); }
    for (i = 4; i < N; i += 4) g_line(XX((f32)(b0 + i)), Y + HT - 5, XX((f32)(b0 + i)), Y + HT, 2, WHITE, 0.3f);
    for (i = 0; i < T->nn; i++) {
        uint32_t n = T->note[i];
        int nt = (int)N_T(n), nl = (int)N_L(n), nn = (int)N_N(n);
        if ((int)N_G(n) != G || nt + nl <= b0 || nt >= b0 + N || nn < lo || nn >= lo + rows) continue;
        a = maxf(x0, XX((f32)nt) + 0.8f); b = minf(238, XX((f32)(nt + nl)) - 1);
        if (N_P(n)) {                                  /* a doubtful one: only as full as it is likely */
            f32 y0 = YY(nn) + (dr ? 2 : 0.4f), hh = h - (dr ? 4 : 0.8f), k = (f32)PROB[N_P(n)] * 0.01f;
            uint32_t c = vw.play && vw.pos >= (f32)nt && vw.pos < (f32)(nt + nl) ? WHITE : i == hit ? C1 : C0;
            g_box(a, y0, b - a, hh, 1, BLACK, 0, 0.3f);
            g_quad(a, y0 + hh * (1 - k), b - a, hh * k, c, 0.3f);
            g_box(a, y0, b - a, hh, 0, 0, 1.4f, 0.45f);
            continue;
        }
        g_box(a, YY(nn) + (dr ? 2 : 0.4f), b - a, h - (dr ? 4 : 0.8f), 1, vw.play && vw.pos >= (f32)nt && vw.pos < (f32)(nt + nl) ? WHITE : i == hit ? C1 : C0, dr ? 2.2f : 1.8f, 0.45f);
    }
    g_flat(0);
    hn = hit >= 0;
    cw = XX((f32)(hn ? (int)N_T(T->note[hit]) : cur.t)); cl_ = (f32)(hn ? (int)N_L(T->note[hit]) : 1) * w; cy = YY(cur.n); e = 3 + (grab >= 0 ? 2 : sinr(t * 6));
    for (i = 0; i < 4; i++) {
        V2 p[3];
        f32 u = i & 1 ? -1 : 1, v = i & 2 ? -1 : 1, px = i & 1 ? cw + cl_ + e : cw - e, py = i & 2 ? cy + h + e - 1 : cy - e + 1;
        p[0].x = px + u * 5; p[0].y = py; p[1].x = px; p[1].y = py; p[2].x = px; p[2].y = py + v * 5;
        g_pen(p, 3, 0, 2.6f, C1, 0.3f);
    }
    if (vw.play && vw.pos >= (f32)b0 && vw.pos < (f32)(b0 + N)) g_line(XX(vw.pos), Y - 4, XX(vw.pos), 194, 2.6f, WHITE, 0.8f);
    say("VEL", 4, 174, 1.15f, WHITE, 0);
    for (i = 0; i < T->nn; i++) {
        uint32_t n = T->note[i];
        f32 z;
        if ((int)N_G(n) != G || (int)N_T(n) < b0 || (int)N_T(n) >= b0 + N || (dr && (int)N_N(n) != cur.n)) continue;
        z = (f32)N_V(n) / 127 * 27; a = XX((f32)N_T(n)) + w / 2;
        g_line(a, 193, a, 193 - z, i == hit ? 4.5f : 2.4f, i == hit ? C1 : WHITE, 0.4f);
        g_dot(a, 193 - z, i == hit ? 4.4f : 3, i == hit ? C1 : WHITE);
    }
    q = g_num(st, cur.t / 4 % 4 + 1); *q++ = '.'; g_num(q, cur.t % 4 + 1);
    five1(0, "TIME", st);
    if (dr) { for (i = 0; i < 5 && LANE[G][cur.n & 7][i]; i++) st[i] = LANE[G][cur.n & 7][i]; st[i] = 0; } else nname(st, cur.n);
    five1(1, dr ? "DRUM" : "NOTE", st);
    if (hn) { q = g_num(st, (int)N_L(T->note[hit])); str(q, "/16"); } else str(st, "-");
    five1(2, "LENGTH", st);
    if (hn) g_num(st, (int)N_V(T->note[hit])); else str(st, "-");
    five1(3, "VELO", st);
    if (hn) str(g_num(st, PROB[N_P(T->note[hit])]), "%"); else str(st, "-");
    five1(4, "PROB", st);
    if (grab >= 0) { g_flat(1); g_box(64, 80, 122, 28, 1, C1, 3, 0.5f); g_flat(0); say("MOVE NOTE", 125, 88, 1.6f, BLACK, 1); }
}

/* ---- SEQ: the tools ---- */
static const char *const TOOL[8] = {"COPY", "PASTE", "DOUBLE", "CLEAR", "UNDO", "QUANT", "HUMAN", "REVERSE"};
static uint32_t tk;
static void L3(int n, f32 ax, f32 ay, f32 bx, f32 by, f32 cx, f32 cy, f32 w) { V2 p[3]; p[0].x = ax; p[0].y = ay; p[1].x = bx; p[1].y = by; p[2].x = cx; p[2].y = cy; g_pen(p, n, 0, w, tk, 0.6f); }
static void rbox(f32 x, f32 y, f32 w, f32 h, int fill, uint32_t c, f32 lw)
{
    V2 p[4];
    p[0].x = p[3].x = x; p[1].x = p[2].x = x + w; p[0].y = p[1].y = y; p[2].y = p[3].y = y + h;
    if (fill) g_paint(p, 4, c, 0, 0, 0.5f);
    g_pen(p, 4, 1, lw, tk, 0.6f);
}
static void tools(void)
{
    int i, j;
    char s[12];
    g_num(str(s, "BAR "), cur.t / 16 + 1);
    head("EDIT", s, 3);
    g_flat(1);
    for (i = 0; i < 8; i++) {
        f32 x = 6 + (f32)(i & 3) * 58, y = 45 + (f32)(i >> 2) * 84, X = x + 27, Y = y + 31;
        int a = pick == i;
        uint32_t nc = a ? BLACK : C0;
        g_box(x, y, 54, 78, a, C1, 3, 0.9f);
        tk = a ? BLACK : WHITE;
        g_num(s, i + 1);
        say(s, x + 6, y + 6, 1.25f, tk, 0);
        say(TOOL[i], X, y + 62, 1.1f, tk, 1);
#define NB(q, r, w) rbox(X + (q), Y + (r), w, 7, 1, nc, 1.8f)
        switch (i) {
        case 0: rbox(X - 14, Y - 10, 17, 21, 0, 0, 2.4f); rbox(X - 5, Y - 4, 18, 22, 1, C0, 3); break;
        case 1: rbox(X - 12, Y - 8, 24, 26, 1, C0, 3); g_quad(X - 6, Y - 13, 12, 9, tk, 0.5f); break;
        case 2: NB(-21, -7, 8); NB(-13, 5, 8); NB(3, -7, 8); NB(11, 5, 8); L3(2, X - 1, Y - 13, X - 1, Y + 18, 0, 0, 1.8f); break;
        case 3: L3(2, X - 12, Y - 9, X + 12, Y + 14, 0, 0, 4.5f); L3(2, X + 11, Y - 9, X - 12, Y + 15, 0, 0, 4.5f); break;
        case 4: L3(3, X - 12, Y, X + 5, Y - 1, X + 13, Y + 6, 3.6f); L3(3, X + 13, Y + 6, X + 5, Y + 14, X - 6, Y + 14, 3.6f); L3(3, X - 5, Y - 8, X - 13, Y, X - 4, Y + 7, 3.6f); break;
        case 5: case 6: for (j = 0; j < 4; j++) L3(2, X - 19 + (f32)j * 12, Y - 12, X - 19 + (f32)j * 12, Y + 17, 0, 0, 1.4f); NB(i == 6 ? -14.0f : -19.0f, -8, 9); NB(i == 6 ? -10.0f : -7.0f, 6, 9); NB(i == 6 ? 9.0f : 5.0f, -1, 9); break;
        default: L3(2, X - 13, Y + 3, X + 13, Y + 3, 0, 0, 4); L3(3, X - 5, Y - 6, X - 14, Y + 3, X - 4, Y + 12, 4); break;
        }
    }
    g_flat(0);
    say("WHITE KEYS 1-8", 120, 218, 1.4f, WHITE, 1);
}

/* ---- SEQ held: the tracks ---- */
static int lightish(uint32_t c) { return (c >> 16 & 255u) * 3u + (c >> 8 & 255u) * 6u + (c & 255u) > 1500u; }
#define RH 20.2f
static void tracks(void)
{
    uint32_t own0 = C0;
    char s[16];
    int i, j, mn[NG], mx[NG];
    f32 sx = 156.8f / (f32)LEN;
    str(g_num(s, T->tempo), " BPM");
    head("TRACKS", s, 2.6f);
    for (i = 0; i < NG; i++) { mn[i] = 128; mx[i] = 0; }
    for (j = 0; j < T->nn; j++) { i = (int)N_G(T->note[j]) % NG; mn[i] = imin(mn[i], (int)N_N(T->note[j])); mx[i] = imax(mx[i], (int)N_N(T->note[j])); }
    g_flat(1);
    for (i = 0; i < NG; i++) {
        f32 y = 33 + (f32)i * RH;
        int se = trk == i, q = T->mute[i] || (om_solo >= 0 && om_solo != i), dark = se && lightish(hue_of(i, 0));
        uint32_t c = hue_of(i, 0), k = dark ? BLACK : WHITE;
        if (se) g_quad(2, y, 72, 18.4f, c, 0.8f);
        say(GN[i], 6, y + 5.4f, 1.35f, k, 0);
        if (q) g_line(4, y + 10.4f, 44, y + 8.4f, 2.4f, k, 0.7f);
        if (om_solo == i) say("S", 60, y + 5.4f, 1.3f, k, 0);
        else for (j = 0; j < 4; j++) { f32 a = 52 + (f32)j * 5; g_line(a, y + 14.6f, a, y + 14.6f - (T->vol[i] > j * 25 ? 3 + (f32)j * 2.4f : 0), 2, k, 0.2f); }
        g_line(78, y + 19.2f, 237, y + 19.2f, 1.1f, WHITE, 0.4f);
    }
    g_flat(0);
    for (j = 0; j < T->nn; j++) {
        uint32_t n = T->note[j];
        int nt = (int)N_T(n), nl = (int)N_L(n), q, on;
        f32 a, b;
        if (nt >= LEN) continue;
        i = (int)N_G(n) % NG;
        q = T->mute[i] || (om_solo >= 0 && om_solo != i);
        on = vw.play && !q && vw.pos >= (f32)nt && vw.pos < (f32)(nt + nl);
        a = 80 + (f32)nt * sx; b = 33 + (f32)i * RH + 16.6f - (f32)((int)N_N(n) - mn[i]) / (f32)imax(1, mx[i] - mn[i]) * 13.2f;
        g_cap(a + 1.4f, b, a + maxf(1.6f, (f32)nl * sx - 2.4f), b, on ? 2.2f : q ? 0.55f : 1.3f, on ? WHITE : hue_of(i, 0));
    }
    C0 = own0;
    if (vw.play) g_line(80 + vw.pos * sx, 32, 80 + vw.pos * sx, 195, 2.6f, WHITE, 0.7f);
    g_num(s, trk + 1); four1(0, "TRACK", s);
    four1(1, "MUTE", T->mute[trk] ? "ON" : "OFF");
    four1(2, "SOLO", om_solo == trk ? "ON" : "OFF");
    g_num(s, T->vol[trk]); four1(3, "VOLUME", s);
}

/* ---- HOME held: the eight tapes ---- */
static const char *const CLN[3] = {"CLICK REC", "CLICK ON", "CLICK OFF"};
#define DEMO_C 0x00C8F0u                          /* a demo's colour */
static f32 ca, sa, cz;
static V2 *cq(int n, const f32 *v)
{
    V2 *p = g_pts(n);
    int i;
    for (i = 0; i < n; i++) { f32 x = v[2 * i], y = v[2 * i + 1]; p[i].x = 120 + (x * ca - y * sa) * (1 + x * 0.0006f * cz); p[i].y = 70 + x * sa + y * ca - (vw.play ? vw.pump * 2 : 0); }
    return p;
}
static void cassettes(void)
{
    static const f32 B[] = {-86, -50, -80, -56, 80, -56, 86, -50, 86, 48, 80, 54, -80, 54, -86, 48}, B2[] = {-86, 30, 86, 30, 86, 48, 80, 54, -80, 54, -86, 48}, LB[] = {-74, -44, 74, -44, 74, 30, -74, 30}, WN[] = {-54, -14, 54, -14, 54, 18, -54, 18}, TR[] = {-54, 52, -44, 35, 44, 35, 54, 52}, O1[] = {-66, -37}, O2[] = {66, -35.4f};
    const Tape *d = &om_tapes[tape_at];
    f32 t = vw.t, a = sinr(t * 0.8f) * 0.05f, q = vw.pos / (f32)LEN;
    int u = d->used, i, j;
    char s[32], *e;
    V2 *p;
    ca = cosr(a); sa = sinr(a); cz = sinr(t * 0.6f);
    if (u & 2) C0 = DEMO_C;
    p = cq(8, B); g_paint(p, 8, u ? C0 : BLACK, 2, -1.5f, 1.3f);
    if (u) g_film(cq(6, B2), 6, C0);
    g_pen(p, 8, 1, 4.4f, WHITE, 0.7f);
    p = cq(4, LB); g_flat(1); g_paint(p, 4, u ? C1 : BLACK, 1, 0, 0.8f); g_flat(0); g_pen(p, 4, 1, 3, WHITE, 0.7f);
    p = cq(4, WN); g_paint(p, 4, BLACK, 0, 0, 0.5f); g_pen(p, 4, 1, 3, WHITE, 0.7f);
    g_pen(cq(4, TR), 4, 0, 2.8f, WHITE, 0.7f);
    for (i = 0; i < 2; i++) {
        f32 c[2], r = u ? 11 + 5 * (i ? q : 1 - q) : 0, cx, cy;
        c[0] = i ? 31.0f : -31.0f; c[1] = 2;
        p = cq(1, c); cx = p->x; cy = p->y;
        g_flat(1);
        if (u) g_ellf(cx, cy, r, r, 16, 0x7A1248, 0, 0, 0.5f);
        g_flat(0);
        g_dot(cx, cy, 9, BLACK);
        g_ell(cx, cy, 8.6f, 8.6f, 12, 2.8f, WHITE, 0.7f);
        for (j = 0; j < 3; j++) { f32 z = (f32)j / 3 * PI + vw.reel * 2.4f, x1 = cosr(z) * 5.6f, y1 = sinr(z) * 5.6f; g_line(cx - x1, cy - y1, cx + x1, cy + y1, 1.8f, WHITE, 0.3f); }
        g_dot(cx, cy, 2, BLACK);
    }
    g_num(str(s, "TAPE "), tape_at + 1);
    p = cq(1, O1); g_sayr(s, p->x, p->y, 1.95f, u ? BLACK : WHITE, 0, a);
    if (u) str(g_num(s, d->tempo), " BPM"); else { str(s, "EMPTY"); }
    p = cq(1, O2); g_sayr(s, p->x - ca * g_tw(s, 1.55f), p->y - sa * g_tw(s, 1.55f), 1.55f, u ? BLACK : WHITE, 0, a);
    if (eng_tape_next() >= 0) str(s, "NEXT BAR");
    else {
        e = g_num(str(s, "SWING "), d->swing); e = g_num(str(e, "  "), d->bars); e = str(e, d->bars > 1 ? " BARS  " : " BAR  "); str(e, CLN[d->click % 3]);
    }
    say(s, 120, 133, 1.3f, WHITE, 1);
    g_flat(1);
    for (i = 0; i < 8; i++) {
        f32 x = 5 + (f32)(i & 3) * 58.5f, y = 151 + (f32)(i >> 2) * 43;
        int se = i == tape_at;
        const Tape *z = &om_tapes[i];
        uint32_t k = se ? BLACK : WHITE;
        g_box(x, y, 54, 37, se || z->used, se ? C1 : z->used & 2 ? DEMO_C : 0xFF3CA6, z->used || se ? 2.8f : 1.5f, 0.8f);
        g_num(s, i + 1);
        say(s, x + 6, y + 6, 1.6f, k, 0);
        if (z->used) {
            g_num(s, z->tempo);
            say(s, x + 49, y + 7, 1.15f, k, 2);
            for (j = 16; j < 39; j += 22) { g_ell(x + (f32)j, y + 26, 5.4f, 5.4f, 10, 2.2f, k, 0.4f); g_dot(x + (f32)j, y + 26, 1.4f, k); }
            g_line(x + 21, y + 21, x + 33, y + 21, 1.8f, k, 0.3f);
        } else g_line(x + 18, y + 25, x + 36, y + 25, 2, k, 0.7f);
    }
    g_flat(0);
}

/* ---- ORIG: its four banks, while ALGORITHM turns ---- */
static void listing(void)
{
    static const uint32_t BC[4] = {0xFFC400, 0xFFD000, 0xFF14A0, 0xFF7A00};
    int b = SND >> 3, j;
    char s[4];
    g_fill(BLACK);
    g_flat(1);
    for (j = 0; j < 4; j++) {
        f32 x = 4 + (f32)j * 58.5f;
        if (j == b) g_quad(x, 6, 56, 34, BC[b], 0.8f); else g_line(x + 2, 40, x + 54, 40, 1.8f, WHITE, 0.6f);
        s[0] = (char)('A' + j); s[1] = 0;
        say(s, x + 28, 10, 2, j == b ? BLACK : WHITE, 1); say(BANK[j], x + 28, 29, 1.15f, j == b ? BLACK : WHITE, 1);
    }
    for (j = 0; j < 8; j++) {
        f32 y = 50 + (f32)j * 23;
        int on = (SND & 7) == j;
        if (on) g_quad(4, y - 3.5f, 232, 21, WHITE, 0.8f);
        g_num(s, j + 1);
        say(s, 11, y + 1.5f, 1.7f, on ? BLACK : BC[b], 0);
        say(sname(ORIG, b * 8 + j), 38, y + 1.5f, 1.8f, on ? BLACK : WHITE, 0);
    }
    g_flat(0);
}

/* ---- the start: a storm. Each note of the bass is a flash, a crack and a roll of thunder ---- */
static const struct { uint8_t t, n; f32 z; } TUNE[4] = {{1, 33, 0.6f}, {5, 40, 0.5f}, {9, 45, 0.6f}, {14, 33, 1.0f}};
#define TICK 0.121f                                /* a sixteenth at 124 */
static void storm(f32 dt)
{
    zap *= exp2x(-9.0f * dt);
    if (intro_k < 4 && intro_t >= (f32)TUNE[intro_k].t * TICK) {
        f32 z = TUNE[intro_k].z;
        eng_ring(SUB, 2, TUNE[intro_k].n, 84 + (int)(z * 36), intro_k == 3 ? 24 : 4);
        eng_storm(z, z * 0.75f);
        if (intro_k == 3) eng_ring(0, 1, 0, 118, 1);
        zap = intro_k == 3 ? 1.35f : 1;
        intro_k++;
    }
}
void om_restart(void) { page = INTRO; intro_t = 0; intro_k = 0; zap = 0; }

/* ---- a frame ---- */
/* a group's name, big, going up to the right */
static void title(const char *n) { f32 a = -0.17f; g_sayh(n, 9, 13 + g_tw(n, 5) * 0.17f, 5, WHITE, a, 10); }
static void ground_strip(void) { if (strip_t <= 0 && fig_ground() != BLACK) g_rect(0, 222, 240, 18, BLACK); }
static int fbi;
const uint16_t *om_frame(uint32_t ms)
{
    uint32_t dms = ms - last_ms;
    f32 dt = (f32)(dms > 100u ? 100u : dms) * 0.001f;
    int g, n, v, i, was = vw.play;
    char s[12];
    last_ms = ms;
    om_input(ms);
    vw.play = eng_playing();
    if (was && !vw.play) rec = 0;
    vw.pos = eng_pos();
    if (vw.play) vw.reel = fmodp(vw.reel + dt, 1000.0f);
    vw.t += dt; if (vw.t > 7200.0f) vw.t -= 7200.0f;
    name_t += dt;
    vw.hit *= exp2x(-8.6f * dt); vw.pump *= exp2x(-10.0f * dt);
    if (!pinned) strip_t = maxf(0, strip_t - dt);
    toast_t -= dt;
    if (eng_tape_next() < 0 && page != TAPES) tape_at = om_cur;
    while (eng_heard(&g, &n, &v)) {
        if (g == 0 && n == 0) vw.pump = 1;
        if (v & 128) {                                 /* the arpeggio plays: REC writes it down */
            int st = v >> 8 & 127;
            if (rec && vw.play && (i = at(g, st, n), i < 0 || (int)N_T(T->note[i]) != st)) { om_editing = 1; note_add(g, st, 1, n, v & 127); eng_skip(g, n, st); om_editing = 0; }
        }
        v &= 127;
        if (g == G && page == HOME) { vw.hit = 0.45f + (f32)v / 230.0f; vw.nh++; fig_strike(n, v); }
        else if (g == G) vw.nh++;
    }
    fig_step(dt);
    for (i = 0; i < 4; i++) vw.k[i] = T->k[SET][i];
    if (page == TAPES) { C0 = 0xFF3CA6; C1 = 0xFFC400; } else { C0 = hue_of(G, 0); C1 = hue_of(G, 1); if (C1 == C0) C1 = 0xFFEE3C; if (G == ORIG && page != HOME && SND >> 2 == 2) { C0 = 0x3C64FF; C1 = 0xFFD000; } }

    fbi ^= 1;
    g_target(fbi);
    g_start(vw.t);
    g_tone(vw.t * 11, vw.t * 7 - vw.hit * 9, 1.5f + 0.35f * sinr(vw.t * 2.6f) + vw.hit * 0.75f);
    fade_t = minf(9, fade_t + dt);
    g_fade(page == INTRO ? (3.2f - intro_t) / 0.75f : fade_t / 0.7f);
    g_fill(BLACK);
    if (page == INTRO) {
        intro_t += dt;
        storm(dt);
        fig_intro(zap, intro_k);
        if (intro_t > 3.2f) { page = HOME; name_t = 0; fade_t = 0; }
    } else if (page == HOME) {
        int big = name_t < 1.8f;
        if (list_t > 0) { list_t -= dt; name_t = 0; listing(); }
        else {
        fig_draw();
        if (big) {
            title(GN[G]);
            str(g_num(str(g_num(s, G + 1), "/"), NG), "");
            g_say(s, 231, 12, 1.6f, WHITE, 2, 5);
        }
        if (strip_t > 0) strips(); else if (big) { g_say(sname(G, SND), 9, 206, 2, WHITE, 0, 7); str(g_num(str(g_num(s, SND + 1), "/"), NSND(G)), ""); g_say(s, 231, 208, 1.6f, WHITE, 2, 6); }
        ground_strip();
        ticks();
        }
        if (rec) g_dot(228, 40, 5, RED);
    } else if (page <= PLAYS) settings(page);
    else if (page == ROLL) roll();
    else if (page == TOOLS) tools();
    else if (page == TRACKS) tracks();
    else cassettes();
    if (toast_t > 0) {
        f32 w = g_tw(toast, 2.2f) + 26;
        g_flat(1); g_box(120 - w / 2, 98, w, 36, 1, 0xFFC400, 4, 1); g_flat(0);
        say(toast, 120, 108, 2.2f, BLACK, 1);
    }
    return om_fb[fbi];
}

/* the tape's length: twice or half; what is there goes on into new bars that are still empty, and nothing cut off is lost */
static void length(int d)
{
    int n = T->nn, i, a = T->bars * 16, b = iclamp(d > 0 ? T->bars * 2 : T->bars / 2, 1, 8) * 16, was = 0, in = 0;
    if (a == b) return;
    for (i = 0; i < n; i++) { was |= (int)N_T(T->note[i]) >= a && (int)N_T(T->note[i]) < b; in += (int)N_T(T->note[i]) < a; }
    if (b > a && !was && n + in <= NMAX) {
        for (i = 0; i < n; i++) if ((int)N_T(T->note[i]) < a) { uint32_t x = T->note[i]; T->note[T->nn] = N_wp(N_mk((int)N_G(x), (int)N_T(x) + a, (int)N_L(x), (int)N_N(x), (int)N_V(x)), (int)N_P(x)); T->nn++; }
    }
    T->bars = (uint8_t)(b / 16);
    cur.t = imod(cur.t, b); grab = -1;
    touched();
}
/* a whole tape cleared, and back again: one is kept for that */
static Tape spare OM_POOL, fresh OM_POOL;
static int spare_i = -1;
static void put_tape(Tape *t, const Tape *s)          /* (the sound goes on reading: no moment without a tempo) */
{
    uint32_t k, a = (uint32_t)((uint8_t *)&t->nn - (uint8_t *)t);
    t->nn = 0;
    for (k = 0; k < sizeof(Tape); k++) if (k != a && k != a + 1) ((uint8_t *)t)[k] = ((const uint8_t *)s)[k];
    t->nn = s->nn;
    gen[om_cur]++; grab = -1; cur.t = 0;
}
static void tape_clear(void)
{
    int i = page == TAPES ? tape_at : om_cur;          /* (the one the page shows, also while it waits for the bar) */
    Tape *t = &om_tapes[i];
    if (!t->used && !t->nn) { om_toast("EMPTY"); return; }
    spare = *t; spare_i = i;
    tape_new(&fresh, 0);
    put_tape(t, &fresh);
    if (i != om_cur) { gen[om_cur]--; gen[i]++; } else un_n = 0;
    om_toast("TAPE CLEARED");
}

/* ---- the panel ---- */
static void skip_intro(void) { page = HOME; fade_t = 9; name_t = 0; eng_all_off(); eng_storm(-1, 0); }
static void leave(int p) { page = page == p ? HOME : p; act = -1; grab = -1; if (page == HOME) name_t = 0; }
static void encoder(int e, int st)
{
    int p = page, d = st > 0 ? 1 : -1, n = st > 0 ? st : -st, hit, c, i;
    if (e < 0 || e >= NENC || !st) return;
    if (n > 24) n = 24;
    if (p == INTRO) { skip_intro(); p = HOME; }
    c = e - E_K1;
    if (e != E_ALGO) list_t = 0;
    if (c >= 0) act = c;
    if (p == TAPES) {
        if (e == E_ALGO || e == E_PRESET) { tape_at = imod(tape_at + d, 8); eng_tape(tape_at); return; }
        if (e == E_SELECT || e == E_K1) { pset(GLO, 0, iclamp(T->tempo + st, 60, 200)); tnum("", T->tempo, " BPM"); }
        if (e == E_K2) { pset(GLO, 1, iclamp(T->swing + st * 2, 0, 100)); tnum("SWING ", T->swing, ""); }
        if (e == E_K3) { length(d); tnum("", T->bars, T->bars > 1 ? " BARS" : " BAR"); }
        if (e == E_K4) { T->click = (uint8_t)iclamp(T->click + d, 0, 2); touched(); om_toast(CLN[T->click]); }
        return;
    }
    if (p == TRACKS && (e == E_SELECT || e == E_PRESET || e == E_K1)) { group(imod(trk + d, NG)); return; }
    if (e == E_PRESET) { group(imod(G + d, NG)); return; }
    if (e == E_ALGO) {
        if (p == ROLL) {                               /* over a note: how likely it is; over nothing: one bar or two */
            hit = grab >= 0 ? grab : at(G, cur.t, cur.n);
            if (hit < 0) { bars = d > 0 ? 2 : 1; return; }
            T->note[hit] = N_wp(T->note[hit], iclamp((int)N_P(T->note[hit]) - st, 0, 7)); touched();
            tnum("", PROB[N_P(T->note[hit])], "%"); toast_t = 0.5f; act = 4;
            return;
        }
        T->snd[G] = (uint8_t)imod(SND + d, NSND(G));
        touched();
        name_t = 0; strip_t = pinned ? 1e9f : 0;
        if (p != HOME) { char z[24], *q; q = str(z, sname(G, SND)); *q++ = ' '; q = g_num(q, SND + 1); *q++ = '/'; g_num(q, NSND(G)); om_toast(z); } else if (G == ORIG) { list_t = 1.8f; strip_t = pinned ? strip_t : 0; }
        vw.nh++;
        return;
    }
    if (p == ROLL) {
        hit = grab >= 0 ? grab : at(G, cur.t, cur.n);
        if (e == E_SELECT && grab < 0) {               /* the next note, by time and then pitch */
            int now_ = hit >= 0 ? (int)N_T(T->note[hit]) * 128 + (int)N_N(T->note[hit]) : cur.t * 128 + (d > 0 ? -1 : 128), best = -1, wrap = -1, bk = 0, wk = 0;
            for (i = 0; i < T->nn; i++) if ((int)N_G(T->note[i]) == G && (int)N_T(T->note[i]) < LEN) {
                int k = (int)N_T(T->note[i]) * 128 + (int)N_N(T->note[i]);
                if (d > 0 ? k > now_ && (best < 0 || k < bk) : k < now_ && (best < 0 || k > bk)) { best = i; bk = k; }
                if (wrap < 0 || (d > 0 ? k < wk : k > wk)) { wrap = i; wk = k; }
            }
            if (best < 0) best = wrap;
            if (best >= 0) { cur.t = (int)N_T(T->note[best]); cur.n = (int)N_N(T->note[best]); }
        } else if (e == E_K1) {
            if (grab >= 0) { uint32_t x = T->note[grab]; cur.t = iclamp((int)N_T(x) + st, 0, LEN - (int)N_L(x)); set(grab, cur.t, (int)N_L(x), (int)N_N(x), (int)N_V(x)); }
            else cur.t = imod((hit >= 0 ? (d > 0 ? (int)(N_T(T->note[hit]) + N_L(T->note[hit])) - 1 : (int)N_T(T->note[hit])) : cur.t) + st, LEN);
        } else if (e == E_K2) {
            cur.n = G < 2 ? iclamp(cur.n + st, 0, 7) : iclamp(cur.n + st, 24, 96);
            if (grab >= 0) { uint32_t x = T->note[grab]; set(grab, (int)N_T(x), (int)N_L(x), cur.n, (int)N_V(x)); }
        } else if (hit >= 0 && e == E_K3) { uint32_t x = T->note[hit]; set(hit, (int)N_T(x), iclamp((int)N_L(x) + st, 1, 16), (int)N_N(x), (int)N_V(x)); }
        else if (hit >= 0 && e == E_K4) { uint32_t x = T->note[hit]; set(hit, (int)N_T(x), (int)N_L(x), (int)N_N(x), (int)N_V(x) + st * 5); }
    } else if (p == TRACKS) {
        if (e == E_K2) { T->mute[trk] = d > 0; touched(); }
        if (e == E_K3) om_solo = d > 0 ? trk : -1;
        if (e == E_K4) { T->vol[trk] = (uint8_t)iclamp(T->vol[trk] + st * 2, 0, 100); touched(); }
    } else if (p >= FX && p <= PLAYS) {
        if (e == E_SELECT) page = FX + imod(p - FX + d, 8);
        else if (c >= 0) { const Par *a = &PG[p - FX][c]; pset(p, c, iclamp(pget(p, c) + st * (a->list || a->hi < 25 || a->hi == 200 ? 1 : 2), a->lo, a->hi)); }
    } else if (p == HOME) {
        if (e == E_SELECT) { pset(GLO, 0, iclamp(T->tempo + st, 60, 200)); tnum("", T->tempo, " BPM"); }
        else if (c >= 0) { T->k[SET][c] = (uint8_t)iclamp(T->k[SET][c] + st * 2, 0, 100); touched(); if (!pinned) strip_t = 1.6f; }
    }
}

static struct { uint8_t on, did; uint32_t t; } sb, rb;
enum { ASK_NO, ASK_NOTES, ASK_TAPE, ASK_DEMO };
static int ask;
static uint32_t ask_ms;
/* SEQ, HOME and EDIT mean one thing pressed and another held: they act when let go, or once held */
#define HOLD_MS 420u
static struct { uint8_t on, done; uint32_t t; } hd[3];
static const uint8_t HB[3] = {B_SEQ_, B_HOME_, B_EDIT_};
static void press(int k, int held)
{
    if (page == INTRO) skip_intro();
    if (k == 0) { if (page == TOOLS) page = ROLL; else leave(held ? TRACKS : ROLL); }
    else if (k == 1) { if (held) { tape_at = om_cur; leave(TAPES); } else { page = HOME; name_t = 0; grab = -1; act = -1; } }
    else if (page == TOOLS) page = ROLL;
    else if (page == ROLL) {
        if (held) { page = TOOLS; pick = -1; }
        else {
            int h = at(G, cur.t, cur.n);
            keep();
            if (h >= 0) note_del(h);
            else if (note_add(G, cur.t, 1, cur.n, 100) >= 0 && !vw.play) { eng_note(G, cur.n, 100, 1); eng_note(G, cur.n, 0, 0); }
        }
        grab = -1;
    } else if (page == TAPES) {
        if (spare_i >= 0 && spare_i == tape_at) { put_tape(&om_tapes[spare_i], &spare); if (spare_i != om_cur) { gen[om_cur]--; gen[spare_i]++; } spare_i = -1; om_toast("BACK AGAIN"); }
        else om_toast("REC HELD: CLEAR");
    } else if (page == TRACKS) {
        if (un_n && un_tape == om_cur) { undo(); om_toast("UNDO"); }
        else om_toast("REC HELD: CLEAR");
    } else if (page == HOME && !held) { pinned = !pinned; strip_t = pinned ? 1e9f : 0; }
}
void om_encoder(int e, int st) { om_editing = 1; encoder(e, st); om_editing = 0; }
static void button(int b, int dn);
static void save_hold(uint32_t h);
static void rec_hold(uint32_t h);
static void key(int k, int dn, int vel);
void om_button(int b, int dn) { om_editing = 1; button(b, dn); om_editing = 0; }
void om_key(int k, int dn, int vel) { om_editing = 1; key(k, dn, vel); om_editing = 0; }
void om_input(uint32_t ms)
{
    int k;
    now = ms;
    for (k = 0; k < 3; k++) if (hd[k].on && !hd[k].done && now - hd[k].t > HOLD_MS) { hd[k].done = 1; om_editing = 1; press(k, 1); om_editing = 0; }
    om_editing = 1;
    if (sb.on) save_hold(now - sb.t);
    if (rb.on) rec_hold(now - rb.t);
    om_editing = 0;
    if (ask && now - ask_ms > 6000u) ask = 0;
}
/* SAVE and REC, as in OM-1. SAVE: a tap saves; held it goes back to how things came, a step further the longer: the sound
 * in hand (0.9 s), its group (2.2 s), the lot (4 s: every setting, and tapes 1 to 4 are the demos again; the other tapes' notes and MAX VOL stay). REC: down it records or stops; held it takes
 * that back, says so (0.7 s) and clears the group in hand (1.6 s); held on, REC once more clears all of the tape's notes.
 * With the tapes on the screen REC held clears the whole tape, and SAVE held brings its demo back; both ask first. */
static uint8_t rec_was, play_was;
static uint8_t rec_demo;                             /* the tape was a demo as REC went down */
static void asking(int q) { ask = q; ask_ms = now; }
static void name_toast(const char *a, const char *b) { char s[24]; int i; for (i = 0; i < 12 && a[i]; i++) s[i] = a[i]; str(s + i, b); om_toast(s); }
static void reset_group(int g)
{
    int s, i;
    tape_new(&fresh, 0);
    for (s = 0; s < NSND(g); s++) for (i = 0; i < 4; i++) { T->k[SL(g, s)][i] = fresh.k[SL(g, s)][i]; T->env[SL(g, s)][i] = fresh.env[SL(g, s)][i]; T->lfo[SL(g, s)][i] = fresh.lfo[SL(g, s)][i]; }
    T->snd[g] = 0; T->vol[g] = fresh.vol[g]; T->mute[g] = 0; T->echo[g] = fresh.echo[g]; T->space[g] = fresh.space[g]; T->glide[g] = 0; T->chord[g] = 0;
    for (i = 0; i < 4; i++) T->arp[g][i] = fresh.arp[g][i];
}
static void save_hold(uint32_t h)
{
    int i;
    if (page == TAPES) {
        if (sb.did == 0 && h > 900u && tape_at < 4) { sb.did = 9; asking(ASK_DEMO); tnum("TAP SAVE: DEMO ", tape_at + 1, ""); }
        return;
    }
    if (sb.did == 0 && h > 900u) {
        sb.did = 1;
        tape_new(&fresh, 0);
        for (i = 0; i < 4; i++) { T->k[SET][i] = fresh.k[SET][i]; T->env[SET][i] = fresh.env[SET][i]; T->lfo[SET][i] = fresh.lfo[SET][i]; }
        name_toast(sname(G, SND), " RESET"); strip_t = pinned ? strip_t : 1.6f; touched();
    } else if (sb.did == 1 && h > 2200u) {
        sb.did = 2;
        reset_group(G); name_toast(GN[G], " RESET"); touched();
    } else if (sb.did == 2 && h > 3000u && h < 4000u) om_toast("HOLD ON: ALL + DEMOS");
    else if (sb.did == 2 && h > 4000u) {
        sb.did = 3;
        for (i = 0; i < NG; i++) reset_group(i);
        T->filter = fresh.filter; T->pump = fresh.pump; T->root = fresh.root; T->scale = fresh.scale; T->tempo = fresh.tempo; T->swing = fresh.swing; T->tune = fresh.tune;
        opt[0] = 0; opt[2] = 3; opt[3] = 12; for (i = 0; i < 4; i++) mopt[i] = 0; eng_bend = 0; eng_wheel = 0; eng_pedal(0); om_solo = -1; om_bright = 100; g_bright(100); pinned = 0; strip_t = 0;
        om_toast("ALL RESET"); touched();
        for (i = 0; i < 4; i++) {                      /* and the four demos lie there again */
            tape_new(&fresh, i + 1);
            if (i == om_cur) { put_tape(T, &fresh); un_n = 0; spare_i = -1; }
            else { om_tapes[i] = fresh; gen[i]++; }
        }
    }
}
static void save_btn(int dn)
{
    if (dn) {
        if (ask == ASK_DEMO && page == TAPES) {
            ask = 0; sb.on = 0;
            spare = *T; spare_i = om_cur;
            tape_new(&fresh, om_cur + 1); put_tape(T, &fresh); un_n = 0;
            tnum("DEMO ", om_cur + 1, "");
            return;
        }
        ask = 0; sb.on = 1; sb.did = 0; sb.t = now;
        return;
    }
    if (sb.on && !sb.did) { T->used |= 1; urgent |= (uint8_t)(1u << om_cur); gen[om_cur]++; tnum("TAPE ", om_cur + 1, " SAVED"); }
    sb.on = 0;
}
static void rec_btn(int dn)
{
    if (!dn) { rb.on = 0; return; }
    if (ask == ASK_NOTES || (ask == ASK_TAPE && page == TAPES)) {
        if (ask == ASK_TAPE) tape_clear();
        else if (rec_demo) tape_clear();                 /* a demo goes as a whole, its settings with it */
        else { keep(); T->nn = 0; touched(); om_toast("ALL CLEARED"); }
        ask = 0; rb.on = 0; grab = -1;
        return;
    }
    ask = 0;
    rec_was = (uint8_t)rec; play_was = (uint8_t)eng_playing();
    rec = !rec;
    if (rec) { keep(); if (!play_was) eng_play(1); }
    rb.on = 1; rb.did = 0; rb.t = now; rec_demo = (uint8_t)(T->used & 2);
}
static void rec_hold(uint32_t h)
{
    if (rb.did == 0 && h > 700u && h < 1600u) { om_toast("HOLD ON TO CLEAR"); return; }
    if (rb.did == 0 && h > 1600u) {
        int k, n = 0;
        rec = rec_was;                                 /* it was not meant */
        if (!play_was) { eng_play(0); rec = 0; }
        if (page == TAPES) { rb.did = 9; asking(ASK_TAPE); tnum("TAP REC: CLEAR ", tape_at + 1, ""); toast_t = 5; return; }
        rb.did = 1; grab = -1;
        for (k = 0; k < T->nn; k++) n += (int)N_G(T->note[k]) == G;
        if (n) { keep(); for (k = T->nn - 1; k >= 0; k--) if ((int)N_G(T->note[k]) == G) note_del(k); }
        name_toast(GN[G], n ? " CLEARED" : " EMPTY");
    } else if (rb.did == 9 && h > 3200u) { rb.did = 10; ask = 0; tape_clear();       /* held on: the same as the tap */
    } else if (rb.did == 1 && h > 3200u) { rb.did = 2; asking(ASK_NOTES); om_toast("TAP REC: CLEAR ALL"); toast_t = 5; }
}
static void button(int b, int dn)
{
    int k, h;
    if (dn) bdown |= 1u << (b & 31); else bdown &= ~(1u << (b & 31));
    if (dn && (b == B_OCTDN_ || b == B_OCTUP_) && (bdown >> B_OCTDN_ & 3u) == 3u) {     /* both: how it is doing */
        char s[24], *e = g_num(s, st_fps);
        e = g_num(str(e, " FPS "), st_pct); g_num(str(e, "% C"), st_cores);
        oct = 0; om_toast(s); toast_t = 4; return;
    }
    for (k = 0; k < 3; k++) if (b == HB[k]) {
        if (dn) { hd[k].on = 1; hd[k].done = 0; hd[k].t = now; }
        else { if (hd[k].on && !hd[k].done) press(k, 0); hd[k].on = 0; }
        return;
    }
    if (b == B_SAVE_ || b == B_REC_) {
        if (page == INTRO && dn) skip_intro();
        if (b == B_SAVE_) save_btn(dn); else rec_btn(dn);
        return;
    }
    if (!dn) return;
    ask = 0;
    if (page == INTRO) skip_intro();
    switch (b) {
    case B_FX_: leave(FX); break;
    case B_SEL_:
        if (page == ROLL) { h = at(G, cur.t, cur.n); if (grab >= 0) grab = -1; else if (h >= 0) { keep(); grab = h; cur.t = (int)N_T(T->note[h]); } }
        else leave(KEYS);
        break;
    case B_ENV_: leave(ENV); break;
    case B_LFO_: leave(LFO); break;
    case B_GLO_: leave(GLO); break;
    case B_ARP_: leave(ARP); break;
    case B_PLAY_: if (eng_playing()) { eng_play(0); rec = 0; } else eng_play(1); break;
    case B_OCTDN_: case B_OCTUP_: oct = iclamp(oct + (b == B_OCTUP_ ? 1 : -1), -2, 2); { char s[12], *e = str(s, "OCT "); if (oct > 0) *e++ = '+'; g_num(e, oct); om_toast(s); } break;
    default: break;
    }
}

static void tool(int i)
{
    int b = cur.t / 16 * 16, k, n;
#define IN(x) ((int)N_G(x) == G && (int)N_T(x) >= b && (int)N_T(x) < b + 16)
    static uint32_t r = 77;
    pick = i;
    if (i == 1 && clip_n < 0) { om_toast("COPY FIRST"); return; }
    if (i != 4 && i != 0) keep();
    grab = -1;
    if (i == 0) for (clip_n = k = 0; k < T->nn && clip_n < NMAX / 2; k++) if (IN(T->note[k])) clipb[clip_n++] = T->note[k];
    if (i == 1 || i == 3) {
        for (k = T->nn - 1; k >= 0; k--) if (IN(T->note[k])) note_del(k);
        if (i == 1) for (k = 0; k < clip_n; k++) { uint32_t x = clipb[k]; if (G < 2 ? N_N(x) < 8 : N_N(x) >= 8) note_copy(x, (int)(N_T(x) & 15u) + b, (int)N_L(x)); }
    }
    if (i == 2) {
        int o = (b + 16) % LEN;                    /* into the next bar */
        if (o == b) { om_toast("ONE BAR ONLY"); return; }
        for (k = T->nn - 1; k >= 0; k--) if ((int)N_G(T->note[k]) == G && (int)N_T(T->note[k]) >> 4 == o >> 4) note_del(k);
        for (n = T->nn, k = 0; k < n; k++) if (IN(T->note[k])) note_copy(T->note[k], (int)N_T(T->note[k]) - b + o, imin((int)N_L(T->note[k]), 16 - ((int)N_T(T->note[k]) - b)));
    }
    if (i == 4) undo();
    if (i >= 5) for (k = 0; k < T->nn; k++) if (IN(T->note[k])) {
        uint32_t x = T->note[k];
        int t = (int)N_T(x) - b, v = (int)N_V(x);
        if (i == 5) t = imin(14, (t + 1) / 2 * 2);
        if (i == 6) v = iclamp(v + (int)((rng01(&r) - 0.5f) * 36), 20, 127);
        if (i == 7) t = imax(0, 16 - t - (int)N_L(x));
        set(k, b + t, (int)N_L(x), (int)N_N(x), v);
    }
    om_toast(TOOL[i]);
}

/* ---- keys ---- */
static int white(int k)                            /* 0..15, or -1 for a black one */
{
    static const uint8_t WK[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
    int i;
    for (i = 0; i < 16; i++) if (WK[i] == k) return i;
    return -1;
}
static const int8_t CHD[6][4] = {{0, -1, -1, -1}, {0, 3, 7, -1}, {0, 4, 7, -1}, {0, 3, 7, 10}, {0, 4, 7, 11}, {0, 5, 7, -1}};
static struct { int8_t n[4]; uint8_t g, on; int16_t rec[4]; f32 at; } kh[28];
int om_recording(void) { return rec; }
static void play_key(int s, int n, int vel, int dn)     /* s: a panel key, or 27 for MIDI's last */
{
    int i, g;
    if (!dn) {
        if (!kh[s].on) return;
        kh[s].on = 0; g = kh[s].g;
        for (i = 0; i < 4; i++) if (kh[s].n[i] >= 0) {
            eng_note(g, kh[s].n[i], 0, 0);
            if (kh[s].rec[i] >= 0 && kh[s].rec[i] < T->nn) {        /* its length, if it is still the one put there */
                uint32_t x = T->note[kh[s].rec[i]];
                f32 l = eng_pos() - kh[s].at;
                if (l < 0) l += (f32)LEN;
                if ((int)N_G(x) == g && (int)N_N(x) == kh[s].n[i] && g >= 2) set(kh[s].rec[i], (int)N_T(x), iclamp((int)(l + 0.5f), 1, 16), (int)N_N(x), (int)N_V(x));
            }
        }
        return;
    }
    if (kh[s].on) play_key(s, 0, 0, 0);
    kh[s].on = 1; kh[s].g = (uint8_t)G; kh[s].at = eng_pos();
    for (i = 0; i < 4; i++) {
        int c = G < 2 ? (i ? -1 : 0) : CHD[T->chord[G] % 6][i], m = c < 0 ? -1 : iclamp(n + c, 0, 127), t;
        kh[s].n[i] = (int8_t)m; kh[s].rec[i] = -1;
        if (m < 0) continue;
        if (rec && vw.play && !(G >= 2 && T->arp[G][0])) {
            t = imod((int)(kh[s].at + 0.5f), LEN);
            if (at(G, t, m) < 0 || (int)N_T(T->note[at(G, t, m)]) != t) kh[s].rec[i] = (int16_t)note_add(G, t, 1, m, vel);
            if ((f32)t > kh[s].at || kh[s].at > (f32)LEN - 0.5f) eng_skip(G, m, t);     /* (it sounds now, not again in a moment) */
            if (page == ROLL && !i) cur.t = t;
        }
        eng_note(G, m, vel, 1);
    }
}
static void key(int k, int dn, int vel)
{
    int w;
    if (k < 0 || k > 26) return;
    w = white(k);
    if (page == INTRO) skip_intro();
    if (dn) down |= 1u << k; else down &= ~(1u << k);
    if (!dn && (tdown >> k & 1u)) { tdown &= ~(1u << k); return; }
    if (dn && page == TOOLS && w >= 0 && w < 8) { tdown |= 1u << k; tool(w); return; }
    if (dn && page == TAPES && w >= 0 && w < 8) { tdown |= 1u << k; tape_at = w; eng_tape(w); return; }
    if (dn) {
        int n = G < 2 ? (w >= 0 ? w & 7 : k * 5 / 12 & 7) : iclamp(snap(iclamp(53 + k + oct * 12, 0, 127)) + opt[3] - 12, 0, 127);
        if (KEYVEL[opt[2]]) vel = KEYVEL[opt[2]];
        if (page == ROLL && grab < 0) cur.n = G < 2 ? n : iclamp(n, 24, 96);
        play_key(k, n, iclamp(vel, 1, 127), 1);
    } else play_key(k, 0, 0, 0);
}
/* MIDI. CHAN on ALL: channel 1 plays the group on the screen, 2 to 9 the eight groups in their order; else that one channel
 * alone, and it plays the group on the screen. BEND, WHEEL and PEDAL count once they are turned on, for what is held */
void om_midi(uint8_t st, uint8_t d1, uint8_t d2)
{
    int ch = st & 15, k = st & 0xF0, g, n = d1 & 127;
    if (k < 0x80 || k > 0xE0) return;
    m_at[ch] = now | 1u;
    if (mopt[0] && ch != mopt[0] - 1) return;
    g = !mopt[0] && ch >= 1 && ch <= NG ? ch - 1 : G;
    if (k == 0xE0) { if (mopt[1]) eng_bend = (f32)(((d2 & 127) << 7 | (d1 & 127)) - 8192) * (mopt[1] == 1 ? 2.0f : 12.0f) * (1.0f / 8192.0f); return; }
    if (k == 0xB0) {
        if (d1 == 120 || d1 == 123) eng_all_off();
        if (d1 == 1 && mopt[2]) eng_wheel = (f32)(d2 & 127) * (1.0f / 127.0f);
        if (d1 == 64 && mopt[3]) eng_pedal(d2 >= 64);
        return;
    }
    if (k != 0x90 && k != 0x80) return;
    if (k == 0x90 && d2) { m_n = n; m_v = d2 & 127; }
    if (g < 2) {
        static const uint8_t GM0[24] = {0, 0, 1, 2, 3, 2, 4, 5, 4, 5, 4, 6, 4, 4, 7, 4, 7, 7, 7, 7, 7, 1, 7, 1}, GM1[24] = {5, 5, 6, 4, 4, 4, 5, 0, 5, 0, 5, 1, 5, 5, 3, 5, 3, 3, 7, 2, 3, 7, 3, 6};
        n = n >= 35 && n < 59 ? (g ? GM1[n - 35] : GM0[n - 35]) : n & 7;
    }
    eng_note(g, n, d2 & 127, k == 0x90 && d2);
}
void om_master(int pct)
{
    if (mst < 0) mst = pct;
    if (pct > mst + 2 || pct < mst - 2) { mst = pct; if (page != INTRO) tnum("VOL ", pct, ""); }
}
uint32_t om_button_leds(void)
{
    static const uint8_t PB[14] = {255, B_FX_, B_SEL_, B_ENV_, B_LFO_, B_GLO_, B_ARP_, 255, 255, B_SEQ_, B_EDIT_, B_SEQ_, B_HOME_, 255};
    uint32_t v = 0;
    if (PB[page] != 255) v |= 1u << PB[page];
    if (eng_playing()) v |= 1u << B_PLAY_;
    if (rec) v |= 1u << B_REC_;
    if (page == HOME && pinned) v |= 1u << B_EDIT_;
    return v;
}
uint32_t om_key_leds(void)
{
    static const uint8_t WK[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
    uint32_t v = down;
    int i;
    if (page == TOOLS) for (i = 0; i < 8; i++) v |= 1u << WK[i];
    else if (page == TAPES) { for (i = 0; i < 8; i++) if (om_tapes[i].used || i == tape_at) v |= 1u << WK[i]; if ((now >> 7 & 3u) == 0) v &= ~(1u << WK[tape_at & 7]); }
    else if (vw.play) v |= 1u << WK[step_now() & 15];
    return v;
}

/* ---- the tapes, kept ---- */
int om_tape_dirty(int *urg)
{
    int i;
    for (i = 0; i < 8; i++) if (urgent >> i & 1u) { *urg = 1; return i; }
    *urg = 0;
    for (i = 0; i < 8; i++) if (gen[i] != saved[i]) return i;
    return -1;
}
const void *om_tape(int i, uint32_t *n, uint32_t *g) { *n = (uint32_t)sizeof(Tape) - (uint32_t)(NMAX - om_tapes[i].nn) * 4u; *g = gen[i]; return &om_tapes[i]; }
void om_tape_saved(int i, uint32_t g, int ok) { urgent &= (uint8_t)~(1u << i); if (ok) saved[i] = g; else { saved[i] = gen[i]; om_toast("NOT SAVED"); } }
int om_tape_load(int i, const void *p, uint32_t n)
{
    Tape *t = &om_tapes[i];
    const uint8_t *s = (const uint8_t *)p;
    uint8_t *d = (uint8_t *)t;
    uint32_t k;
    int g, j;
    if (n < 4 || s[0] != 0x4F || s[1] != 0x4D || s[2] != 0x32 || s[3] < 0x31 || s[3] > 0x34) return 0;
    if (s[3] != 0x34) {                                /* an older version's */
        typedef union { Tape1 a; Tape2 b; Tape3 d; uint8_t c[sizeof(Tape2)]; } Old;
        Old *o = (Old *)(void *)om_fb[fbi ^ 1];       /* (at the start only: the picture is not up yet) */
        if (n > sizeof *o) return 0;
        for (k = 0; k < sizeof *o; k++) o->c[k] = k < n ? s[k] : 0;
        if (!tape_up(t, o, n)) return 0;
    } else {
        if (n < sizeof(Tape) - NMAX * 4u || n > sizeof(Tape)) return 0;
        for (k = 0; k < sizeof(Tape); k++) d[k] = k < n ? s[k] : 0;
    }
    for (g = 0; g < NS; g++) for (j = 0; j < 4; j++) { t->k[g][j] = (uint8_t)imin(t->k[g][j], 100); t->env[g][j] = (uint8_t)imin(t->env[g][j], 100); t->lfo[g][j] = (uint8_t)imin(t->lfo[g][j], j == 0 ? 3 : j == 3 ? 5 : 100); }
    /* whatever was in there, nothing past its range */
    for (g = 0; g < NG; g++) {
        t->snd[g] &= (uint8_t)(NSND(g) - 1); t->vol[g] = (uint8_t)imin(t->vol[g], 100); t->mute[g] = t->mute[g] != 0; t->echo[g] = (uint8_t)imin(t->echo[g], 100); t->space[g] = (uint8_t)imin(t->space[g], 100);
        t->glide[g] = (uint8_t)imin(t->glide[g], 100); t->chord[g] = (uint8_t)imin(t->chord[g], 5);
        t->arp[g][0] = (uint8_t)imin(t->arp[g][0], 4); t->arp[g][1] = (uint8_t)imin(t->arp[g][1], 3); t->arp[g][2] = (uint8_t)iclamp(t->arp[g][2], 1, 3); t->arp[g][3] = (uint8_t)imin(t->arp[g][3], 100);
    }
    t->filter = (uint8_t)imin(t->filter, 100); t->pump = (uint8_t)imin(t->pump, 100); t->root = (uint8_t)imin(t->root, 11); t->scale = (uint8_t)imin(t->scale, 5);
    t->tempo = (uint8_t)iclamp(t->tempo, 60, 200); t->swing = (uint8_t)imin(t->swing, 100); t->tune = (uint8_t)imin(t->tune, 100); t->used &= 3;
    t->bars = (uint8_t)(t->bars == 1 || t->bars == 4 || t->bars == 8 ? t->bars : 2); t->click = (uint8_t)imin(t->click, 2);
    t->nn = (uint16_t)imin(t->nn, NMAX);
    for (k = 0; k < t->nn; k++) {
        uint32_t x = t->note[k];
        int nt = (int)N_T(x), ng = imin((int)N_G(x), NG - 1);
        t->note[k] = N_wp(N_mk(ng, nt, iclamp((int)N_L(x), 1, STEPS - nt), ng < 2 ? (int)N_N(x) & 7 : (int)N_N(x), imax(1, (int)N_V(x))), (int)N_P(x));
    }
    return 1;
}
uint32_t om_opts(void) { return (uint32_t)opt[0] | (uint32_t)opt[1] << 4 | (uint32_t)opt[2] << 8 | (uint32_t)opt[3] << 12 | (uint32_t)mopt[0] << 17 | (uint32_t)mopt[1] << 22 | (uint32_t)mopt[2] << 24 | (uint32_t)mopt[3] << 25 | 1u << 31; }
void om_set_opts(uint32_t x)
{
    if (!(x >> 31)) return;
    opt[0] = (uint8_t)(x & 1u); opt[1] = (uint8_t)imin((int)(x >> 4 & 15u), 8); opt[2] = (uint8_t)imin((int)(x >> 8 & 15u), 9); opt[3] = (uint8_t)imin((int)(x >> 12 & 31u), 24);
    mopt[0] = (uint8_t)imin((int)(x >> 17 & 31u), 16); mopt[1] = (uint8_t)imin((int)(x >> 22 & 3u), 2); mopt[2] = (uint8_t)(x >> 24 & 1u); mopt[3] = (uint8_t)(x >> 25 & 1u);
    eng_cap((f32)(100 - 10 * opt[1]) * 0.01f);
}
int om_key_curve(void) { return opt[2] == 0 ? -3 : opt[2] == 2 ? 3 : 0; }
int om_current(void) { return om_cur | om_bright << 8; }
void om_set_current(int i) { om_cur = tape_at = i & 7; T = &om_tapes[i & 7]; om_bright = iclamp(i >> 8 & 255, 0, 100); g_bright(om_bright); go_home(); }

void om_init(void)
{
    int i;
    for (i = 0; i < 8; i++) tape_new(&om_tapes[i], i < 4 ? i + 1 : 0);
    om_cur = 0; T = om_tapes;
    om_restart(); vw.t = 0; list_t = 0; vw.bt = -9; act = -1; rec = 0; grab = -1; pinned = 0; oct = 0; bars = 1; un_n = 0; spare_i = -1; clip_n = -1; mst = -1; down = tdown = 0; urgent = 0; tape_at = 0;
    for (i = 0; i < 8; i++) gen[i] = saved[i] = 0;
    for (i = 0; i < 28; i++) kh[i].on = 0;
    for (i = 0; i < 3; i++) hd[i].on = 0;
    sb.on = rb.on = 0; ask = 0;
    opt[0] = opt[1] = 0; opt[2] = 3; opt[3] = 12; eng_cap(1); for (i = 0; i < 4; i++) mopt[i] = 0;
    om_solo = -1; om_bright = 100;
    g_bright(om_bright);
    group(0);
    eng_init();
}
/* for the screen shots */
void om_show(const char *p, int g, int snd)
{
    static const char *const N[14] = {"home", "fx", "keys", "env", "lfo", "glo", "arp", "midi", "play", "roll", "tools", "tracks", "tapes", "intro"};
    int i, j;
    group(g); T->snd[g] = (uint8_t)(snd & (NSND(g) - 1));
    for (i = 0; i < 14; i++) { for (j = 0; p[j] && p[j] == N[i][j]; j++) { } if (!p[j] && !N[i][j]) page = i; }
    intro_t = 0; name_t = 0; act = -1;
}

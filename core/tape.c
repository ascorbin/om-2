/* OM-2's names, scales and the tapes a new FM-1 starts with */
#include "state.h"
#include "patch.h"

const char *const GN[NG] = {"BOOM", "TSS", "SUB", "HAUS", "SAW", "VOX", "VIRUS", "ORIG"};
const char *const KN[10][4] = {{"TUNE", "DECAY", "PUNCH", "DRIVE"}, {"TONE", "DECAY", "SPREAD", "CRUSH"}, {"CUTOFF", "WEIGHT", "GLIDE", "DIRT"}, {"CUTOFF", "RESO", "ENVMOD", "DECAY"}, {"BRIGHT", "LENGTH", "CHORD", "WIDTH"}, {"CUTOFF", "DETUNE", "SYNC", "WIDTH"}, {"VOWEL", "CHOP", "PITCH", "ROBOT"}, {"", "", "", ""}, {"CUTOFF", "SPREAD", "MORPH", "SPACE"}, {"BRIGHT", "LENGTH", "VIBE", "CHORUS"}};
const char *const SN[NG][8] = {
    {"NINE", "EIGHT", "TRUNK", "GARAGE", "DUSTY", "RAVE", "HARD", "TOYS"},
    {"NINE", "SHAKER", "RIDE", "CLAPS", "CONGA", "RIM", "METAL", "NOISE"},
    {"SINE", "DONK", "REESE", "WOBBLE", "FM", "ACID SAW", "ACID SCREAM", "ACID FUZZ"},
    {"PIANO", "ORGAN", "MINOR 7", "MAJOR 9", "E.PIANO", "STRINGS", "BRASS", "DUB"},
    {"SUPER", "TRANCE", "HOOVER", "PLUCK", "SYNC", "PULSE", "FIFTH", "ARENA"},
    {"AH", "OH", "CHOP", "ROBOT", "CHOIR", "TALK", "BREATH", "SIREN"},
    {"HYPERSAW", "GATE", "WAVETAB", "FORMANT", "GRAIN", "PLUCK", "PSY BASS", "SPHERE"}, {0}};
const char *const ON[32] = {"E.PIANO 1", "E.PIANO 2", "PIANO 2", "PIANO 6", "CLAV 1", "GUITAR 4", "ORGAN 1", "ORGAN 3", "BASS 1", "BASS 4", "BASS 5", "BASS 6", "SYN BASS 1", "SYN BASS 2", "SYN BASS 8", "MONO M", "BRASS 1", "BRASS 4", "STRINGS 4", "VOICE 5", "HARMONICA", "WOODWIND 4", "SYN LEAD 1", "SYN LEAD 8", "TUB BELLS", "MARIMBA", "VIBES", "STEEL DRUM", "HARP 1", "KALIMBA", "COWBELL", "LOG DRUM"};
const char *const BANK[4] = {"KEYS", "BASS", "LEAD", "BELL"};
const char *const LANE[2][8] = {{"KICK", "RIM", "SNARE", "CLAP", "TOM", "HAT", "OPEN", "CRASH"}, {"CLOSED", "OPEN", "SHAKER", "RIDE", "CLAP", "CONGA", "BLOCK", "BELL"}};
const uint8_t SCALE_N[6] = {12, 7, 7, 5, 6, 7};
const uint8_t SCALES[6][12] = {{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 4, 7, 9}, {0, 3, 5, 6, 7, 10}, {0, 2, 3, 5, 7, 9, 10}};

Tape om_tapes[8] OM_POOL;
Tape *volatile T = om_tapes;
int om_cur, om_bright = 100;
volatile int om_solo = -1;
const uint8_t PROB[8] = {100, 90, 75, 60, 50, 33, 25, 10};

int snap(int n)
{
    int d, i, s = T->scale % 6, r = T->root % 12;
    for (d = 0; d < 7; d++)
        for (i = 0; i < SCALE_N[s]; i++) {
            if (imod(n - d - r, 12) == SCALES[s][i]) return n - d;
            if (imod(n + d - r, 12) == SCALES[s][i]) return n + d;
        }
    return n;
}

static void add(Tape *t, int g, int s, int l, int n, int v) { if (t->nn < NMAX) t->note[t->nn++] = N_mk(g, s, l, n, v); }
/* a bar of drums, a letter a step: X x o - loud to soft; a b c the same as x o -, but not every time */
static void drums(Tape *t, int g, int lane, int bars, const char *p)       /* bars: a bit for each it plays in */
{
    int b, i;
    for (b = 0; b < 8; b++) if (bars >> b & 1) for (i = 0; i < 16 && p[i]; i++) {
        char c = p[i];
        int v = c == 'X' ? 122 : c == 'x' || c == 'a' ? 100 : c == 'o' || c == 'b' ? 72 : c == '-' || c == 'c' ? 46 : 0;
        if (!v) continue;
        add(t, g, b * 16 + i, 1, lane, v);
        if (c >= 'a' && c <= 'c') t->note[t->nn - 1] = N_wp(t->note[t->nn - 1], c == 'a' ? 2 : c == 'b' ? 4 : 5);
    }
}
/* notes: place, length, pitch, velocity, how likely (0 always); a length of 0 ends */
typedef struct { uint8_t t, l, n, v, p; } Nt;
static void line(Tape *t, int g, int at, int up, const Nt *q) { for (; q->l; q++) { add(t, g, at + q->t, q->l, q->n + up, q->v); if (q->p) t->note[t->nn - 1] = N_wp(t->note[t->nn - 1], q->p); } }
static void stab(Tape *t, int g, int at, int l, const uint8_t *c, int v, int p) { int i; for (i = 0; i < 4; i++) if (c[i]) { add(t, g, at, l, c[i], v - i * 4); if (p) t->note[t->nn - 1] = N_wp(t->note[t->nn - 1], p); } }

void tape_new(Tape *t, int demo)
{
    int g, s, i;
    static const uint8_t vol[NG] = {100, 80, 90, 80, 74, 72, 74, 80};
    uint8_t *z = (uint8_t *)t;
    for (i = 0; i < (int)sizeof *t; i++) z[i] = 0;
    t->magic = TAPE4;
    for (g = 0; g < NG; g++) {
        for (s = 0; s < NSND(g); s++) for (i = 0; i < 4; i++) {
            static const uint8_t OK[4] = {50, 50, 0, 0}, OE[4] = {0, 60, 100, 100}, OL[4] = {0, 50, 0, 0};    /* ORIG as the FM-1 has it, and dry */
            t->k[SL(g, s)][i] = g == ORIG ? OK[i] : PATCH_K[eid(g, s)][rid(g, s)][i]; t->env[SL(g, s)][i] = g == ORIG ? OE[i] : PATCH_E[eid(g, s)][rid(g, s)][i]; t->lfo[SL(g, s)][i] = g == ORIG ? OL[i] : PATCH_L[eid(g, s)][rid(g, s)][i];
        }
        t->vol[g] = vol[g];
        t->echo[g] = (uint8_t)(g == SAW || g == VOX ? 24 : g == HAUS || g == VIRUS ? 16 : 0);
        t->space[g] = (uint8_t)(g == BOOM ? 4 : g == SUB || g == ORIG ? 0 : 22);
        t->arp[g][1] = 2; t->arp[g][2] = 1; t->arp[g][3] = 55;
    }
    t->filter = 50; t->pump = 60; t->root = 9; t->tempo = 124; t->swing = 16; t->tune = 50; t->bars = 2;
    if (!demo) return;
    t->used = 3;
    t->bars = 4;
    if (demo == 1) {                    /* house in A minor, 124: ORIG's electric piano over a walking organ bass */
        static const uint8_t C[4][4] = {{60, 64, 67, 71}, {60, 64, 65, 69}, {57, 60, 64, 67}, {59, 62, 64, 67}}, RT[4] = {45, 50, 41, 43};
        static const Nt BS[] = {{0, 1, 0, 112, 0}, {3, 1, 0, 84, 0}, {6, 2, 0, 110, 0}, {9, 1, 12, 92, 2}, {10, 2, 0, 104, 0}, {13, 1, 7, 88, 4}, {14, 2, 10, 100, 0}, {0, 0, 0, 0, 0}};
        static const Nt VX[] = {{4, 2, 72, 92, 0}, {7, 1, 71, 84, 3}, {10, 4, 69, 96, 0}, {36, 2, 72, 92, 0}, {39, 1, 74, 90, 0}, {42, 5, 76, 100, 0}, {0, 0, 0, 0, 0}};
        t->tempo = 124; t->swing = 22; t->pump = 62; t->scale = 2;
        drums(t, 0, 0, 15, "X...X...X...X..."); drums(t, 0, 3, 15, "....x.......x..."); drums(t, 0, 1, 15, ".......b..o....c"); drums(t, 0, 2, 8, "..............ox"); drums(t, 0, 4, 10, "..........b..o.."); drums(t, 0, 7, 1, "o...............");
        drums(t, 1, 0, 15, "o--.o--.o--.o--c"); drums(t, 1, 1, 15, "..x...x...x...x."); drums(t, 1, 5, 15, "...b..o....c..b."); drums(t, 1, 3, 12, "o...o...o...o...");
        for (i = 0; i < 4; i++) {
            line(t, SUB, i * 16, RT[i], BS);
            stab(t, ORIG, i * 16, 3, C[i], 108, 0); stab(t, ORIG, i * 16 + 3, 2, C[i], 84, 0); stab(t, ORIG, i * 16 + 6, 4, C[i], 104, 0); stab(t, ORIG, i * 16 + 11, 1, C[i], 76, 4); stab(t, ORIG, i * 16 + 14, 2, C[(i + 1) & 3], 96, 0);
        }
        line(t, VOX, 0, 0, VX);
        t->snd[SUB] = 1; t->snd[ORIG] = 0; t->snd[VOX] = 1;
        t->k[SL(ORIG, 0)][3] = 46; t->echo[ORIG] = 26; t->space[ORIG] = 24; t->echo[VOX] = 40; t->vol[VOX] = 54; t->vol[ORIG] = 60; t->vol[BOOM] = 86; t->vol[SUB] = 100;
    } else if (demo == 2) {             /* acid, 130: one line that never comes round the same twice, and a cowbell */
        static const Nt A[] = {{0, 1, 45, 120, 0}, {2, 1, 45, 72, 2}, {3, 2, 57, 122, 0}, {5, 1, 45, 80, 4}, {6, 1, 48, 90, 0}, {8, 1, 45, 104, 0}, {10, 2, 52, 118, 0}, {11, 1, 45, 84, 0}, {12, 1, 57, 92, 3}, {13, 2, 43, 78, 0}, {14, 1, 55, 122, 0}, {15, 1, 46, 70, 5}, {0, 0, 0, 0, 0}};
        static const Nt B[] = {{0, 1, 45, 120, 0}, {1, 1, 57, 74, 4}, {3, 2, 60, 122, 0}, {4, 1, 57, 90, 0}, {6, 1, 45, 96, 0}, {7, 2, 46, 108, 0}, {8, 1, 45, 90, 0}, {10, 1, 55, 116, 2}, {12, 2, 53, 122, 0}, {13, 1, 52, 86, 0}, {14, 1, 48, 100, 0}, {15, 1, 69, 118, 4}, {0, 0, 0, 0, 0}};
        static const Nt K[] = {{0, 1, 69, 104, 0}, {3, 1, 69, 80, 0}, {6, 1, 72, 100, 0}, {8, 1, 69, 76, 4}, {10, 1, 69, 96, 0}, {12, 1, 67, 90, 0}, {15, 1, 72, 84, 4}, {0, 0, 0, 0, 0}};
        t->tempo = 130; t->swing = 0; t->pump = 44; t->scale = 0;
        drums(t, 0, 0, 15, "X...X...X...X..."); drums(t, 0, 0, 8, "..............b."); drums(t, 0, 3, 15, "....x.......x..."); drums(t, 0, 2, 15, "....o..b....o..."); drums(t, 0, 2, 8, "..........o.o.ox"); drums(t, 0, 6, 15, "..x...x...x...x."); drums(t, 0, 5, 15, "o-.-o-.-o-.-o-.-");
        drums(t, 1, 2, 15, "--o---o---o---o-"); drums(t, 1, 3, 12, "x...x...x...x..."); drums(t, 1, 6, 15, "...b......b..c..");
        for (i = 0; i < 4; i++) { line(t, SUB, i * 16, 0, i & 1 ? B : A); add(t, VIRUS, i * 16, 2, i == 3 ? 31 : 33, 104); add(t, VIRUS, i * 16 + 7, 1, 33, 84); add(t, VIRUS, i * 16 + 10, 2, i == 3 ? 34 : 33, 98); if (i > 1) line(t, ORIG, i * 16, 0, K); }
       
        t->snd[BOOM] = 0; t->snd[SUB] = 5; t->snd[VIRUS] = 6; t->vol[VIRUS] = 78; t->space[VIRUS] = 0; t->echo[VIRUS] = 0; t->snd[ORIG] = 30; t->k[SL(SUB, 5)][0] = 40; t->k[SL(SUB, 5)][1] = 80; t->k[SL(SUB, 5)][2] = 62; t->echo[SUB] = 24; t->lfo[SL(SUB, 5)][0] = 1; t->lfo[SL(SUB, 5)][1] = 4; t->lfo[SL(SUB, 5)][2] = 34;
        t->echo[ORIG] = 22; t->space[ORIG] = 14; t->vol[ORIG] = 76; t->vol[SUB] = 88; t->vol[BOOM] = 86;
    } else if (demo == 3) {             /* trance, 138: the dragon's big chords, a plucked run, tubular bells */
        static const uint8_t C[4][4] = {{57, 60, 64, 69}, {57, 60, 65, 69}, {55, 60, 64, 67}, {55, 59, 62, 67}}, RT[4] = {33, 29, 36, 31}, UP[16] = {0, 1, 2, 3, 1, 2, 3, 5, 2, 3, 5, 6, 3, 2, 1, 2};
        static const Nt BL[] = {{0, 6, 69, 108, 0}, {6, 4, 72, 96, 0}, {12, 4, 76, 104, 0}, {16, 10, 77, 108, 0}, {28, 4, 76, 88, 2}, {32, 6, 79, 108, 0}, {38, 4, 76, 96, 0}, {44, 4, 72, 100, 0}, {48, 8, 74, 108, 0}, {56, 4, 71, 92, 0}, {60, 4, 67, 96, 3}, {0, 0, 0, 0, 0}};
        int k;
        t->tempo = 138; t->swing = 0; t->pump = 74; t->scale = 2;
        drums(t, 0, 0, 15, "X...X...X...X..."); drums(t, 0, 3, 15, "....x.......x..."); drums(t, 0, 2, 8, "........o.o.oxox"); drums(t, 0, 7, 1, "x..............."); drums(t, 1, 1, 15, "..x...x...x...x."); drums(t, 1, 0, 15, "-.-o-.-o-.-o-.-o"); drums(t, 1, 3, 12, "o...o...o...o..."); drums(t, 1, 4, 5, "...............b");
        for (i = 0; i < 4; i++) {
            for (k = 0; k < 16; k++) if (k & 3) add(t, SUB, i * 16 + k, 1, RT[i], (k & 3) == 2 ? 108 : 94);
            stab(t, VIRUS, i * 16, 14, C[i], 106, 0);
            for (k = 0; k < 16; k++) { int q = UP[k]; add(t, SAW, i * 16 + k, 1, C[i][q & 3] + (q > 3 ? 12 : 0) + 12, k & 3 ? 78 : 106); if (k % 3 == 1) t->note[t->nn - 1] = N_wp(t->note[t->nn - 1], 2); }
        }
        line(t, ORIG, 0, 0, BL);
        t->snd[BOOM] = 6; t->snd[TSS] = 0; t->snd[SUB] = 0; t->snd[SAW] = 3; t->snd[VIRUS] = 0; t->snd[ORIG] = 24;
        t->echo[SAW] = 38; t->space[SAW] = 30; t->echo[ORIG] = 34; t->space[ORIG] = 44; t->vol[ORIG] = 80; t->vol[VIRUS] = 76; t->vol[SAW] = 80; t->vol[BOOM] = 78; t->vol[TSS] = 92;
    } else {                            /* log drums, 116: a slow roll in D minor, half of it left to chance */
        static const uint8_t C[4][4] = {{57, 60, 64, 65}, {58, 62, 65, 69}, {58, 62, 65, 67}, {57, 60, 64, 67}}, RT[4] = {38, 34, 31, 33};
        static const Nt L1[] = {{0, 2, 74, 116, 0}, {3, 1, 74, 84, 0}, {5, 1, 77, 92, 4}, {6, 2, 72, 108, 0}, {9, 1, 69, 84, 2}, {10, 2, 74, 104, 0}, {13, 1, 81, 96, 4}, {14, 2, 77, 100, 0}, {0, 0, 0, 0, 0}};
        static const Nt L2[] = {{0, 2, 70, 116, 0}, {2, 1, 74, 80, 4}, {3, 1, 70, 92, 0}, {6, 2, 77, 106, 0}, {8, 1, 74, 84, 3}, {11, 2, 72, 104, 0}, {13, 1, 69, 90, 2}, {14, 1, 67, 96, 0}, {15, 1, 69, 80, 5}, {0, 0, 0, 0, 0}};
        static const Nt SB[] = {{0, 3, 0, 116, 0}, {6, 1, 0, 90, 0}, {7, 2, 12, 100, 2}, {11, 3, 0, 108, 0}, {15, 1, 7, 84, 4}, {0, 0, 0, 0, 0}};
        t->tempo = 116; t->swing = 34; t->pump = 56; t->root = 2; t->scale = 2;
        drums(t, 0, 0, 15, "X...X...X...X..."); drums(t, 0, 1, 15, "...o..x...o.b..."); drums(t, 0, 3, 10, "............x..."); drums(t, 0, 4, 15, ".......b.......a");
        drums(t, 1, 2, 15, "o-x-o-x-o-x-o-x-"); drums(t, 1, 5, 15, "..o..ob..o.x..oc"); drums(t, 1, 6, 15, "x.....b...x....."); drums(t, 1, 1, 15, "..o...o...o...o.");
        for (i = 0; i < 4; i++) { line(t, ORIG, i * 16, 0, i & 1 ? L2 : L1); line(t, SUB, i * 16, RT[i], SB); stab(t, HAUS, i * 16 + 2, 1, C[i], 92, 0); stab(t, HAUS, i * 16 + 7, 2, C[i], 84, 2); stab(t, VOX, i * 16, 15, C[i], 78, 0); }
        t->snd[BOOM] = 2; t->snd[TSS] = 4; t->snd[SUB] = 0; t->snd[HAUS] = 7; t->snd[VOX] = 4; t->snd[ORIG] = 31;
        t->echo[ORIG] = 20; t->space[ORIG] = 26; t->echo[HAUS] = 46; t->space[HAUS] = 34; t->space[VOX] = 44; t->vol[VOX] = 44; t->vol[HAUS] = 96; t->k[SL(HAUS, 7)][0] = 58; t->vol[ORIG] = 86; t->vol[BOOM] = 80; t->vol[TSS] = 72; t->vol[SUB] = 96;
    }
}

/* the old groups in the new order. ACID is a part of SUB now: where a tape had both, the deep one moves to the first of
 * ORIG, VIRUS and SAW that has no notes, as a bass there. LIFT is gone, and its notes with it. Of SUB's old sixteen sounds
 * eight are left; the others become the nearest of them, as it is made */
int tape_up(Tape *t, const void *o, uint32_t n)
{
    static const uint8_t MAP[10] = {BOOM, TSS, SUB, SUB, HAUS, SAW, VOX, 255, VIRUS, ORIG};
    static const uint8_t NOW[16] = {0, 1, 2, 1, 1, 3, 3, 4, 5, 5, 5, 6, 6, 6, 5, 7}, SAME[8] = {0, 4, 2, 5, 7, 8, 11, 15};
    static const uint8_t AT3[8] = {0, 8, 16, 32, 40, 48, 56, 64};
    const Tape1 *a = (const Tape1 *)o;
    const Tape2 *b = (const Tape2 *)o;
    const Tape3 *d = (const Tape3 *)o;
    int v = a->magic == TAPE3 ? 3 : a->magic == TAPE2 ? 2 : 1, ng = v == 3 ? 8 : v == 2 ? 10 : 9, g, i, k, nn, cnt[16] = {0}, bass = SUB;
    uint32_t whole = v == 3 ? sizeof(Tape3) : v == 2 ? sizeof(Tape2) : sizeof(Tape1);
#define A_(f) (v == 3 ? (const uint8_t *)d->f : v == 2 ? (const uint8_t *)b->f : (const uint8_t *)a->f)
    const uint8_t *K = A_(k), *E = A_(env), *L = A_(lfo), *H = v == 3 ? &d->filter : v == 2 ? &b->filter : &a->filter;
    const uint32_t *N = v == 3 ? d->note : v == 2 ? b->note : a->note;
    if (n < whole - NMAX * 4u || n > whole) return 0;
    tape_new(t, 0);
    nn = imin(v == 3 ? d->nn : v == 2 ? b->nn : a->nn, NMAX);
    for (i = 0; i < nn; i++) cnt[(int)N_G(N[i])]++;
    for (g = 0; g < ng; g++) {
        int u = v == 3 ? g : MAP[g], s0 = v < 3 && g == 3 ? 8 : 0, at0 = v == 3 ? AT3[g] : g * 8, many = u == ORIG ? 32 : v == 3 && u == SUB ? 16 : 8, sn = A_(snd)[g];
        if (u == 255) continue;
        for (k = 0; k < many; k++) {
            int to = u == SUB ? NOW[s0 + k] : k;
            if (u == SUB && SAME[to] != s0 + k) continue;
            for (i = 0; i < 4; i++) { t->k[SL(u, to)][i] = K[(at0 + k) * 4 + i]; t->env[SL(u, to)][i] = E[(at0 + k) * 4 + i]; t->lfo[SL(u, to)][i] = L[(at0 + k) * 4 + i]; }
        }
        if (v < 3 && g == 2 && cnt[3]) continue;       /* (ACID's row counts where it played) */
        if (v < 3 && g == 3 && !cnt[3]) continue;
        sn = imin(sn, many - 1);
        t->snd[u] = (uint8_t)(u == SUB ? NOW[s0 + sn] : sn); t->vol[u] = A_(vol)[g]; t->mute[u] = A_(mute)[g]; t->echo[u] = A_(echo)[g]; t->space[u] = A_(space)[g]; t->glide[u] = A_(glide)[g]; t->chord[u] = A_(chord)[g];
        for (i = 0; i < 4; i++) t->arp[u][i] = (v == 3 ? d->arp : v == 2 ? b->arp : a->arp)[g][i];
    }
    if (v < 3 && cnt[2] && cnt[3]) {
        bass = !cnt[9] ? ORIG : !cnt[8] ? VIRUS : !cnt[5] ? SAW : -1;
        if (bass >= 0) { t->snd[bass] = bass == ORIG ? 9 : bass == VIRUS ? 6 : 3; t->vol[bass] = A_(vol)[2]; t->mute[bass] = A_(mute)[2]; t->echo[bass] = t->space[bass] = 0; }
    }
    t->filter = H[0]; t->pump = H[1]; t->root = H[2]; t->scale = H[3]; t->tempo = H[4]; t->swing = H[5]; t->tune = H[6]; t->used = H[7];
    t->bars = v == 3 ? d->bars : v == 2 ? b->bars : 2; t->click = v == 3 ? d->click : v == 2 ? b->click : 0;
    for (i = 0; i < nn; i++) {
        int og = (int)N_G(N[i]), u = og >= ng ? 255 : v == 3 ? og : og == 2 ? bass : MAP[og];
        if (u < 0 || u == 255) continue;
        t->note[t->nn++] = (N[i] & ~(15u << 24)) | (uint32_t)u << 24;
    }
    return 1;
}

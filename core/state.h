/* OM-2's insides, shared by its files */
#pragma once
#include "m.h"
#include "om2.h"
/* eight groups. SUB has eight sounds out of two families: five deep ones and three of the resonant ones that were ACID */
enum { BOOM, TSS, SUB, HAUS, SAW, VOX, VIRUS, ORIG, NG };
#define NS 88
static const uint8_t SLO_[NG] = {0, 8, 16, 24, 32, 40, 48, 56}, NSN_[NG] = {8, 8, 8, 8, 8, 8, 8, 32};
#define NSND(g) ((int)NSN_[g])
#define SL(g, s) ((int)SLO_[g] + (s))    /* where a sound keeps its settings */
/* the number a sound's tables and pictures go by: the groups as v0.01 counted them (3 was ACID, 7 LIFT) */
static inline int eid(int g, int s) { static const uint8_t E[NG] = {0, 1, 2, 4, 5, 6, 8, 9}; return g == SUB && s > 4 ? 3 : E[g]; }
/* and its row in them */
static inline int rid(int g, int s) { static const uint8_t R[8] = {0, 4, 2, 5, 7, 0, 3, 7}; return g == SUB ? R[s & 7] : s & 7; }
#define STEPS 128                        /* the longest tape: 8 bars */
#define LEN ((int)T->bars * 16)          /* the one in hand */
#define NMAX 480

/* a note: place, length - 1 (1..16), pitch (or drum), velocity, track, the place's upper two bits, and how likely it is */
#define N_T(x) (((x) & 31u) | ((x) >> 28 & 3u) << 5)
#define N_L(x) (((x) >> 5 & 15u) + 1u)
#define N_P(x) (((x) >> 30 & 3u) | ((x) >> 9 & 1u) << 2)          /* 0 always .. 7 hardly ever: PROB[] in percent */
#define P_BITS 0xC0000200u
static inline uint32_t N_wp(uint32_t x, int p) { return (x & ~P_BITS) | (uint32_t)(p & 3) << 30 | (uint32_t)(p >> 2 & 1) << 9; }
#define N_N(x) ((x) >> 10 & 127u)
#define N_V(x) ((x) >> 17 & 127u)
#define N_G(x) ((x) >> 24 & 15u)
static inline uint32_t N_mk(int g, int t, int l, int n, int v) { return (uint32_t)(t & 31) | (uint32_t)(t >> 5 & 3) << 28 | (uint32_t)((l - 1) & 15) << 5 | (uint32_t)(n & 127) << 10 | (uint32_t)(v & 127) << 17 | (uint32_t)(g & 15) << 24; }

enum { P_ECHO, P_SPACE, P_FILTER, P_PUMP };
typedef struct {
    uint32_t magic;
    uint8_t k[NS][4], env[NS][4], lfo[NS][4];     /* each sound keeps its own */
    uint8_t snd[NG], vol[NG], mute[NG], echo[NG], space[NG], glide[NG], chord[NG], arp[NG][4];
    uint8_t filter, pump, root, scale, tempo, swing, tune, used;
    uint16_t nn;
    uint8_t bars, click;                 /* 1, 2, 4, 8; the click: 0 while recording, 1 always, 2 never */
    uint32_t note[NMAX];
} Tape;
/* tapes as older versions wrote them: v0.01 with nine groups, v0.02 to v0.04 with ten */
typedef struct {
    uint32_t magic;
    uint8_t k[72][4], env[72][4], lfo[72][4];
    uint8_t snd[9], vol[9], mute[9], echo[9], space[9], glide[9], chord[9], arp[9][4];
    uint8_t filter, pump, root, scale, tempo, swing, tune, used;
    uint16_t nn;
    uint8_t bars, click;
    uint32_t note[NMAX];
} Tape1;
typedef struct {
    uint32_t magic;
    uint8_t k[104][4], env[104][4], lfo[104][4];
    uint8_t snd[10], vol[10], mute[10], echo[10], space[10], glide[10], chord[10], arp[10][4];
    uint8_t filter, pump, root, scale, tempo, swing, tune, used;
    uint16_t nn;
    uint8_t bars, click;
    uint32_t note[NMAX];
} Tape2;
typedef struct {                          /* and v0.05, with sixteen sounds in SUB */
    uint32_t magic;
    uint8_t k[96][4], env[96][4], lfo[96][4];
    uint8_t snd[8], vol[8], mute[8], echo[8], space[8], glide[8], chord[8], arp[8][4];
    uint8_t filter, pump, root, scale, tempo, swing, tune, used;
    uint16_t nn;
    uint8_t bars, click;
    uint32_t note[NMAX];
} Tape3;
#define TAPE1 0x31324D4Fu
#define TAPE2 0x32324D4Fu
#define TAPE3 0x33324D4Fu
#define TAPE4 0x34324D4Fu
typedef char tape_fits[sizeof(Tape) <= OM_TAPE_MAX ? 1 : -1];

extern Tape om_tapes[8];
extern Tape *volatile T;                 /* the one in hand */
extern int om_cur;
extern volatile int om_solo;             /* -1 none */
extern int om_bright;
extern const uint8_t PROB[8];

extern const char *const GN[NG], *const KN[10][4], *const SN[NG][8], *const ON[32], *const BANK[4], *const LANE[2][8];
extern const uint8_t SCALE_N[6], SCALES[6][12];
void tape_new(Tape *t, int demo);
int snap(int n);                         /* a pitch into the scale */

/* the sound's side (synth.c) */
void eng_init(void);
void eng_note(int g, int n, int v, int on);       /* from the panel or MIDI */
void eng_ring(int g, int snd, int n, int v, int steps);   /* a sound of its own choice, whatever the tape has (the start) */
void eng_skip(int g, int n, int t);               /* a note just recorded: not again at once */
extern volatile int om_editing;
void eng_all_off(void);
extern volatile f32 eng_bend, eng_wheel;          /* semitones; 0..1 */
void eng_pedal(int down);
void eng_cap(f32 v);                     /* MAX VOL, 0..1 */
void eng_play(int on);
int eng_playing(void);
uint32_t eng_held(int g);                         /* the notes held, folded into two octaves */
extern int8_t om_scope[256];                      /* ORIG's sound, for its display */
extern volatile int om_scope_at;
void eng_storm(f32 crack, f32 roll);              /* lightning and thunder; below 0: enough */
f32 eng_pos(void);                                /* 0..LEN */
void eng_tape(int i);                             /* the next tape: now, or at the bar while it plays */
int eng_tape_next(void);
int eng_heard(int *g, int *n, int *v);            /* what sounded since the last look */

/* what the pictures look at (ui.c) */
typedef struct {
    int g, nh, play, eb;
    f32 t, hit, pump, pos, bk, bw, bh, bt, k[4], reel;
    uint32_t hue[2];
} View;
extern View vw;
uint32_t hue_of(int g, int i);
uint32_t fig_ground(void);               /* the picture's ground: where it is not black the steps get a strip of it */
void fig_draw(void);
void fig_intro(f32 zap, int k);          /* the lightning, 1 as it strikes; which one */
int tape_up(Tape *t, const void *o, uint32_t n);      /* an older tape as one of this version */
void fig_cloud(int bpm);
void fig_om1(uint32_t colour, int fresh, f32 dt);
void fig_midi(uint32_t lit, int n, int v, const uint8_t *o);
void fig_play(const uint8_t *o);         /* the PLAY page: fx, max vol, key vel, transpose */
void fig_strike(int n, int v);
void fig_step(f32 dt);
void fig_clear(void);

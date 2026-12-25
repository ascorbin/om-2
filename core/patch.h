/* OM-2's sounds: 56 played ones (ORIG's 32 are in orig_voices.h) as patches, and 16 drums in 8 kits each */
#pragma once
#include "m.h"
enum { O_SAW, O_PULSE, O_FM, O_ORG, O_WT, O_NOISE, O_GRAIN };
enum { F_LP, F_LP4, F_BP, F_HP, F_VOX, F_OFF };
enum { M_NONE, M_GATE, M_TALK, M_SIREN, M_RISE, M_FALL, M_HIT, M_SWEEP, M_LASER, M_ALARM, M_REW, M_HORN, M_BEND };
typedef struct {
    uint8_t osc, n, flt, poly, mot;      /* oscillator, how many, filter, voices, what moves by itself */
    int8_t tr;                           /* semitones */
    f32 det, a, b, sub, noise;           /* detune in semitones; FM: ratio, depth; pulse: width, sweep */
    f32 cut, env, res, drive, gain;      /* octaves added to the knob, the filter envelope in octaves */
} Pat;
extern const Pat PAT[8][8];
extern const uint8_t PATCH_K[9][8][4], PATCH_E[9][8][4], PATCH_L[9][8][4];

typedef struct { f32 f, sw, st, td, tl, f2, nl, nd, nf, q, met, clk, lev, pan; uint8_t hp, burst; } Drum;
typedef struct { f32 pitch, dec, noise, bright, clk, drive, crush, sw; } Kit;
extern const Drum DRUMS[2][8];
extern const Kit KITS[2][8];

/* ORIG's six operators (orig.c), as synth.c uses them */
#pragma once
#include "m.h"
typedef struct { f32 bright, dec, trem, lfo, pmd, amd; } DxCtl;
void dx_init(void);
void dx_ctl(DxCtl *c, int snd, const f32 *knobs);
void dx_note(int idx, int snd, int note, int vel);
int dx_run(int idx, f32 hz, int off, const DxCtl *c, f32 *out);   /* 32 frames; 0: it has died away */
f32 dx_gain(int snd);

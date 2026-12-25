/* OM-2: what the firmware (app/), the simulator and the tests see of it. */
#pragma once
#include <stdint.h>
#define OM2_VERSION "0.071"              /* three decimals: updaters compare the parts as whole numbers */
#define OM2_SHOWN "V0.071"

enum { B_FX_, B_SEL_, B_ENV_, B_LFO_, B_EDIT_, B_GLO_, B_HOME_, B_SAVE_, B_ARP_, B_SEQ_, B_PLAY_, B_REC_, B_OCTDN_, B_OCTUP_, NBTN };
enum { E_SELECT, E_ALGO, E_PRESET, E_K1, E_K2, E_K3, E_K4, NENC };

void om_init(void);                      /* everything as new, before anything else */
void om_button(int b, int down);
void om_encoder(int e, int steps);
void om_key(int k, int down, int vel);   /* k 0..26, F3 to G5; vel 1..127 */
void om_midi(uint8_t st, uint8_t d1, uint8_t d2);
void om_master(int pct);                 /* MASTER's place, shown as it turns */
void om_toast(const char *s);
void om_input(uint32_t ms);              /* between frames: held buttons */
const uint16_t *om_frame(uint32_t ms);   /* draws a frame; 240 x 240 RGB565, high byte first */
uint32_t om_button_leds(void);
uint32_t om_key_leds(void);
int om_recording(void);

void om_render(int32_t *lr, uint32_t n); /* n a multiple of 32, 256 at most; 24 bit */
void om_two_cores(int (*run)(void (*fn)(uint32_t), uint32_t), int (*wait)(void));
void om_load(int pct);                   /* how much of a block's time the last one took: too much, and voices are let go */
void om_stats(int fps, int pct, int cores);   /* shown when OCT- and OCT+ go down together */
void om_panic(void);
int om_silent(void);                     /* stopped, and nothing sounds any more */

/* the eight tapes, kept by the app: which one waits to be written (-1 none), its bytes, and one read at the start */
#define OM_TAPE_MAX 3800u
int om_tape_dirty(int *urgent);          /* urgent: SAVE was pressed */
const void *om_tape(int i, uint32_t *n, uint32_t *gen);
void om_tape_saved(int i, uint32_t gen, int ok);
int om_tape_load(int i, const void *p, uint32_t n);
uint32_t om_opts(void);                  /* the PLAY page, for the app to keep */
void om_set_opts(uint32_t x);
int om_key_curve(void);                  /* KEY VEL: the keys' own curve, -5..5 */
int om_current(void);
void om_set_current(int i);

/* for the tests and the screen shots */
void om_restart(void);                   /* the start once more */
void om_show(const char *page, int group, int sound);

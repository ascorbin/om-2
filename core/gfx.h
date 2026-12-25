/* OM-2's hand: a white line that is never quite still, a dry brush in one flat colour, and dots.
 * The picture is RGB565, high byte first, as the panel takes it: a finished one goes out as it is while the next is
 * drawn in the other buffer. */
#pragma once
#include "m.h"
#define W 240
#define H 240
typedef struct { f32 x, y; } V2;
typedef uint32_t Ink;                    /* 0xRRGGBB */
#define WHITE 0xFFFFFFu
#define BLACK 0x000000u

extern uint16_t om_fb[2][W * H];
void g_target(int which);                /* the buffer drawn into */
void g_bright(int pct);
void g_fade(f32 a);                      /* the picture that follows, from black (0) to as it is (1) */
void g_start(f32 t);                     /* a frame begins: which of the four drawings, and the jitter from its start */
void g_fill(Ink c);
void g_rect(int x, int y, int w, int h, Ink c);

/* points for one figure: from a ring, good until 3000 more have been taken */
V2 *g_pts(int n);
f32 g_r(void);                           /* the hand's tremble, -1..1, the same for a while */
void g_dir(f32 a);                       /* the brush's direction */
void g_flat(int on);                     /* 1: colour laid on flat, no brush */
void g_mark(uint32_t *q, int put);       /* the tremble's place kept (0) or set again (1) */

int g_wob(V2 *out, const V2 *p, int n, int closed, f32 a);
void g_pen(const V2 *p, int n, int closed, f32 w, Ink c, f32 a);
void g_paint(const V2 *p, int n, Ink c, f32 dx, f32 dy, f32 a);     /* the brush; black and white are flat */
void g_film(const V2 *p, int n, Ink c);  /* a small piece of screen tone: the colour with black dots */
void g_dots(const V2 *p, int n, Ink c);  /* dots alone */
void g_solid(const V2 *p, int n, Ink c);     /* a plain shape, still */
void g_tone(f32 x, f32 y, f32 r);        /* the screen tone's place and its dots' size: it moves */
void g_dot(f32 x, f32 y, f32 r, Ink c);
void g_ell(f32 x, f32 y, f32 rx, f32 ry, int n, f32 w, Ink c, f32 a);        /* its outline */
void g_ellf(f32 x, f32 y, f32 rx, f32 ry, int n, Ink c, f32 dx, f32 dy, f32 a);
V2 *g_ellp(f32 x, f32 y, f32 rx, f32 ry, int n);
void g_line(f32 x0, f32 y0, f32 x1, f32 y1, f32 w, Ink c, f32 a);
void g_box(f32 x, f32 y, f32 w, f32 h, int fill, Ink c, f32 lw, f32 a);
void g_quad(f32 x, f32 y, f32 w, f32 h, Ink c, f32 a);                      /* filled, a little off */
void g_spray(const V2 *p, int n, int closed, f32 w, Ink c, f32 density, f32 a);   /* a line of spray (the start) */
void g_cap(f32 x0, f32 y0, f32 x1, f32 y1, f32 r, Ink c);                   /* one straight stroke, no tremble */

f32 g_tw(const char *s, f32 u);
void g_say(const char *s, f32 x, f32 y, f32 u, Ink c, int al, f32 halo);    /* al 0 left, 1 middle, 2 right */
void g_sayh(const char *s, f32 x, f32 y, f32 u, Ink c, f32 rot, f32 halo);  /* turned, with a black rim */
void g_full(int on);                     /* 1: the brush leaves little black */
void g_tint(const V2 *p, int n, Ink from, Ink to);    /* the brush again, but only where "from" was painted */
void g_sayr(const char *s, f32 x, f32 y, f32 u, Ink c, int al, f32 rot);    /* the same, turned about x, y */
char *g_num(char *d, int v);             /* writes v, returns its end */

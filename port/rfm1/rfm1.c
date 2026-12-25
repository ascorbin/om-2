/* OM-2 as an .rfm1: the core compiled to WebAssembly behind the fm1core ABI (version 6), the format FM-1 host apps
 * load (RemoteFM1IOS's docs/RFM1-FORMAT.md). It only moves bytes: the host owns the clock (tick, frame or idle, audio)
 * and the panel struct carries the keys in, the picture and the lights out. Made after h1's port by Jake Handy
 * (MIT, LICENSES/h1-MIT.txt), by way of OM-1. */
#include "../../core/om2.h"

#define EXPORT(name) __attribute__((used, visibility("default"), export_name(#name)))
typedef unsigned long size_t_;
#define W 240
#define H 240

void *memset(void *d, int c, size_t_ n)
{
    unsigned char *p = (unsigned char *)d;
    while (n--) *p++ = (unsigned char)c;
    return d;
}
void *memcpy(void *d, const void *s, size_t_ n)
{
    unsigned char *p = (unsigned char *)d;
    const unsigned char *q = (const unsigned char *)s;
    while (n--) *p++ = *q++;
    return d;
}
void *memmove(void *d, const void *s, size_t_ n)
{
    unsigned char *p = (unsigned char *)d;
    const unsigned char *q = (const unsigned char *)s;
    if (p < q) while (n--) *p++ = *q++;
    else { p += n; q += n; while (n--) *--p = *--q; }
    return d;
}

#ifndef OM2_SOURCE_URL
#define OM2_SOURCE_URL "https://github.com/ascorbin/om-2"
#endif

/* ---- the ABI's two structs, laid out as fm1core.h (ABI 6) lays them out ---------------------- */
#define NKEY 27
#define NPENC 7
#define NCOL 11
#define NLINE 4
#define NB 14                            /* button labels: FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+ */
#define NE 8                             /* knob roles: SELECT ALGORITHM PRESETS K1..K4, then MASTER */
#define FLASH_SIZE 0x100000u
#define REC_SIZE 0x1000u                 /* nine records: the eight tapes, then which one is in hand and the PLAY page */
#define RECS 9
#define ABI 6u

typedef struct {
    volatile uint32_t keys, buttons;
    volatile uint32_t keys_tap, buttons_tap;
    volatile int32_t enc[NPENC];
    volatile int32_t master;             /* 0..1023 */
    volatile uint8_t key_vel[NKEY];
    volatile uint8_t key_lean[NKEY];
    uint8_t led[NCOL][NLINE];
    uint8_t led_play_green;
    uint16_t lcd[W * H];
    volatile uint32_t lcd_writes;
    uint8_t btn_id[NB];
    uint8_t enc_id[NE - 1];
    int8_t enc_dir[NE - 1];
    uint8_t ready;
} panel_t;

typedef struct {
    uint32_t abi_version;
    const char *id, *name, *version, *source_url;
    const char *family, *license, *gated;
    uint32_t flash_size;
    const char *button_names[NB];
    const void *params;
    uint32_t nparams;
    panel_t *panel;
    const int8_t *keymap;
    void (*options)(const char *, int, int, int);
    int (*boot_options)(int, const char *, int);
    void (*init)(int);
    void (*tick)(uint32_t);
    void (*frame)(void);
    void (*idle)(void);
    void (*audio)(int16_t *, uint32_t);
    int (*midi_in)(uint32_t);
    int (*midi_out_take)(uint32_t *);
    void (*dump)(void);
    void (*stats)(uint32_t *, uint32_t *);
    void (*ui_info)(char *, uint32_t);
    void (*shutdown)(void);
    int (*halted)(void);
    int (*flash_stage)(const uint8_t *, uint32_t);
    uint8_t *(*flash)(void);
    uint32_t (*flash_dirty)(void);
    int (*flash_sync)(void);
    uint32_t (*param_epoch)(void);
    int32_t (*knob_target)(int);
    const char *credits;
} core_t;

/* The FM-1's switch matrix: key id at (row, column); 0..13 are buttons, 14..40 the note keys. LED
 * line l of a column is row l + 1. Buttons and encoders by label, as the stock panel wires them. */
static const int8_t KEYMAP[6][NCOL] = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    { 5, 11,  4, 10,  3,  9,  2,  8, -1, -1, -1},
    {34, 35, 36, 37, 38, 40, 39, 13,  7,  6, 12},
    {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33},
    { 0,  1, 15, 14, 17, 16, 19, 18, 20, 21, 22},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};
static const uint8_t BTN_ID[NB] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};
static const uint8_t ENC_ID[NE - 1] = {0, 1, 6, 2, 3, 4, 5};

static panel_t panel;
static uint8_t image[FLASH_SIZE];
static uint8_t led_pos[NB + NKEY];       /* (column << 2) | line for each label, then each key; 0xFF none */
static uint32_t booted, flash_writes, ms_now, fifo;

/* ---- the flash image: the records from 0 on, framed so a foreign image reads as empty -------- */
#define MAGIC 0x31324D4Fu                /* "OM21" */
typedef char rec_fits[OM_TAPE_MAX + 16u <= REC_SIZE ? 1 : -1];

static uint32_t crc32(const uint8_t *p, uint32_t n)
{
    uint32_t c = ~0u;
    int k;
    while (n--) {
        c ^= *p++;
        for (k = 0; k < 8; k++)
            c = c & 1u ? 0xEDB88320u ^ (c >> 1) : c >> 1;
    }
    return ~c;
}
static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static uint32_t get32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

static void rec_out(int r, const uint8_t *p, uint32_t n)
{
    uint8_t *d = image + (uint32_t)r * REC_SIZE;
    put32(d, MAGIC);
    put32(d + 4, n);
    memcpy(d + 8, p, n);
    put32(d + 8 + n, crc32(d, 8 + n));
    flash_writes++;
}
static const uint8_t *rec_in(int r, uint32_t *n)
{
    const uint8_t *d = image + (uint32_t)r * REC_SIZE;
    *n = get32(d + 4);
    return get32(d) == MAGIC && *n <= REC_SIZE - 16u && get32(d + 8 + *n) == crc32(d, 8 + *n) ? d + 8 : 0;
}
static uint8_t hand[8], hand_was[8];     /* the tape in hand and the light, a version, the PLAY page: as the FM-1 keeps it */
static void hand_now(void)
{
    int c = om_current();
    hand[0] = (uint8_t)c; hand[1] = (uint8_t)(c >> 8); hand[2] = 2; hand[3] = 0;
    put32(hand + 4, om_opts());
}
/* what waits to be written. On the FM-1 that waits for silence, or for SAVE; here too, or a tape being played would be
 * written over and over: all = the host wants everything now */
static void save(int all)
{
    int i, k, urgent = 0;
    uint32_t n, gen;
    for (k = 0; k < 8; k++) {
        const uint8_t *p;
        i = om_tape_dirty(&urgent);
        if (i < 0 || (!all && !urgent && !om_silent())) break;
        p = (const uint8_t *)om_tape(i, &n, &gen);
        rec_out(i, p, n);
        om_tape_saved(i, gen, 1);
    }
    if (!all && !om_silent()) return;
    hand_now();
    for (k = i = 0; k < 8; k++) i |= hand[k] != hand_was[k];
    if (i) { rec_out(8, hand, 8); memcpy(hand_was, hand, 8); }
}
static void load(void)
{
    static uint32_t b[OM_TAPE_MAX / 4u + 1u];        /* (words: the core reads it as such) */
    const uint8_t *p;
    uint32_t n;
    int i;
    for (i = 0; i < 8; i++)
        if ((p = rec_in(i, &n)) && n <= OM_TAPE_MAX) { memcpy(b, p, n); om_tape_load(i, b, n); }
    if ((p = rec_in(8, &n)) && n == 8) { om_set_current(p[0] | p[1] << 8); om_set_opts(get32(p + 4)); }
    hand_now();
    memcpy(hand_was, hand, 8);
}

static int c_flash_stage(const uint8_t *bytes, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < FLASH_SIZE; i++)
        image[i] = bytes && i < n ? bytes[i] : 0xFF;
    return 1;
}
static uint8_t *c_flash(void) { return image; }
static uint32_t c_flash_dirty(void) { return flash_writes; }
static int c_flash_sync(void)
{
    if (booted) save(1);
    return 1;
}

/* ---- the panel ------------------------------------------------------------------------------ */
static uint32_t keys_was, btn_was;
static float gain = 0.64f, gain_now;     /* MASTER, squared as on the FM-1 */

static int velocity(uint32_t k)          /* as the host read it (0: it has none), then PLAY's KEY VEL */
{
    int v = panel.key_vel[k], c = om_key_curve(), d;
    if (v < 1) return 100;
    if (v > 127) v = 127;
    d = v * (127 - v) / 254;
    v += c < 0 ? d : c > 0 ? -d : 0;
    return v < 1 ? 1 : v;
}
static void input(void)
{
    uint32_t keys = panel.keys | panel.keys_tap, raw = panel.buttons | panel.buttons_tap, btn = 0, k;
    uint32_t tapk = panel.keys_tap & ~panel.keys, tapb = 0;
    int32_t m = panel.master;
    for (k = 0; k < NB; k++) {
        if (raw >> BTN_ID[k] & 1u) btn |= 1u << k;
        if ((panel.buttons_tap & ~panel.buttons) >> BTN_ID[k] & 1u) tapb |= 1u << k;
    }
    panel.keys_tap = panel.buttons_tap = 0;
    for (k = 0; k < NKEY; k++)
        if ((keys ^ keys_was) >> k & 1u)
            om_key((int)k, (int)(keys >> k & 1u), velocity(k));
    for (k = 0; k < NB; k++)
        if ((btn ^ btn_was) >> k & 1u)
            om_button((int)k, (int)(btn >> k & 1u));     /* the labels and B_* are the same order */
    keys_was = keys & ~tapk;             /* a tap was down for this millisecond only */
    btn_was = btn & ~tapb;
    for (k = 0; k < NKEY; k++)
        if (tapk >> k & 1u) om_key((int)k, 0, 0);
    for (k = 0; k < NB; k++)
        if (tapb >> k & 1u) om_button((int)k, 0);
    for (k = 0; k < NE - 1; k++) {
        int32_t d = panel.enc[ENC_ID[k]];
        if (d) {
            panel.enc[ENC_ID[k]] = 0;
            om_encoder((int)k, (int)d);  /* the roles and E_* are the same order too */
        }
    }
    if (m < 0) m = 0;
    if (m > 1023) m = 1023;
    om_master((int)(m * 100 / 1023));    /* the picture shows it while it turns */
    gain = (float)m * (1.0f / 1023.0f);
    gain *= gain;
    om_input(ms_now);
}

static void lights(void)
{
    uint32_t b = om_button_leds(), kl = om_key_leds(), i;
    memset(panel.led, 0, sizeof panel.led);
    for (i = 0; i < NB + NKEY; i++) {
        uint8_t q = led_pos[i];
        int on = i < NB ? (int)(b >> i & 1u) : (int)(kl >> (i - NB) & 1u);
        if (q != 0xFF && on)
            panel.led[q >> 2][q & 3u] = 255;
    }
    panel.led_play_green = 0;
}

static void picture(void)
{
    memcpy(panel.lcd, om_frame(ms_now), sizeof panel.lcd);
    panel.lcd_writes++;
}

/* ---- the entry points ----------------------------------------------------------------------- */
static void c_options(const char *path, int no_flash, int save, int headless)
{
    (void)path; (void)no_flash; (void)save; (void)headless;
}
static int c_boot_options(int fail, const char *reason, int stage) { (void)fail; (void)reason; (void)stage; return 1; }
static void c_init(int demo)
{
    uint32_t i, r, c;
    (void)demo;
    for (i = 0; i < NB + NKEY; i++) {
        int id = i < NB ? BTN_ID[i] : 14 + (int)(i - NB);
        led_pos[i] = 0xFF;
        for (r = 1; r <= NLINE; r++)
            for (c = 0; c < NCOL; c++)
                if (KEYMAP[r][c] == id)
                    led_pos[i] = (uint8_t)(c << 2 | (r - 1u));
    }
    memcpy(panel.btn_id, BTN_ID, sizeof panel.btn_id);
    memcpy(panel.enc_id, ENC_ID, sizeof panel.enc_id);
    memset(panel.enc_dir, 1, sizeof panel.enc_dir);
    if (!panel.master)
        panel.master = 820;
    om_init();
    load();
    fifo = 0;
    keys_was = btn_was = 0;
    ms_now = 0;
    booted = 1;
    input();
    picture();
    lights();
}
static void c_tick(uint32_t ms)
{
    if (!booted) return;
    ms_now = ms;
    input();
}
static void c_frame(void)
{
    if (!booted) return;
    picture();
    lights();
}
static void c_idle(void)
{
    if (booted) save(0);
}
/* the core makes blocks of 256 frames, as on the FM-1; the host takes what it likes */
#define BLOCK 256u
static void c_audio(int16_t *out, uint32_t frames)
{
    static int32_t b[BLOCK * 2];
    while (frames--) {
        uint32_t i;
        if (!booted) { *out++ = 0; *out++ = 0; continue; }
        if (!fifo) { om_render(b, BLOCK); fifo = BLOCK; }
        i = (BLOCK - fifo--) * 2u;
        gain_now += (gain - gain_now) * 0.004f;
        for (int c = 0; c < 2; c++) {
            float s = (float)b[i + (uint32_t)c] * gain_now * (1.0f / 256.0f);     /* 24 bit to 16 */
            *out++ = (int16_t)(s > 32767.0f ? 32767.0f : s < -32768.0f ? -32768.0f : s);
        }
    }
}
static int c_midi_in(uint32_t pkt)
{
    uint32_t cin = pkt & 0xFu;
    if (cin >= 0x8u && cin <= 0xEu)
        om_midi((uint8_t)(pkt >> 8), (uint8_t)(pkt >> 16), (uint8_t)(pkt >> 24));
    return 1;
}
static int c_midi_out_take(uint32_t *pkt) { (void)pkt; return 0; }
static void c_dump(void) {}
static void c_stats(uint32_t *shed, uint32_t *cpu) { if (shed) *shed = 0; if (cpu) *cpu = 0; }
static void put_str(char *buf, uint32_t n, const char *s)
{
    uint32_t i = 0;
    if (!buf || !n) return;
    while (s[i] && i + 1 < n) { buf[i] = s[i]; i++; }
    buf[i] = 0;
}
static void c_ui_info(char *buf, uint32_t n) { put_str(buf, n, "OM-2"); }
static void c_shutdown(void)
{
    if (booted) save(1);
}
static int c_halted(void) { return 0; }

static const core_t core = {
    ABI, "om2", "OM-2", OM2_VERSION, OM2_SOURCE_URL, "om2", "MIT", 0, FLASH_SIZE,
    {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+"},
    0, 0, &panel, &KEYMAP[0][0],
    c_options, c_boot_options, c_init, c_tick, c_frame, c_idle, c_audio, c_midi_in, c_midi_out_take, c_dump,
    c_stats, c_ui_info, c_shutdown, c_halted, c_flash_stage, c_flash, c_flash_dirty, c_flash_sync, 0, 0,
    "OM-2 by Owi Mahn. Its FM voices are M-VAVE's (fm1_open, Apache-2.0).",
};

/* ---- the format's exports ------------------------------------------------------------------- */
EXPORT(rfm1_version) int32_t rfm1_version(void) { return 1; }
EXPORT(rfm1_get) const core_t *rfm1_get(uint32_t abi) { return abi == ABI ? &core : 0; }
EXPORT(rfm1_layout) int32_t rfm1_layout(int32_t i)
{
#define P(f) (int32_t)__builtin_offsetof(panel_t, f)
#define C(f) (int32_t)__builtin_offsetof(core_t, f)
    static const int32_t L[] = {
        sizeof(panel_t), P(keys), P(buttons), P(keys_tap), P(buttons_tap), P(enc), P(master), P(key_vel),
        P(key_lean), P(led), P(led_play_green), P(lcd), P(lcd_writes), P(btn_id), P(enc_id), P(enc_dir), P(ready),
        sizeof(core_t), C(abi_version), C(id), C(name), C(version), C(source_url), C(family), C(license), C(gated),
        C(flash_size), C(button_names), C(params), C(nparams), C(panel), C(keymap), C(options), C(credits),
    };
#undef P
#undef C
    return i >= 0 && i < (int32_t)(sizeof L / sizeof L[0]) ? L[i] : -1;
}
/* buffers the host passes in (a path, a staged flash image of up to 1 MiB): a bump allocator over the
 * memory past the linker's heap base, which the fixed memory leaves free */
extern unsigned char __heap_base;
static uint32_t heap_top;
EXPORT(rfm1_alloc) void *rfm1_alloc(uint32_t n)
{
    uint32_t end = (uint32_t)__builtin_wasm_memory_size(0) * 65536u, p;
    if (!heap_top) heap_top = ((uint32_t)&__heap_base + 15u) & ~15u;
    n = (n + 15u) & ~15u;
    if (!n || n > end - heap_top) return 0;
    p = heap_top;
    heap_top += n;
    return (void *)p;
}
EXPORT(rfm1_free) void rfm1_free(void *p) { (void)p; }   /* the pool is never reused: a host allocates a handful of buffers once */
EXPORT(rfm1_options) void rfm1_options(const char *path, int no_flash, int save, int headless) { c_options(path, no_flash, save, headless); }
EXPORT(rfm1_boot_options) int32_t rfm1_boot_options(int fail, const char *reason, int stage) { return c_boot_options(fail, reason, stage); }
EXPORT(rfm1_init) void rfm1_init(int demo) { c_init(demo); }
EXPORT(rfm1_tick) void rfm1_tick(uint32_t ms) { c_tick(ms); }
EXPORT(rfm1_frame) void rfm1_frame(void) { c_frame(); }
EXPORT(rfm1_idle) void rfm1_idle(void) { c_idle(); }
EXPORT(rfm1_audio) void rfm1_audio(int16_t *out, uint32_t frames) { c_audio(out, frames); }
EXPORT(rfm1_midi_in) int32_t rfm1_midi_in(uint32_t pkt) { return c_midi_in(pkt); }
EXPORT(rfm1_midi_out_take) int32_t rfm1_midi_out_take(uint32_t *pkt) { return c_midi_out_take(pkt); }
EXPORT(rfm1_halted) int32_t rfm1_halted(void) { return c_halted(); }
EXPORT(rfm1_shutdown) void rfm1_shutdown(void) { c_shutdown(); }
EXPORT(rfm1_flash_stage) int32_t rfm1_flash_stage(const uint8_t *bytes, uint32_t n) { return c_flash_stage(bytes, n); }
EXPORT(rfm1_flash) uint8_t *rfm1_flash(void) { return c_flash(); }
EXPORT(rfm1_flash_dirty) int32_t rfm1_flash_dirty(void) { return (int32_t)c_flash_dirty(); }
EXPORT(rfm1_flash_sync) int32_t rfm1_flash_sync(void) { return c_flash_sync(); }
EXPORT(rfm1_stats) void rfm1_stats(uint32_t *shed, uint32_t *cpu) { c_stats(shed, cpu); }
EXPORT(rfm1_ui_info) void rfm1_ui_info(char *buf, uint32_t n) { c_ui_info(buf, n); }

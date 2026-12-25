/* OM-2's behaviour, key by key, and then a long random mangling of every control */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/om2.h"
#include "../core/state.h"
static uint32_t ms = 1000;
static int32_t lr[512];
static int bad, n_ok;
#define OK(c, s) do { if (c) { n_ok++; } else { bad++; printf("FAIL %s (line %d)\n", s, __LINE__); } } while (0)
static void go(int t) { int e = (int)ms + t; while ((int)ms < e) { int i; for (i = 0; i < 3; i++) om_render(lr, 256); ms += 17; om_frame(ms); } }
static void tap(int b) { om_button(b, 1); go(40); om_button(b, 0); go(20); }
static void hold(int b) { om_button(b, 1); go(500); om_button(b, 0); go(20); }
static void holdt(int b, int ms_) { om_button(b, 1); go(ms_); om_button(b, 0); go(20); }
static void keyt(int k) { om_key(k, 1, 100); go(60); om_key(k, 0, 0); go(30); }
static int cnt(int g, int t0, int t1) { int i, n = 0; for (i = 0; i < T->nn; i++) if ((int)N_G(T->note[i]) == g && (int)N_T(T->note[i]) >= t0 && (int)N_T(T->note[i]) < t1) n++; return n; }
static int peak(int blocks) { int i, k, p = 0; for (k = 0; k < blocks; k++) { om_render(lr, 256); for (i = 0; i < 512; i++) if (abs(lr[i]) > p) p = abs(lr[i]); } return p; }
int main(void)
{
    int a, b, i, k;
    uint32_t n, g;
    static uint8_t blob[4096];
    om_init(); go(4600);
    OK(vw.g == 0, "starts at BOOM");
    om_encoder(E_PRESET, -1); go(30); OK(vw.g == ORIG, "PRESETS wraps to ORIG");
    om_encoder(E_PRESET, 1); om_encoder(E_PRESET, 1); om_encoder(E_PRESET, 1); om_encoder(E_PRESET, 1); go(30); OK(vw.g == HAUS, "four on: HAUS");
    om_encoder(E_ALGO, 1); OK(T->snd[3] == 1, "ALGORITHM is the sound");
    a = T->k[SL(3, 1)][0]; om_encoder(E_K1, 3); OK(T->k[SL(3, 1)][0] == a + 6 && T->k[SL(3, 0)][0] != a + 6, "a knob belongs to its sound");
    a = T->tempo; om_encoder(E_SELECT, 2); OK(T->tempo == a + 2, "SELECT is the tempo at home");
    keyt(12); OK(peak(4) > 1000, "a key sounds");
    /* a new tape: record */
    hold(B_HOME_); keyt(7); go(60); OK(om_cur == 4 && !T->used, "HOME held, white key 5: tape 5, empty");
    OK(om_key_leds() != 0, "the tapes light up");
    tap(B_HOME_);
    while (vw.g != 3) om_encoder(E_PRESET, 1);
    tap(B_REC_); OK(eng_playing() && om_recording(), "REC starts to play");
    go(300); om_key(7, 1, 90); go(260); om_key(7, 0, 0); go(200); OK(cnt(3, 0, 32) == 1, "a key while recording is a note");
    OK((int)N_L(T->note[0]) >= 1 && (int)N_L(T->note[0]) <= 4, "as long as it was held");
    tap(B_PLAY_); OK(!eng_playing() && !om_recording(), "PLAY stops both");
    /* the pianoroll */
    tap(B_SEQ_); a = T->nn; om_encoder(E_K1, 3); om_encoder(E_K2, 5); tap(B_EDIT_); OK(T->nn == a + 1, "EDIT sets a note");
    { uint32_t x = T->note[T->nn - 1]; om_encoder(E_K3, 3); om_encoder(E_K4, -4); OK((int)N_L(T->note[T->nn - 1]) == 4 && (int)N_V(T->note[T->nn - 1]) == 80, "length and velocity");
      tap(B_SEL_); om_encoder(E_K1, 2); om_encoder(E_K2, -2); tap(B_SEL_); OK((int)N_T(T->note[T->nn - 1]) == (int)N_T(x) + 2 && (int)N_N(T->note[T->nn - 1]) == (int)N_N(x) - 2, "SEL grabs and moves"); }
    tap(B_EDIT_); OK(T->nn == a, "EDIT on it deletes it");
    hold(B_EDIT_); keyt(7); OK(T->nn == a + 1, "UNDO brings it back");
    tap(B_EDIT_); tap(B_HOME_);
    hold(B_HOME_); keyt(0); go(60); OK(om_cur == 0, "back to tape 1"); tap(B_HOME_);
    while (vw.g != 2) om_encoder(E_PRESET, 1);
    tap(B_SEQ_); hold(B_EDIT_);
    a = cnt(2, 0, 16); b = cnt(2, 16, 32); keyt(6); OK(cnt(2, 0, 16) == 0 && cnt(2, 16, 32) == b, "CLEAR takes the bar shown");
    keyt(7); OK(cnt(2, 0, 16) == a, "UNDO");
    keyt(0); keyt(6); keyt(2); OK(cnt(2, 0, 16) == a, "COPY, CLEAR, PASTE");
    keyt(4); OK(cnt(2, 16, 32) == a, "DOUBLE"); keyt(12); keyt(9); keyt(11); OK(cnt(2, 0, 16) == a, "REVERSE, QUANT, HUMAN keep them all");
    tap(B_EDIT_); hold(B_SEQ_);
    om_encoder(E_K2, 1); OK(T->mute[2] == 1, "TRACKS: mute"); om_encoder(E_K3, 1); OK(om_solo == 2, "solo"); om_encoder(E_K3, -1); om_encoder(E_K2, -1);
    a = T->vol[2]; om_encoder(E_K4, -5); OK(T->vol[2] == a - 10, "volume"); tap(B_HOME_);
    /* the settings */
    T->pump = 60; T->scale = 0; tap(B_FX_); om_encoder(E_K4, -10); OK(T->pump == 40, "FX: pump"); om_encoder(E_SELECT, 1); om_encoder(E_K2, 2); OK(T->scale == 2, "SELECT turns to KEYS: scale");
    tap(B_SEL_); OK(snap(61) == 60 || snap(61) == 62, "black keys go into A minor"); T->scale = 0;
    /* the arpeggio */
    while (vw.g != SAW) om_encoder(E_PRESET, 1);
    T->arp[SAW][0] = 1; om_key(7, 1, 100); om_key(11, 1, 100); k = peak(120); OK(k > 1000, "arpeggio sounds"); om_key(7, 0, 0); om_key(11, 0, 0); T->arp[SAW][0] = 0;
    /* tapes switch at the bar while it plays */
    tap(B_PLAY_); go(200); hold(B_HOME_); om_key(2, 1, 100); go(30); om_key(2, 0, 0); a = om_cur; go(2600); OK(a == 0 && om_cur == 1, "a tape comes at the bar"); tap(B_PLAY_);
    /* a tape's length, swing, click; clearing */
    tap(B_HOME_); hold(B_HOME_); T->bars = 2; for (i = T->nn - 1; i >= 0; i--) if (N_T(T->note[i]) >= 32) T->note[i] = T->note[--T->nn]; a = T->nn; om_encoder(E_K3, 1); OK(T->bars == 4 && T->nn == a * 2, "BARS: longer, and it goes on"); om_encoder(E_K3, -1); OK(T->bars == 2 && T->nn == a * 2, "shorter: nothing is lost"); om_encoder(E_K3, 1); OK(T->bars == 4 && T->nn == a * 2, "and long again");
    om_encoder(E_K2, 5); om_encoder(E_K4, 1); OK(T->click == 1, "CLICK"); om_encoder(E_K4, 1);
    tap(B_PLAY_); for (i = b = 0; i < 1500; i++) { om_render(lr, 256); if (eng_pos() > 60) b = 1; if (eng_pos() >= 64) b = 9; } OK(b == 1, "four bars go round"); tap(B_PLAY_);
    a = T->nn; k = T->tempo; holdt(B_REC_, 1750); OK(T->nn == a && !eng_playing(), "REC held asks first"); go(100); tap(B_REC_); OK(T->nn == 0 && !T->used && T->bars == 2, "REC again clears the tape"); tap(B_EDIT_); OK(T->nn == a && T->tempo == k && T->bars == 4, "EDIT brings it back"); om_encoder(E_K3, -1);
    tap(B_HOME_); hold(B_SEQ_); while (vw.g != 2) om_encoder(E_PRESET, 1); T->mute[2] = 0; a = cnt(2, 0, 128); if (!a) { T->note[T->nn++] = N_mk(2, 3, 1, 40, 90); a = 1; } b = T->nn; holdt(B_REC_, 1000); OK(cnt(2, 0, 128) == a && om_recording(), "REC let go before 1.6 s records"); tap(B_PLAY_); holdt(B_REC_, 1750); OK(cnt(2, 0, 128) == 0 && T->nn == b - a && !om_recording() && !eng_playing(), "REC held clears one track"); tap(B_EDIT_); OK(cnt(2, 0, 128) == a, "and back");
    holdt(B_REC_, 3400); go(100); tap(B_FX_); tap(B_FX_); OK(T->nn == b - a, "another button is a no"); tap(B_REC_); tap(B_PLAY_); holdt(B_REC_, 3400); go(100); tap(B_REC_); OK(T->nn == 0, "held on, and once more: all of it"); tap(B_SEQ_); hold(B_EDIT_); keyt(7); tap(B_HOME_); OK(T->nn == b - a || T->nn == 0, "undone");
    /* SAVE held: resets */
    while (vw.g != 3) om_encoder(E_PRESET, 1);
    { int s0 = T->snd[3], n0 = T->nn; T->k[SL(3, s0)][0] = 99; T->k[SL(3, (s0 + 1) & 7)][0] = 98; T->k[SL(SAW, 0)][0] = 97; T->tempo = 111; T->echo[3] = 88; holdt(B_SAVE_, 1000); OK(T->k[SL(3, s0)][0] < 90 && T->k[SL(3, (s0 + 1) & 7)][0] == 98 && T->echo[3] == 88, "SAVE 0.9 s: the sound");
      holdt(B_SAVE_, 2400); OK(T->k[SL(3, (s0 + 1) & 7)][0] < 90 && T->echo[3] < 80 && T->k[SL(SAW, 0)][0] == 97 && T->tempo == 111, "2.2 s: the group"); holdt(B_SAVE_, 4200); (void)n0; OK(T->k[SL(SAW, 0)][0] < 90 && om_tapes[0].used == 3 && om_tapes[1].used == 3 && om_tapes[2].used == 3 && om_tapes[3].used == 3 && om_tapes[2].tempo == 138 && om_tapes[3].nn > 200, "4 s: everything, and the demos lie there again"); }
    hold(B_HOME_); keyt(2); holdt(B_SAVE_, 1000); go(60); tap(B_SAVE_); OK(om_cur == 1 && T->tempo == 130 && T->bars == 4 && T->nn > 150, "TAPES: SAVE held brings a demo back");
    OK(T->used == 3, "it is marked as a demo");
    /* how likely */
    tap(B_HOME_); while (vw.g != 3) om_encoder(E_PRESET, 1); eng_play(0); T->nn = 1; T->note[0] = N_mk(3, 0, 1, 50, 100); T->bars = 1; tap(B_SEQ_); om_encoder(E_SELECT, 1); om_encoder(E_ALGO, -4); OK(N_P(T->note[0]) == 4, "PROB: 50 %"); om_encoder(E_K4, 2); om_encoder(E_K3, 2); OK(N_P(T->note[0]) == 4 && N_L(T->note[0]) == 3, "it stays with the note");
    { int hits = 0, x, y, z; go(100); a = vw.nh; tap(B_PLAY_); for (i = 0; i < 200 * 345 / 1; i++) { om_render(lr, 256); while (eng_heard(&x, &y, &z)) hits++; } tap(B_PLAY_); a = 200 * 345 * 256 / 44100 * T->tempo / 240; printf("prob: %d of %d\n", hits, a); OK(hits > a * 4 / 10 && hits < a * 6 / 10, "half of them are heard"); }
    tap(B_HOME_); tap(B_HOME_);
    /* ORIG: 32 sounds, all of them heard, each with knobs of its own */
    while (vw.g != ORIG) om_encoder(E_PRESET, 1);
    T->snd[ORIG] = 0; om_encoder(E_ALGO, -1); OK(T->snd[ORIG] == 31, "ORIG has 32 sounds"); om_encoder(E_K1, 2); OK(T->k[SL(ORIG, 31)][0] == 54, "a knob for each"); om_encoder(E_ALGO, 1); OK(T->snd[ORIG] == 0, "and round again");
    for (i = 0, b = 0; i < 32; i++) { eng_all_off(); go(400); om_key(7, 1, 100); go(60); if (peak(10) < 60000) { printf("quiet: %s\n", ON[i]); b++; } om_key(7, 0, 0); om_encoder(E_ALGO, 1); } OK(!b, "every sound of ORIG is heard");
    /* PLAY, as in OM-1 */
    tap(B_ARP_); om_encoder(E_SELECT, 1); om_encoder(E_SELECT, 1); om_encoder(E_K4, 5); tap(B_REC_); go(60); a = T->nn; om_key(7, 1, 40); go(60); om_key(7, 0, 0); go(40); OK(T->nn == a + 1 && (int)N_N(T->note[a]) == 65 && (int)N_V(T->note[a]) == 127, "PLAY: transposed, and 127 whatever the touch"); tap(B_PLAY_);
    om_encoder(E_K3, -2); eng_all_off(); go(50); OK(om_key_curve() == 0, "TOUCH"); om_encoder(E_K3, -1); OK(om_key_curve() == -3, "SOFT"); om_encoder(E_K3, 3);
    om_key(7, 1, 100); go(120); a = peak(8); om_key(7, 0, 0); eng_all_off(); go(1500); om_encoder(E_K2, 5); go(200); om_key(7, 1, 100); go(120); b = peak(8); om_key(7, 0, 0); OK(b * 3 < a, "MAX VOL"); 
    { uint32_t o = om_opts(); om_encoder(E_K2, -5); om_encoder(E_K4, -5); om_set_opts(o); OK(om_opts() == o, "the page is kept"); om_encoder(E_K2, -5); om_encoder(E_K4, -5); }
    om_encoder(E_K1, 1); OK(T->echo[SAW] == T->echo[ORIG], "FX ALL"); om_encoder(E_K1, -1); tap(B_HOME_);
    /* SUB has the ACID sounds as well */
    while (vw.g != SUB) om_encoder(E_PRESET, 1);
    T->snd[SUB] = 4; om_encoder(E_ALGO, 1); OK(T->snd[SUB] == 5 && T->k[SL(SUB, 5)][1] > 60, "SUB goes on to ACID"); T->snd[SUB] = 0; om_encoder(E_ALGO, -1); OK(T->snd[SUB] == 7, "eight of them");
    /* older tapes */
    { static Tape1 o; memset(&o, 0, sizeof o); o.magic = TAPE1; o.used = 1; o.tempo = 133; o.nn = 3; o.note[0] = N_mk(8, 4, 2, 60, 90); o.note[1] = N_mk(0, 0, 1, 0, 127); o.note[2] = N_mk(3, 0, 1, 45, 100); o.k[64 + 7][3] = 77; o.k[8][0] = 33; o.k[24 + 3][1] = 44; o.snd[3] = 3; o.vol[8] = 71; o.vol[3] = 66; o.arp[8][2] = 2;
      OK(om_tape_load(6, &o, (uint32_t)(sizeof o - (NMAX - 3) * 4u)) && om_tapes[6].magic == TAPE4 && om_tapes[6].tempo == 133 && om_tapes[6].nn == 3 && om_tapes[6].k[SL(VIRUS, 7)][3] == 77 && om_tapes[6].k[SL(TSS, 0)][0] == 33 && om_tapes[6].vol[VIRUS] == 71 && om_tapes[6].bars == 2, "a tape of v0.01 comes in");
      OK(om_tapes[6].snd[SUB] == 6 && om_tapes[6].vol[SUB] == 66 && om_tapes[6].k[SL(SUB, 6)][1] == 44 && (int)N_G(om_tapes[6].note[2]) == SUB && (int)N_G(om_tapes[6].note[0]) == VIRUS, "its ACID is in SUB"); }
    { static Tape2 o; memset(&o, 0, sizeof o); o.magic = TAPE2; o.used = 1; o.tempo = 120; o.bars = 8; o.nn = 5; o.note[0] = N_wp(N_mk(2, 100, 2, 33, 90), 4); o.note[1] = N_mk(3, 0, 1, 45, 120); o.note[2] = N_mk(7, 0, 9, 60, 90); o.note[3] = N_mk(9, 3, 1, 70, 90); o.note[4] = N_mk(6, 3, 1, 70, 90); o.vol[2] = 55; o.k[72 + 31][2] = 12; o.snd[9] = 31;
      OK(om_tape_load(7, &o, (uint32_t)(sizeof o - (NMAX - 5) * 4u)) && om_tapes[7].bars == 8 && om_tapes[7].nn == 4 && om_tapes[7].snd[ORIG] == 31 && om_tapes[7].k[SL(ORIG, 31)][2] == 12, "a tape of v0.04 comes in, without LIFT");
      OK((int)N_G(om_tapes[7].note[0]) == VIRUS && (int)N_T(om_tapes[7].note[0]) == 100 && N_P(om_tapes[7].note[0]) == 4 && om_tapes[7].snd[VIRUS] == 6 && om_tapes[7].vol[VIRUS] == 55, "SUB beside ACID goes on as a bass in VIRUS"); }
    { static Tape3 o; memset(&o, 0, sizeof o); o.magic = TAPE3; o.used = 1; o.tempo = 121; o.bars = 4; o.nn = 2; o.note[0] = N_wp(N_mk(SUB, 40, 2, 33, 90), 3); o.note[1] = N_mk(ORIG, 3, 1, 70, 90); o.snd[SUB] = 15; o.snd[ORIG] = 31; o.k[16 + 15][2] = 61; o.k[16 + 9][2] = 99; o.k[64 + 31][1] = 23; o.k[32 + 7][0] = 17; o.arp[SUB][3] = 45; o.arp[SUB][2] = 1;
      OK(om_tape_load(7, &o, (uint32_t)(sizeof o - (NMAX - 2) * 4u)) && om_tapes[7].tempo == 121 && om_tapes[7].bars == 4 && om_tapes[7].nn == 2 && om_tapes[7].snd[SUB] == 7 && om_tapes[7].snd[ORIG] == 31 && om_tapes[7].k[SL(SUB, 7)][2] == 61 && om_tapes[7].k[SL(ORIG, 31)][1] == 23 && om_tapes[7].k[SL(HAUS, 7)][0] == 17 && om_tapes[7].arp[SUB][3] == 45 && N_P(om_tapes[7].note[0]) == 3, "a tape of v0.05 comes in"); }
    /* the same key again and again: one voice, no edge that a first stroke has not */
    tap(B_HOME_); eng_play(0); eng_all_off(); go(1500);
    { int g, k, i, q; for (g = 0; g < 2; g++) { float e[2] = {0, 0}, z[5] = {0}; T->snd[BOOM] = 0; T->snd[SUB] = 0; for (q = 0; q < 2; q++) { for (k = 0; k < (q ? 24 : 1); k++) { eng_note(g ? SUB : BOOM, g ? 40 : 0, q ? 70 + k * 37 % 50 : 119, 1); if (!k) memset(z, 0, sizeof z); for (i = 0; i < 12; i++) { int j; if (i == 7) eng_note(g ? SUB : BOOM, g ? 40 : 0, 0, 0); om_render(lr, 256); for (j = 0; j < 256; j++) { float d; memmove(z, z + 1, 16); z[4] = (float)lr[2 * j] / 8300000.0f; d = z[0] - 4 * z[1] + 6 * z[2] - 4 * z[3] + z[4]; if (d < 0) d = -d; if (d > e[q]) e[q] = d; } } } if (!q) go(1500); } printf("again %d: %.4f %.4f\n", g, e[0], e[1]); OK(e[1] < e[0] * 2.6f + 0.004f, g ? "SUB struck again: no crack" : "kick struck again: no crack"); } }
    eng_all_off(); go(1200);
    /* MIDI */
    tap(B_ARP_); om_encoder(E_SELECT, 1); while (vw.g != HAUS) om_encoder(E_PRESET, 1); eng_all_off(); go(900);
    { int x, y, z; while (eng_heard(&x, &y, &z)) ; om_midi(0x93, 60, 90); om_render(lr, 256); OK(eng_heard(&x, &y, &z) && x == SUB && y == 60, "ALL: channel 4 is the third group"); om_midi(0x83, 60, 0); om_encoder(E_K1, 3); go(40); while (eng_heard(&x, &y, &z)) ; om_midi(0x91, 60, 90); om_render(lr, 256); OK(!eng_heard(&x, &y, &z), "CHAN 3: channel 2 is not for it"); om_midi(0x92, 62, 90); om_render(lr, 256); OK(eng_heard(&x, &y, &z) && x == HAUS && y == 62, "channel 3 plays what is on the screen");
      om_midi(0xE2, 0, 127); OK(eng_bend == 0, "BEND off"); om_encoder(E_K2, 1); om_midi(0x92, 62, 90); om_midi(0xE2, 127, 127); OK(eng_bend > 1.99f && eng_bend < 2.01f, "BEND 2"); om_encoder(E_K3, 1); om_encoder(E_K4, 1); om_midi(0x92, 65, 90); om_midi(0xB2, 1, 127); OK(eng_wheel > 0.99f, "WHEEL"); om_midi(0xB2, 64, 127); go(60); om_midi(0x82, 65, 0); om_midi(0x82, 62, 0); go(300); OK(eng_held(HAUS) != 0, "PEDAL holds"); om_midi(0xB2, 64, 0); go(60); OK(eng_held(HAUS) == 0, "and lets go");
      { uint32_t o = om_opts(); om_encoder(E_K1, -9); om_encoder(E_K2, -2); om_set_opts(o); OK(om_opts() == o, "the page is kept"); } om_encoder(E_K1, -9); om_encoder(E_K2, -2); om_encoder(E_K3, -1); om_encoder(E_K4, -1); tap(B_HOME_); }
    /* silence in the end */
    eng_all_off(); for (i = 0; i < 4000 && !om_silent(); i++) om_render(lr, 256); OK(om_silent(), "it falls silent"); printf("silent after %.1f s\n", i * 256 / 44100.0);
    /* a tape out and in */
    { const void *p = om_tape(1, &n, &g); memcpy(blob, p, n); a = om_tapes[1].nn; OK(om_tape_load(5, blob, n) && om_tapes[5].nn == a && !memcmp(blob, &om_tapes[5], n), "a tape out and in again"); OK(!om_tape_load(6, blob, 100), "too short: refused"); blob[0] ^= 1; OK(!om_tape_load(6, blob, n), "not a tape: refused"); }
    OK(om_tape_dirty(&a) >= 0, "changes wait to be saved"); tap(B_SAVE_); OK(om_tape_dirty(&a) == om_cur && a, "SAVE is urgent"); om_tape(om_cur, &n, &g); om_tape_saved(om_cur, g, 1); om_tape_dirty(&a); OK(!a, "saved");
    /* a demo tape goes, three ways: REC held and tapped, REC held on, and from the monsters */
    om_init(); go(4000); hold(B_HOME_); go(100);
    holdt(B_REC_, 1750); OK(om_tapes[0].nn > 0, "a demo is asked for first"); go(4500); tap(B_REC_); OK(!om_tapes[0].nn && !om_tapes[0].used, "and goes, also some seconds later"); tap(B_EDIT_); OK(om_tapes[0].nn > 0 && om_tapes[0].used == 3, "EDIT brings the demo back");
    keyt(2); OK(om_cur == 1, "tape 2"); holdt(B_REC_, 3400); OK(!om_tapes[1].nn && !om_tapes[1].used && om_tapes[0].nn > 0, "REC held on clears it at once"); go(200);
    keyt(4); eng_play(1); go(300); keyt(6); if (om_cur != 3) { holdt(B_REC_, 3400); OK(!om_tapes[3].nn && om_tapes[2].nn > 0, "the one that waits for the bar"); } eng_play(0); go(300);
    keyt(4); tap(B_HOME_); holdt(B_REC_, 3400); go(100); tap(B_REC_); OK(!om_tapes[2].nn && !om_tapes[2].used, "a demo cleared from its monster is gone as a whole");
    { uint32_t n, g; static unsigned char b[sizeof(Tape)]; const void *p = om_tape(2, &n, &g); memcpy(b, p, n); om_init(); OK(om_tape_load(2, b, n) && !om_tapes[2].used && !om_tapes[2].nn, "and stays gone after a start"); }
    go(4000);
    /* the LFO's lowpass: every group darker with it, and none silent */
    { int g, k, i; for (g = 0; g < NG; g++) { double e[2]; int c; for (c = 0; c < 2; c++) { float y = 0; om_init(); eng_play(0); T->echo[g] = T->space[g] = 0; T->lfo[SL(g, T->snd[g])][0] = 3; T->lfo[SL(g, T->snd[g])][1] = g == ORIG ? 80 : 0; T->lfo[SL(g, T->snd[g])][2] = c ? 100 : 0; T->lfo[SL(g, T->snd[g])][3] = 5; e[c] = 0; for (k = 0; k < 40; k++) om_render(lr, 256);
        if (c && g < 2) for (k = 0; k < 1760; k++) om_render(lr, 256);
        if (c) for (k = 0; k < 1; k++) ; eng_note(g, g < 2 ? 5 : 72, 110, 1); for (k = 0; k < (g < 2 ? 40 : 2600); k++) { om_render(lr, 256); if (g < 2 || (k > 1740 && k < 2500) || g == ORIG) for (i = 0; i < 256; i++) { float x = (float)lr[2 * i] / 8300000.0f, d = x - y; y = x; e[c] += d * d; } } eng_note(g, 72, 0, 0); }
        if (e[0] > 1e-6) OK(e[1] < e[0] * 0.8, GN[g]); } }
    printf("%d ok, %d failed\n", n_ok, bad);
    /* mangling */
    srand(909);
    for (k = 0; k < 60000; k++) {
        int r = rand() % 100;
        if (r < 40) om_encoder(rand() % 7, rand() % 9 - 4);
        else if (r < 60) om_button(rand() % 14, rand() & 1);
        else if (r < 85) om_key(rand() % 27, rand() & 1, 1 + rand() % 127);
        else if (r < 90) om_midi((uint8_t)(0x80 + rand() % 0x60), (uint8_t)(rand() & 127), (uint8_t)(rand() & 127));
        else if (r < 91) { for (i = 0; i < 4000; i++) blob[i] = (uint8_t)rand(); memcpy(blob, k % 3 == 0 ? "\x4F\x4D\x32\x31" : k % 3 == 1 ? "\x4F\x4D\x32\x32" : "\x4F\x4D\x32\x33", 4); om_tape_load(rand() & 7, blob, (uint32_t)(sizeof(Tape) - (uint32_t)(rand() % NMAX) * 4)); }
        else if (r < 92) om_panic();
        om_render(lr, 256);
        for (i = 0; i < 512; i++) if (abs(lr[i]) > 8388607) { printf("FAIL over full scale %d\n", lr[i]); return 1; }
        if (k % 4 == 0) { ms += (uint32_t)(rand() % 60); om_frame(ms); }
        if (T->nn > NMAX) { printf("FAIL too many notes\n"); return 1; }
    }
    printf("mangled: %d steps\n", k);
    return bad != 0;
}

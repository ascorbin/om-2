#!/usr/bin/env python3
"""ORIG's 32 voices (core/orig_voices.h): 28 from the FM-1's own V15 bank, three made for OM-1, one for OM-2.
  python3 tools/orig_voices.py BANK.json ORIG_VOICES.PY-OF-OM-1 INST_ORIG.C-OF-OM-1 [GAINS.json] > core/orig_voices.h
The bank is M-VAVE's (https://github.com/m-vave/fm1_open, app/fm_factory.inc, Apache-2.0), unpacked to 128 x 128 numbers."""
import json, re, sys
bank = json.load(open(sys.argv[1]))
src = open(sys.argv[2]).read(); src = src[src.index('def op('):src.index('LIST =')]
ns = {}; exec(src, ns); op, voice, OFF = ns['op'], ns['voice'], ns['OFF']
VIBES = voice([op([99, 40, 26, 46], [99, 84, 0, 0], 99, 1, det=6, kvs=2, rs=2, ams=2),
               op([99, 62, 48, 60], [99, 40, 0, 0], 56, 4, kvs=4, rs=2),
               op([99, 40, 26, 46], [99, 84, 0, 0], 92, 1, det=9, kvs=2, rs=2, ams=2),
               op([99, 80, 70, 70], [99, 0, 0, 0], 66, 14, kvs=5, rs=3),
               op([99, 58, 46, 52], [99, 30, 0, 0], 78, 4, kvs=3, rs=2, ams=2), OFF], 5, 0, lfo=(34, 0, 0, 55))
B = lambda i: bank[i]
# name shown, voice, held (VIBE is a vibrato; else a tremolo), bank place
L = [('E.PIANO 1', 0, 0), ('E.PIANO 2', 16, 0), ('PIANO 2', 4, 0), ('PIANO 6', 20, 0), ('CLAV 1', 'CLAV', 0), ('GUITAR 4', 44, 0), ('ORGAN 1', 1, 1), ('ORGAN 3', 9, 1),
     ('BASS 1', 55, 0), ('BASS 4', 46, 0), ('BASS 5', 50, 0), ('BASS 6', 54, 0), ('SYN BASS 1', 35, 0), ('SYN BASS 2', 39, 0), ('SYN BASS 8', 63, 0), ('MONO M', 103, 1),
     ('BRASS 1', 64, 1), ('BRASS 4', 76, 1), ('STRINGS 4', 78, 1), ('VOICE 5', 83, 1), ('HARMONICA', 'HARMONICA', 1), ('WOODWIND 4', 77, 1), ('SYN LEAD 1', 2, 1), ('SYN LEAD 8', 30, 1),
     ('TUB BELLS', 120, 0), ('MARIMBA', 'MARIMBA', 0), ('VIBES', 'VIBES', 0), ('STEEL DRUM', 113, 0), ('HARP 1', 104, 0), ('KALIMBA', 117, 0), ('COWBELL', 106, 0), ('LOG DRUM', 105, 0)]
ns['VIBES'] = VIBES
V = [ns[i] if isinstance(i, str) else bank[i] for _, i, _ in L]
t = open(sys.argv[3]).read(); t = t[t.index('ALG[32][6] = {'):]; t = t[:t.index('};')]
ALG = [[int(x, 16) for x in re.findall(r'0x(\w\w)', g)] for g in re.findall(r'\{(0x[^{}]*)\}', t)]
def graph(a):
    bus = {1: [], 2: []}; E = []; car = []; fb = 0
    for k, f in enumerate(a):
        o = 6 - k
        if f & 0xC0 == 0xC0: fb = o
        i = (f >> 4) & 3
        if i in bus: E += [(m, o) for m in bus[i]]
        q = f & 3
        if q == 0: car.append(o)
        else: bus[q] = (bus[q] if f & 4 else []) + [o]
    return E, car, fb
def lay(E, car):
    d = {c: 0 for c in car}
    for _ in range(6):
        for m, o in E:
            if o in d: d[m] = max(d.get(m, 0), d[o] + 1)
    x = {}; cur = [0]; own = {}
    for m, o in E: own.setdefault(m, []).append(o)
    def put(o):
        ms = sorted(m for m, q in E if q == o and min(own[m]) == o and m not in x)
        if not ms: x[o] = cur[0]; cur[0] += 1; return
        for m in ms: put(m)
        x[o] = sum(x[m] for m in ms) / len(ms)
    for c in sorted(car): put(c)
    for m in own:
        if len(own[m]) > 1: x[m] = sum(x[o] for o in own[m]) / len(own[m])
    c = (max(x.values()) + min(x.values())) / 2
    return {o: (round((x[o] - c) * 12), d[o]) for o in range(1, 7)}
gain = json.load(open(sys.argv[4])) if len(sys.argv) > 4 else [1.0] * 32
if __name__ == '__main__':
    assert len(L) == 32 and len({v for _, v, _ in L}) == 32
    print('''/* OM-2 - ORIG's voices, in the DX7's packed layout (operator 6 first, 17 bytes each; then the pitch envelope,
 * algorithm, feedback, LFO, transpose). Written by tools/orig_voices.py: do not edit.
 *
 * SPDX-License-Identifier: Apache-2.0
 * The voices marked with a bank place are M-VAVE's original V15 factory voices, from fm1_open
 * (https://github.com/m-vave/fm1_open, app/fm_factory.inc, Apache-2.0), their parameters unchanged. The others
 * were made for OM-1 and OM-2. */
static const uint8_t ORIG_VOICE[32][118] = {''')
    for (n, i, h), v in zip(L, V):
        assert len(v) == 128 and all(0 <= x < 128 for x in v), n
        print(f"    {{   /* {n}: {'made by hand' if isinstance(i, str) else 'the FM-1 bank, place %d, %s' % (i + 1, ''.join(map(chr, bank[i][118:])).strip())} */")
        for k in range(0, 118, 30): print('        ' + ','.join(map(str, v[k:min(k + 30, 118)])) + ',')
        print('    },')
    print('};\n/* held ones: VIBE is a vibrato; struck ones: a tremolo */\nstatic const uint8_t ORIG_HELD[32] = {' + ', '.join(str(h) for _, _, h in L) + '};')
    print('/* loudness, measured on one phrase (port/host/level.c) */\nstatic const float ORIG_GAIN[32] = {' + ', '.join('%.3ff' % g for g in gain) + '};')
    h = open('core/orig_graph.h', 'w')
    h.write('/* ORIG\'s picture: a voice\'s six operators as its algorithm wires them. Written by tools/orig_voices.py.\n * x (twelfths), height and level of operators 1..6; who drives whom (tens, ones; 0: no more); who sounds (bits); feedback */\n'
            'typedef struct { int8_t x[6]; uint8_t h[6], v[6], e[6], car, fb; } Graph;\nstatic const Graph ORIG_G[32] = {\n')
    out = []
    for (n, _, _), v in zip(L, V):
        E, car, fb = graph(ALG[v[110]]); p = lay(E, car); e = [a * 10 + b for a, b in E]; assert len(e) < 7
        ol = [v[(6 - o) * 17 + 14] for o in range(1, 7)]
        h.write('    {{%s}, {%s}, {%s}, {%s}, %d, %d},   /* %s */\n' % (', '.join(str(p[o][0]) for o in range(1, 7)), ', '.join(str(p[o][1]) for o in range(1, 7)), ', '.join(map(str, ol)), ', '.join(map(str, (e + [0] * 6)[:6])), sum(1 << (o - 1) for o in car), fb, n))
        out.append(dict(b='ABCD'[len(out) >> 3], n=n, p=0 if isinstance(dict((a, i) for a, i, _ in L)[n], str) else dict((a, i) for a, i, _ in L)[n] + 1, a=v[110] + 1, o=[[p[o][0] / 12, p[o][1], ol[o - 1]] for o in range(1, 7)], e=E, c=car, f=fb))
    h.write('};\n'); h.close()
    json.dump(dict(snd=out, v=V), open('/tmp/orig_design.json', 'w'))

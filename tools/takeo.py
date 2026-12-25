#!/usr/bin/env python3
"""core/takeo.h: the dragon's thirty drawings by Owi Mahn, traced (takeo.json, 0..1000), as eighths of a pixel."""
import json, sys
d = json.load(open(sys.argv[1])); S = 0.246; o = []; at = []
q = lambda p: ', '.join('%d,%d' % (round((x * S - 3) * 8), round((y * S - 7) * 8)) for x, y in p)
run = []; n = 0
for f in d:
    at.append(n)
    for kind, L in ((1, f['b']), (2, f['f'][:1]), (3, [f['m']] if f['m'] else []), (4, f['l']), (5, [f['e']] if f['e'] else [])):
        for p in L:
            if len(p) < 1: continue
            run.append('%d,%d, %s' % (kind, len(p), q(p))); n += 2 + 2 * len(p)
    run.append('0,0'); n += 2
print('/* VIRUS, the dragon: thirty drawings by Owi Mahn, traced (tools/takeo.py). Runs of kind, number, points in eighths of a pixel:\n * 1 body, 2 a piece of screen tone, 3 mouth, 4 a line, 5 the eyes; 0 ends a drawing */')
print('static const uint16_t TAKEO_AT[30] = {%s};' % ', '.join(map(str, at)))
print('static const int16_t TAKEO[%d] = {' % n)
for r in run: print('    ' + r + ',')
print('};')

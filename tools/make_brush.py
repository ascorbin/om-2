#!/usr/bin/env python3
"""The dry brush, core/brush.h: a 128 x 128 tile that repeats. Every stroke has a rank; a texel holds the rank of the
highest stroke that covers it. The firmware keeps the ranks above a line, so one tile paints dense and sparse."""
import math, random
N = 128
random.seed(909)
best = [0.0] * (N * N)
M = 150
for i in range(M):
    rank = 1 - (i + .5) / M
    x, y, L, w, bend = random.random() * N, random.random() * N, 9 + random.random() * 24, 1.3 + random.random() * 3.4, random.uniform(-4, 4)
    ang = random.gauss(0, .2)
    pts = []
    for k in range(9):
        u = k / 4 - 1
        a, b = u * L, bend * (1 - u * u)
        pts.append((x + a * math.cos(ang) - b * math.sin(ang), y + a * math.sin(ang) + b * math.cos(ang)))
    for yy in range(int(y - L - 9), int(y + L + 9)):
        for xx in range(int(x - L - 9), int(x + L + 9)):
            d = 1e9
            for (a, b), (c, e) in zip(pts, pts[1:]):
                vx, vy = c - a, e - b
                t = max(0, min(1, ((xx - a) * vx + (yy - b) * vy) / (vx * vx + vy * vy + 1e-9)))
                d = min(d, math.hypot(xx - a - t * vx, yy - b - t * vy))
            cov = max(0, min(1, w - d + .5))
            if cov:
                j = (yy % N) * N + xx % N
                best[j] = max(best[j], cov * rank)
v = [round(255 * q) for q in best]
for th in (40, 80, 120, 160, 200):
    print(th, sum(q > th for q in v) / len(v))
with open('core/brush.h', 'w') as f:
    f.write('/* made by tools/make_brush.py */\nstatic const uint8_t BRUSH[16384] = {\n')
    for j in range(0, N * N, 32):
        f.write(','.join(map(str, v[j:j + 32])) + ',\n')
    f.write('};\n')

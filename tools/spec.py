import sys, numpy as np, wave
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
fs = sys.argv[2:]; n = len(fs); c = 8 if n > 8 else 1; r = (n + c - 1) // c
fig, ax = plt.subplots(r, c, figsize=(18, 2.0 * r if c > 1 else 4 * r), squeeze=False)
for a in ax.flat: a.axis('off')
for a, f in zip(ax.flat, fs):
    w = wave.open(f); d = np.frombuffer(w.readframes(w.getnframes()), np.int16).reshape(-1, 2).mean(1) / 32768
    a.specgram(d + 1e-9, 1024, 44100, noverlap=512, vmin=-130, vmax=-35, cmap='magma'); a.set_ylim(0, 16000 if c > 1 else 20000); a.set_title(f.split('/')[-1][:-4], fontsize=8)
plt.tight_layout(pad=.3); plt.savefig(sys.argv[1], dpi=70)

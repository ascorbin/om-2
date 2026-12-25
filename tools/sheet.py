import sys, numpy as np
from PIL import Image
d = np.fromfile(sys.argv[1], dtype='>u2').reshape(-1, 240, 240)
z = int(sys.argv[4]) if len(sys.argv) > 4 else 1
idx = eval(sys.argv[5]) if len(sys.argv) > 5 else range(len(d))
d = d[list(idx)]
n = int(sys.argv[3]) if len(sys.argv) > 3 else 6
rgb = np.stack([(d >> 11) * 255 // 31, (d >> 5 & 63) * 255 // 63, (d & 31) * 255 // 31], -1).astype(np.uint8)
r = (len(d) + n - 1) // n
im = Image.new('RGB', (n * 248 * z, r * 248 * z), (60, 60, 60))
for i, p in enumerate(rgb):
    im.paste(Image.fromarray(p).resize((240 * z, 240 * z), 0), ((i % n) * 248 * z + 4, (i // n) * 248 * z + 4))
im.save(sys.argv[2])

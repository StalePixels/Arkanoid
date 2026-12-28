#!/usr/bin/env python3
"""Makes a sheet of pictures beside the original: sheet.py OUT SCALE COLUMNS NAME ..."""
import os
import sys

from PIL import Image

import plan
from paint import ITEMS, ROOT, bits

out, scale, columns, names = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4:]
cells = []
for name in names:
    im = Image.open(os.path.join(ROOT, 'art', name + '.png'))
    data = [plan.rgb((0, 1, 4)) if v == plan.CLEAR else tuple(im.getpalette()[v * 3:v * 3 + 3]) for v in im.getdata()]
    rgb = Image.new('RGB', im.size)
    rgb.putdata(data)
    pair = Image.new('RGB', (im.width, im.height * 2 + 1), (90, 0, 90))
    if name in ITEMS:
        old = Image.new('RGB', im.size)
        old.putdata([(255, 255, 255) if v else (0, 0, 0) for r in bits(name) for v in r])
        pair.paste(old, (0, 0))
    pair.paste(rgb, (0, im.height + 1))
    cells.append(pair)
w, h = max(c.width for c in cells) + 2, max(c.height for c in cells) + 2
sheet = Image.new('RGB', (w * columns, h * ((len(cells) + columns - 1) // columns)), (90, 0, 90))
for n, c in enumerate(cells):
    sheet.paste(c, (n % columns * w, n // columns * h))
os.makedirs(os.path.dirname(out) or '.', exist_ok=True)
sheet.resize((sheet.width * scale, sheet.height * scale), Image.NEAREST).save(out)

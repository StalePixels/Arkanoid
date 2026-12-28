"""What the painters share: the pixels of the original, and the PNGs.

A picture is a list of rows of indexes. bits() has the original's pixels, 1 for a
set bit, the way they are on the screen."""
import json
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from orig import DATA  # noqa: E402

import plan  # noqa: E402

CLEAR = plan.CLEAR
ITEMS = {i['id']: i for i in json.load(open(os.path.join(ROOT, 'tools', 'map', 'map.json')))}
AROUND = ((0, -1), (-1, 0), (1, 0), (0, 1))


def bits(name):
    i = ITEMS[name]
    data = b''.join(DATA[p['offset']:p['offset'] + p['length']] for p in i['pieces'])
    if i['kind'] == 'screen':
        rows = [data[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2:][:32] for y in range(192)]
    else:
        w = i['width_bytes']
        rows = [data[y * w:y * w + w] for y in range(i['height'])]
        if i.get('turned'):
            rows = [r[::-1] if y & 1 else r for y, r in enumerate(rows)]
    return [[v >> (7 - k) & 1 for v in r for k in range(8)] for r in rows]


def size(p):
    return len(p[0]), len(p)


def at(p, x, y, other=0):
    w, h = size(p)
    return p[y][x] if 0 <= x < w and 0 <= y < h else other


def outside(p, value=0, right=True):
    """Where the background is: pixels of `value` that the edge of the picture leads
    to. The right edge does not count when the thing itself is cut there."""
    w, h = size(p)
    out = [[False] * w for _ in range(h)]
    todo = [(x, y) for x in range(w) for y in (0, h - 1)] + [(x, y) for y in range(h) for x in ((0, w - 1) if right else (0,))]
    while todo:
        x, y = todo.pop()
        if 0 <= x < w and 0 <= y < h and not out[y][x] and p[y][x] == value:
            out[y][x] = True
            todo += [(x + dx, y + dy) for dx, dy in AROUND]
    return out


def checker(p, x, y):
    """Whether the pixel is in an area of alternate pixels, the original's grey"""
    v = p[y][x]
    return (sum(at(p, x + dx, y + dy, v) != v for dx, dy in AROUND) >= 3
            and sum(at(p, x + dx, y + dy, 1 - v) == v for dx, dy in ((-1, -1), (1, -1), (-1, 1), (1, 1))) >= 2)


def blank(w, h, v=CLEAR):
    return [[v] * w for _ in range(h)]


def save(name, p, colours):
    w, h = size(p)
    im = Image.new('P', (w, h))
    im.putpalette(plan.flat(colours))
    im.putdata([v for r in p for v in r])
    path = os.path.join(ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)

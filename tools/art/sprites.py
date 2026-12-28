#!/usr/bin/env python3
"""Paints the things that move."""
import plan
from paint import CLEAR, ITEMS, at, bits, blank, checker, outside, save, size

A = plan.SPRITES_AT
METAL, STEEL, RED, GREEN, PINK, GOLD, BLUE, ORANGE = [A[n] for n in ('metal', 'steel', 'red', 'green', 'pink', 'gold', 'blue', 'orange')]


def put(name, p):
    save(name, p, plan.SPRITES)


# --- the bat: rows 0 to 7 are the bat, 8 to 11 its shadow ---
CAP = [3, 4, 5, 4, 3, 2, 1, 1]
BODY = [4, 5, 6, 5, 4, 3, 2, 1]


def bat_colours(p, laser=False):
    """The colour of every place of a bat, set or not"""
    w, h = size(p)
    full = p[7]
    x0 = min(x for y in range(8) for x in range(w) if p[y][x])
    x1 = max(x for y in range(7) for x in range(w) if p[y][x])
    out = blank(w, h)
    for y in range(8):
        for x in range(x0, x1 + 2):
            e = min(x - x0, x1 - x)
            if e in (5, 6):
                c = METAL + (0 if e == 5 else max(1, BODY[y] - 1))
            elif e < 5:
                c = (GOLD if laser else RED) + CAP[y]
                if e == 0:
                    c = max(c - 1, GOLD if laser else RED)
            else:
                c = METAL + BODY[y]
                if laser and y in (2, 3) and e >= 9:
                    c = RED + 5 - y % 2
            out[y][x] = c
    for y in range(8, 12):
        out[y] = [0] * w
    return out, full


def bat(name, laser=False):
    p = bits(name)
    out, w = outside(p), size(p)[0]
    c, _ = bat_colours(p, laser)
    q = blank(*size(p))
    for y in range(12):
        for x in range(w):
            if p[y][x] or (y < 8 and not out[y][x]):
                q[y][x] = c[y][x]
                if y < 8 and not p[y][x] and q[y][x] != CLEAR:
                    q[y][x] = c[y][x] - 1 if (c[y][x] - 1) not in (METAL - 1, STEEL - 1, RED - 1, GREEN - 1, GOLD - 1) else c[y][x]
    put(name, q)


bat('bat/normal')
bat('bat/laser', True)
for n in range(1, 5):
    bat('bat/wide%d' % n)
whole, _ = bat_colours(bits('bat/normal'))
for n in range(1, 6):
    p = bits('bat/burst%d' % n)
    q = blank(*size(p))
    for y in range(12):
        for x in range(32):
            if not p[y][x]:
                continue
            if y >= 8:
                q[y][x] = 0 if n < 4 else CLEAR
                if n >= 4:
                    q[y][x] = RED + 1
            elif n < 3 and (y < 3 if n == 1 else y > 3):
                q[y][x] = whole[y][x] if whole[y][x] != CLEAR else RED + 3
            else:
                q[y][x] = [GOLD + 5, GOLD + 5, ORANGE + 5, ORANGE + 4, ORANGE + 3, RED + 3, RED + 2, RED + 1][max(0, y - 5 + n)]
    put('bat/burst%d' % n, q)

# --- the ball: a hole in the original is its light ---
p, q = bits('ball/ball'), blank(16, 5)
SHADE = ['.6532', '65432', '54321', '43211', '.211.']
for y in range(5):
    for x in range(5):
        if p[y][x] or not outside(p)[y][x]:
            q[y][x] = METAL + (6 if not p[y][x] else int(SHADE[y][x].replace('.', '4')))
put('ball/ball', q)

# --- the shot ---
p, q = bits('shot/shot'), blank(24, 8)
FIRE = [METAL + 6, GOLD + 5, GOLD + 5, GOLD + 4, ORANGE + 4, ORANGE + 3, RED + 3, RED + 2]
for y in range(8):
    for x in range(24):
        if p[y][x]:
            q[y][x] = FIRE[y]
put('shot/shot', q)

# --- the capsules: their letters are holes in the original ---
RAMPS = {'slow': ORANGE, 'catch': GREEN, 'expand': BLUE, 'three': STEEL, 'door': PINK, 'laser': RED, 'life': METAL}
ROUND = [3, 5, 4, 4, 3, 3, 2, 1]
for kind, ramp in RAMPS.items():
    for f in range(4):
        name = 'capsule/%s%d' % (kind, f)
        p = bits(name)
        out, q = outside(p), blank(16, 8)
        for y in range(8):
            for x in range(16):
                if p[y][x]:
                    q[y][x] = ramp + ROUND[y] - (x in (0, 15))
                elif not out[y][x]:
                    letter = 3 <= x <= 12 and 1 <= y <= 6
                    dark = GOLD + 5 if kind != 'life' else RED + 2
                    if kind == 'slow':
                        dark = METAL + 6
                    q[y][x] = dark if letter else ramp
        put(name, q)

# --- the aliens ---
# solid, grey, hole, the edge
FACES = {'cone': (GREEN, 4, 3, 1), 'cube': (GOLD, 5, 3, 1), 'ring': (PINK, 4, 3, 1), 'orbs': (BLUE, 4, 3, 1), 'missile': (ORANGE, 4, 3, 1)}
for name in ITEMS:
    if not name.startswith('aliens/') or ITEMS[name].get('shift') != 0:
        continue
    kind = name.split('/')[1].split('_')[0]
    p = bits(name)
    w, h = size(p)
    out, q = outside(p), blank(w, h)
    if kind == 'burst':
        n = int(name.split('_')[-1])
        for y in range(h):
            for x in range(w):
                if p[y][x]:
                    near = abs(x - 7) + abs(y - 6)
                    q[y][x] = [METAL + 6, GOLD + 5, GOLD + 4, ORANGE + 4, ORANGE + 3, RED + 3][min(5, near // 2 + n // 2)]
        put(name, q)
        continue
    ramp, solid, grey, hole = FACES[kind]
    rows = [y for y in range(h) if any(p[y])]
    top, tall = rows[0], max(1, rows[-1] - rows[0])
    for y in range(h):
        line = [x for x in range(w) if not out[y][x]]
        for x in line:
            side = (x - line[0]) / max(1, line[-1] - line[0])
            if checker(p, x, y):
                v = grey
            elif p[y][x]:
                v = solid
                if any(at(out, x + dx, y + dy, True) for dx, dy in ((1, 0), (0, 1))):
                    v -= 2
                elif any(at(out, x + dx, y + dy, True) for dx, dy in ((-1, 0), (0, -1))):
                    v = 5
                elif kind in ('cone', 'missile', 'ring'):
                    v += 1 if side < 0.4 else -1 if side > 0.75 else 0
            else:
                v = hole
            if kind == 'cone' and (y - top) / tall > 0.55:
                q[y][x] = STEEL + min(5, max(0, v))     # the lower part of the cone is another thing
            elif kind == 'ring' and not p[y][x] and not checker(p, x, y):
                q[y][x] = PINK + 2
            elif kind == 'cube' and v <= hole:
                q[y][x] = RED + 1
            else:
                q[y][x] = ramp + min(5, max(0, v))
    put(name, q)

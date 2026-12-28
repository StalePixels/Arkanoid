#!/usr/bin/env python3
"""Paints what stands still: panel, letters, border, blocks, the face of the last
round, the title, the ship and the loading screen."""
import plan
from paint import AROUND, CLEAR, at, bits, blank, checker, outside, save, size

A = plan.PLAY_AT
METAL, STEEL, RED, GREEN, PINK, GOLD, BLUE, ORANGE, STONE = [A[n] for n in ('metal', 'steel', 'red', 'green', 'pink', 'gold', 'blue', 'orange',
                                                                          'stone')]


def play(name, p):
    save(name, p, plan.PLAY)


# --- letters: every letter has the same rows ---
p = bits('font/letters')
ROWS = [4, 5, 5, 4, 3, 3, 2, 2]
play('font/letters', [[STEEL + ROWS[y % 8] if v else CLEAR for v in r] for y, r in enumerate(p)])

# --- the panel ---
p = bits('panel/digits')
DIGIT = [PINK + 5, PINK + 5, PINK + 4, PINK + 4, PINK + 3, PINK + 3, PINK + 3, PINK + 2, RED + 3, RED + 3, RED + 3, RED + 3, RED + 2, RED + 2, RED + 1,
         RED + 1]
play('panel/digits', [[DIGIT[y % 16] if v else CLEAR for v in r] for y, r in enumerate(p)])
for name in ('score', 'hi', 'round'):
    p = bits('panel/' + name)
    out, q = outside(p), blank(*size(p))
    ys = [y for y, r in enumerate(p) if any(r)]
    for y, r in enumerate(p):
        t = (y - ys[0]) / (ys[-1] - ys[0])
        for x, v in enumerate(r):
            if not v:
                q[y][x] = CLEAR if out[y][x] else STEEL
            elif any(at(out, x + dx, y + dy, True) for dx, dy in AROUND):
                q[y][x] = STEEL + 2
            else:
                q[y][x] = [STEEL + 5, STEEL + 5, STEEL + 4, GREEN + 5, GREEN + 4, GREEN + 3, GREEN + 2][min(6, int(t * 7))]
    play('panel/' + name, q)

# --- the border: pipes, lit from the left and from above ---
p = bits('border/pieces')
ACROSS = [2, 3, 5, 6, 5, 4, 3, 1]
q = blank(8, 104)
for y in range(104):
    piece = 'abcdefghijklm'[y // 8]
    for x in range(8):
        if not p[y][x]:
            continue
        if piece in 'abcde':
            c = ACROSS[x]
        elif piece in 'fm':
            c = min(ACROSS[x], ACROSS[y % 8]) if (x > 3) == (y % 8 > 3) else max(ACROSS[x], ACROSS[y % 8])
        else:
            c = ACROSS[y % 8]
        if piece in 'cdeijk':
            q[y][x] = (GOLD if piece in 'dj' else ORANGE) + min(5, max(0, c - 1))
        else:
            q[y][x] = METAL + c
play('border/pieces', q)
for n in (1, 2):
    p = bits('door/exit%d' % n)
    play('door/exit%d' % n, [[(STEEL + 5 if (x + y) % 4 < 2 else BLUE + 4) if v else BLUE + 1 for x, v in enumerate(r)] for y, r in enumerate(p)])

# --- the blocks: 16 x 8, in the original as two halves, one under the other ---
p = bits('block/halves')
B = A['block']


def block(name, colour):
    q = blank(8, 16)
    for y in range(16):
        for x in range(8):
            if p[y][x]:
                q[y][x] = colour(x + (y // 8) * 8, y % 8)
    play('block/' + name, q)


def bevel(x, y, inside):
    if y == 7 or x == 15:
        return 0 if y == 7 and x == 15 else 1
    if y == 1 or x == 1:
        return 7 if (x, y) == (1, 1) else 6
    return inside


def silver(x, y):
    d = (x + y * 2) % 16
    return 6 if d in (5, 6) else 5 if d in (4, 7) else [4, 4, 3, 3, 2][y - 2] if 2 <= y <= 6 else 3


def gold(x, y):
    if (x, y) in ((3, 3), (13, 3), (3, 5), (13, 5)):
        return 7 if y == 3 else 1
    return [5, 5, 4, 3, 3][y - 2] if 2 <= y <= 6 else 3


block('plain', lambda x, y: B + bevel(x, y, [5, 4, 4, 3, 2][y - 2] if 2 <= y <= 6 else 3))
block('silver', lambda x, y: B + 56 + bevel(x, y, silver(x, y)))
block('gold', lambda x, y: B + 64 + bevel(x, y, gold(x, y)))


# --- the face ---
def stone(x, y, v, grey):
    """The stone at a place of the face, 56 x 80: light on the brow, nose, cheeks and chin"""
    side = abs(x - 27.5) / 28
    if grey:
        return STONE + (4 if side < 0.55 else 3)
    if not v:
        return STONE + (0 if y < 60 else 1)
    c = 7 if side < 0.3 else 6 if side < 0.65 else 5
    if y > 66:
        c -= 1
    if y < 4:
        c = 6
    return STONE + c


p = bits('doh/face')
out, q = outside(p), blank(*size(p))
for y in range(80):
    for x in range(56):
        if out[y][x]:
            continue
        c = stone(x, y, p[y][x], checker(p, x, y))
        if p[y][x] and any(at(out, x + dx, y + dy, True) for dx, dy in AROUND):
            c = STONE + (6 if x < 28 else 2)
        if not p[y][x] and 42 <= y <= 57 and 18 <= x <= 37 and not checker(p, x, y):
            c = RED + (0 if y < 50 else 1)
        q[y][x] = c
play('doh/face', q)
for n in range(1, 6):
    p = bits('doh/mouth%d' % n)
    q = blank(24, 20)
    for y in range(20):
        for x in range(24):
            q[y][x] = stone(x + 16, y + 42, p[y][x], False)
            if not p[y][x] and at(p, x, y - 1, 1) == 0 and at(p, x, y + 1, 1) == 0:
                q[y][x] = RED + (0 if y < 8 else 1)
    play('doh/mouth%d' % n, q)


# --- the logo: 160 x 64. A set bit is what is behind the letters ---
def logo(p):
    w, h = size(p)
    out, q = outside(p, 1), blank(w, h)
    thick = [[not p[y][x] and sum(not at(p, x + dx, y + dy, 1) for dx in (-1, 0, 1) for dy in (-1, 0, 1)) >= 7 for x in range(w)] for y in range(h)]
    for y in range(h):
        if y < 32:
            fill = RED + min(5, 1 + y // 7)
        elif y < 40:
            fill = METAL + [4, 5, 6, 6, 6, 6, 5, 4][y - 32]
        else:
            fill = STEEL + max(1, 5 - (y - 40) // 5)
        for x in range(w):
            globe = (x - 113.5) ** 2 + (y - 36) ** 2 < 10.4 ** 2
            if globe:
                q[y][x] = BLUE + (5 if not p[y][x] else 1 + (x + y < 150) + (x + y < 140))
            elif p[y][x]:
                q[y][x] = CLEAR if out[y][x] else STEEL
            elif thick[y][x] or any(at(thick, x + dx, y + dy, False) for dx, dy in AROUND):
                q[y][x] = fill
            else:
                q[y][x] = GOLD + (4 if y < 32 else 3) if y < 40 else METAL + 4
            if x > 150 and y > 56 and not p[y][x]:
                q[y][x] = METAL + 6                 # a star
    return q


def halves(name, q):
    n = len(q) // 2
    save('title/%s_top' % name, q[:n], plan.TITLE)
    save('title/%s_bottom' % name, q[n:], plan.TITLE)


# --- the ship: 152 x 88 ---
def ship(p):
    w, h = size(p)
    out, q = outside(p, 1, right=False), blank(w, h)

    def solid(x, y):
        return at(p, x, y, 1) == 0 and all(at(p, x + dx, y + dy, 1) == 0 for dx, dy in AROUND)

    core = [[solid(x, y) for x in range(w)] for y in range(h)]
    for y in range(h):
        for x in range(w):
            if out[y][x]:
                continue
            nozzle = (x < 14 and 36 < y < 64) or (84 <= x < 99 and 62 < y < 84)
            pod = (22 < x < 48 and 16 < y < 31) or (108 < x < 132 and 37 < y < 52)
            dark = core[y][x] or any(at(core, x + dx, y + dy, False) for dx, dy in AROUND)
            if checker(p, x, y):
                q[y][x] = STEEL + 3
            elif p[y][x]:
                c = 5 if y < 34 else 4
                if at(p, x, y - 1, 1) == 0 or at(p, x - 1, y, 1) == 0:
                    c += 1                          # an edge in the light
                if x > 118 and y > 30:
                    c -= 1
                q[y][x] = METAL + c
                if nozzle:
                    q[y][x] = ORANGE + 4
            elif dark:
                if pod:
                    q[y][x] = RED + (3 if (x + y) % 7 < 2 else 2)
                elif ((x - 86) / 12) ** 2 + ((y - 30) / 7) ** 2 < 1:
                    q[y][x] = RED + 1
                else:
                    gloss = (x + 3 * y) % 60
                    q[y][x] = BLUE + (3 if gloss < 5 else 2 if gloss < 12 else 1 if y < 40 else 0)
            else:
                q[y][x] = STEEL + (0 if not nozzle else 1)
            if not p[y][x] and all(at(p, x + dx, y + dy, 1) for dx in (-1, 0, 1) for dy in (-1, 0, 1) if dx or dy):
                q[y][x] = GOLD + 4                  # a light
    for y in range(h):                              # the stars around it
        for x in range(w):
            if q[y][x] == GOLD + 4 and any(at(out, x + dx, y + dy, False) for dx, dy in AROUND):
                q[y][x] = METAL + 5
    return q


LOGO, SHIP = bits('title/logo'), bits('title/ship')
logo_q, ship_q = logo(LOGO), ship(SHIP)
halves('logo', logo_q)
halves('ship', ship_q)

# --- the loading screen, with the same two pictures in it ---
p = bits('loading/screen')
out, q = outside(p, 1), blank(256, 192, 0)


def find(small, rows, columns):
    """Where some rows of a small picture are in the screen"""
    w = len(columns)
    for y in range(192 - rows[-1]):
        for x in range(256 - columns[-1]):
            if all(p[y + r][x + columns[0]:x + columns[0] + w] == small[r][columns[0]:columns[0] + w] for r in rows):
                return x, y
    raise SystemExit('the picture is not in the loading screen')


for y in range(192):                                # stars
    for x in range(256):
        if not p[y][x]:
            q[y][x] = [METAL + 6, METAL + 4, STEEL + 4, GOLD + 4][(x * 7 + y * 3) % 4]
for small, painted, rows in ((LOGO, logo_q, range(20, 40)), (SHIP, ship_q, range(30, 50))):
    x0, y0 = find(small, rows, range(40, 100))
    for y, r in enumerate(painted):
        for x, v in enumerate(r):
            if v != CLEAR and 0 <= x0 + x < 256 and 0 <= y0 + y < 192:
                q[y0 + y][x0 + x] = v
for y in range(64, 96):                             # who made it
    for x in range(80, 180):
        if not p[y][x] and (y < 94):
            q[y][x] = PINK + [5, 5, 4, 3, 3, 2, 2, 2, 2, 2][(y - 67) % 10]
for y in range(134, 144):                           # the year
    for x in range(192, 220):
        q[y][x] = GREEN + 5 - (y - 134) // 3 if not p[y][x] else 0
for y in range(134, 189):                           # the mark of the publisher
    for x in range(188, 256):
        if y < 144 and x < 222:
            continue
        lone = not p[y][x] and all(at(p, x + dx, y + dy, 1) for dx in (-1, 0, 1) for dy in (-1, 0, 1) if dx or dy)
        if out[y][x] or lone:
            continue
        fat = not p[y][x] and sum(not at(p, x + dx, y + dy, 1) for dx in (-1, 0, 1) for dy in (-1, 0, 1)) >= 6
        near = fat or (not p[y][x] and any(at(p, x + dx, y + dy, 1) == 0 and sum(not at(p, x + dx + i, y + dy + j, 1) for i in (-1, 0, 1) for j in (-1, 0, 1)) >= 6
                                           for dx, dy in AROUND))
        if near:
            q[y][x] = RED + (4 if x + y > 390 else 3)
        elif p[y][x]:
            q[y][x] = GOLD + (5 if y - 134 < (256 - x) * 0.55 + 14 else 3)
        else:
            q[y][x] = GOLD + 1
for y in range(184, 192):                           # the maker of the original
    for x in range(88):
        q[y][x] = METAL + 6 - (y - 184) // 3 if p[y][x] else BLUE
save('loading/screen', q, plan.TITLE)

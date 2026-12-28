#!/usr/bin/env python3
"""Compares the screen of the Next with what should be on it, pixel by pixel.

usage: view.py [-r] [ROUND ...]     -r the release build; some rounds with none

A player plays each round. For some pictures of it, the state of the rules says
what is there. Sprite memory and Layer 2 must then have the pictures of art/ at
those places, in the right order.
"""
import concurrent.futures
import os
import shutil
import sys

from PIL import Image

import next as N

sys.path[:0] = [os.path.join(N.ROOT, 'tools', x) for x in ('map', 'art')]
from orig import DATA, MEM  # noqa: E402
from paint import ITEMS  # noqa: E402

CLEAR = 227
NAMES = 'balls aliens grid light score best level bat_x bat_wide bat_look power shot capsule lives round door door_open doh doh_mouth clock_life'.split()
KINDS = 'slow catch expand three door laser life'.split()
BATS = ['normal', 'laser', 'burst1', 'burst2', 'burst3', 'burst4', 'burst5']
BY_ADDRESS = {int(i['address'], 16): n for n, i in ITEMS.items() if n.startswith('aliens/') and i['kind'] == 'bitmap'}
GROUND = open(os.path.join(N.ROOT, 'data', 'ground.bin'), 'rb').read()
pictures = {}


def picture(name):
    if name not in pictures:
        im = Image.open(os.path.join(N.ROOT, 'art', name + '.png'))
        pictures[name] = (im.width, im.height, list(im.getdata()))
    return pictures[name]


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def put(screen, name, x, y, first=0, rows=None, columns=None, clear=None, add=0):
    w, h, p = picture(name)
    for r in range(rows or h):
        for c in range(columns or w):
            v = p[(first + r) * w + c]
            v = clear if v == CLEAR else v + add
            if v is not None and 0 <= y + r < 192 and 0 <= x + c < 256:
                screen[(y + r) * 256 + x + c] = v


def sprites_expected(s):
    out = [CLEAR] * 49152
    things = []
    for n in range(3):
        b = s['balls'][n * 6:]
        if b[5]:
            things.append(('ball/ball', b[1], b[3]))
    if s['bat_wide'][0]:
        w = s['bat_wide'][0]
        things.append(('bat/wide%d' % w, s['bat_x'][0] + 2 * w - 8, 176))
    else:
        things.append(('bat/' + BATS[s['bat_look'][0]], s['bat_x'][0], 176))
    if s['shot'][0]:
        things.append(('shot/shot', s['shot'][1], s['shot'][2]))
    if s['capsule'][0]:
        _, x, y, kind = s['capsule'][:4]
        things.append(('capsule/%s%d' % (KINDS[kind], y >> 2 & 3), x, y))
    for n in range(3):
        a = s['aliens'][n * 12:]
        if a[4]:                                # 3 is an alien that bursts
            table = 0xEA9C if a[4] == 3 else (s['level'][4] | s['level'][5] << 8) + 0x300
            things.append((BY_ADDRESS[word(table + a[5] * 2)], a[0], a[2] - 256 if a[3] else a[2]))
    for name, x, y in reversed(things):
        put(out, name, x, y)
    return out, len(things)


def sprites_shown(attributes, patterns):
    out, size, count = [CLEAR] * 49152, len(attributes) // 128, 0
    for n in range(127, -1, -1):
        a = attributes[n * size:n * size + size]
        if not a[3] & 128:
            continue
        count += 1
        x, y, p = a[0] | (a[2] & 1) << 8, a[1], (a[3] & 63) * 256
        for r in range(16):
            for c in range(16):
                v = patterns[p + r * 16 + c]
                if v != CLEAR and 0 <= y - 32 + r < 192 and 0 <= x - 32 + c < 256:
                    out[(y - 32 + r) * 256 + x - 32 + c] = v
    return out, count


def ground_expected(s):
    """Layer 2, and the pixels that this test leaves out: a light that runs"""
    out, skip = [0] * 49152, set()
    doh = s['doh'][0]
    pattern = 4 if doh else (s['round'][0] - 1) & 3

    def block(cx, cy):
        """The number of a block, -1 for ground, None for the border"""
        if not 1 <= cx <= 22 or cy < 1:
            return None
        n = (cy - 3) * 11 + (cx - 1) // 2
        return n if 3 <= cy < 18 and s['grid'][n] else -1

    for cy in range(1, 24):
        for cx in range(1, 23):
            n = block(cx, cy)
            dark = not doh and (n >= 0 or block(cx - 1, cy - 1) != -1)
            for i in range(64):
                x, y = cx * 8 + i % 8, cy * 8 + i // 8
                out[y * 256 + x] = 208 + (8 if dark else 0) + GROUND[pattern * 1024 + (y & 31) * 32 + (x & 31)]
            if n >= 0:
                k = s['grid'][n]
                put(out, 'block/' + ('plain' if k < 8 else 'silver' if k == 8 else 'gold'), cx * 8, cy * 8, 0 if cx & 1 else 8, 8,
                    add=(k - 1) * 8 if k < 8 else 0)
                if s['light'][n]:
                    skip.update(cy * 2048 + cx * 8 + r * 256 + c for r in range(8) for c in range(8))
    top, side = MEM[0xEA5C:0xEA74], MEM[0xEA74:0xEA8B]
    for n in range(24):
        put(out, 'border/pieces', n * 8, 0, (top[n] - 97) * 8, 8, clear=0)
    for n in range(23):
        for x in (0, 184):
            put(out, 'border/pieces', x, n * 8 + 8, (side[n] - 97) * 8, 8, clear=0)
    if s['door_open'][0]:
        for y in range(8):
            for x in range(24):
                out[y * 256 + s['door'][0] * 8 + x] = 0
    if s['power'][0] == 4:
        put(out, 'door/exit%d' % (2 if s['clock_life'][0] & 2 else 1), 184, 176)
    if doh:
        put(out, 'doh/face', 64, 40)
        skip.update(y * 256 + x for y in range(82, 102) for x in range(80, 104))    # the mouth moves
    for name, y in (('score', 1), ('hi', 49), ('round', 129)):
        put(out, 'panel/' + name, 200, y)
    for digits, y in ((s['score'], 32), (s['best'], 80)):
        for n in range(6):
            put(out, 'panel/digits', 200 + n * 8, y, digits[n] * 16, 16, clear=0)
    r = s['round'][0]
    if r >= 10:
        put(out, 'panel/digits', 208, 160, r // 10 * 16, 16, clear=0)
    put(out, 'panel/digits', 216, 160, r % 10 * 16, 16, clear=0)
    for n in range(4):
        if n + 1 < s['lives'][0]:
            put(out, 'bat/normal', (200, 224)[n & 1], (104, 120)[n >> 1], 0, 8, 24, clear=0)
    return out, skip


def run(n):
    folder = os.path.join(N.WORK, 'view%d' % n)
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    seconds = 48 if n == 33 else 60
    N.play('view%d' % n, seconds, [(12, 'a')], probe='look.lua', look=folder, every=22 if n == 33 else 80, round=n, player=n + 40,
           probe_path=os.path.join(N.HERE, 'probe.lua'))
    bad, most, total, seen = [], 0, 0, set()
    for name in sorted(x for x in os.listdir(folder) if x.endswith('.txt')):
        state, sprites = open(os.path.join(folder, name)).read().splitlines()
        s = dict(zip(NAMES, [bytes.fromhex(x) for x in state.split()]))
        attributes, patterns = [bytes.fromhex(x) for x in sprites.split()]
        total += 1
        got, count = sprites_shown(attributes, patterns)
        most = max(most, count)
        want, things = sprites_expected(s)
        d = [i for i in range(49152) if got[i] != want[i]]
        if d:
            bad.append('%s: %d pixels of the sprites differ, the first at %d, %d' % (name, len(d), d[0] % 256, d[0] // 256))
        raw = open(os.path.join(folder, name[:-4] + '.bin'), 'rb').read()
        want, skip = ground_expected(s)
        d = min(([i for i in range(49152) if raw[bank + i] != want[i] and i not in skip] for bank in (0, 49152)), key=len)
        if d:
            bad.append('%s: %d pixels of Layer 2 differ, the first at %d, %d' % (name, len(d), d[0] % 256, d[0] // 256))
        seen.add(s['round'][0])
    return not bad and total >= 8, 'round %s: %d pictures, at most %d sprites. %s' % (sorted(seen), total, most, '; '.join(bad[:5]))


if __name__ == '__main__':
    rounds = [int(a) for a in sys.argv[1:] if not a.startswith('-')] or [1, 2, 3, 4, 7, 10, 21, 33]
    with concurrent.futures.ProcessPoolExecutor(4) as pool:
        results = list(pool.map(run, rounds))
    for ok, text in results:
        print(('ok    ' if ok else 'FAIL  ') + text)
    sys.exit(not all(ok for ok, _ in results))

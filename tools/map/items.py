#!/usr/bin/env python3
"""Writes map.json: every part of the original, from the tables that lead to it.

Code is an item for each run that dis.py reaches. What is left over gets a name
here, or check.py lists it.
"""
import json
import os

import dis
from orig import DATA, MEM, SRC

HERE = os.path.dirname(os.path.abspath(__file__))
MOVED = 0x300       # the start moves 0x61F0 to 0x7AFF down by this
items = []


def word(a):
    return MEM[a] | MEM[a + 1] << 8


def add(id_, kind, address, length, moved=False, **more):
    """`moved`: the address is that after the move."""
    at = address + MOVED if moved else address
    pieces = []
    for a in range(at, at + length):
        if pieces and sum(pieces[-1]) == SRC[a]:
            pieces[-1][1] += 1
        else:
            pieces.append([SRC[a], 1])
    items.append(dict({'id': id_, 'kind': kind, 'pieces': [{'file': 1, 'offset': o, 'length': n} for o, n in pieces],
                       'address': '0x%04X' % address}, **more))


def picture(id_, address, width, height, used_by, **more):
    add(id_, 'bitmap', address, width * height, width_bytes=width, height=height, used_by=used_by, **more)


def tape():
    at, names = 0, ['basic_header', 'basic', 'loader_header', 'loader', 'mark', 'screen', 'game1', 'patch1', 'patch2', 'game2', 'patch3',
                    'game3', 'game4']
    for name in names:
        n = DATA[at] | DATA[at + 1] << 8
        plain = name in ('screen', 'game1', 'game2', 'game3', 'game4')
        parts = [('_start', at, 3), ('_end', at + 1 + n, 1)] if plain else [('', at, n + 2)]
        for tail, offset, length in parts:
            items.append({'id': 'tape/' + name + tail, 'kind': 'tape', 'pieces': [{'file': 1, 'offset': offset, 'length': length}]})
        at += n + 2
    # The first 25 bytes of game3, before the levels, and what later blocks cover
    items.append({'id': 'unused/before_levels', 'kind': 'bytes', 'pieces': [{'file': 1, 'offset': 37115, 'length': 25}]})
    items.append({'id': 'unused/covered1', 'kind': 'bytes', 'pieces': [{'file': 1, 'offset': 8983, 'length': 8}]})
    items.append({'id': 'unused/covered2', 'kind': 'bytes', 'pieces': [{'file': 1, 'offset': 8983 + 0xA7E4 - 0x88B8, 'length': 20}]})


tape()
add('loading/screen', 'screen', 0x4000, 6912, used_by='the loader')

# --- rounds ---
for r in range(1, 33):
    add('round/r%02d' % r, 'round', 0x5E35 + 187 * r, 187, True, used_by='0x96CC')
add('round/r33', 'bytes', 0x5E35 + 187 * 33, 6, True, used_by='0x96CC')

# --- things that move ---
BAT = ['normal', 'laser', 'burst1', 'burst2', 'burst3', 'burst4', 'burst5']
for f, name in enumerate(BAT):
    for s in range(8):
        a = 0xA000 + f * 512 + s * 64
        picture('bat/%s_%d' % (name, s) if s else 'bat/' + name, a, 4, 12, '0x9C32', shift=s)
        if (f, s) in ((0, 0), (0, 2)):
            picture('door/exit%d' % (s // 2 + 1), a + 48, 1, 16, '0x8CBF')
        else:
            add('unused/bat_%d_%d' % (f, s), 'bytes', a + 48, 16)
picture('shot/shot', 0xB000, 3, 8, '0x8D28', turned=True, shift=0)
for s in range(1, 4):
    picture('shot/shot_%d' % s, 0xB000 + 24 * s, 3, 8, '0x8D28', turned=True, shift=2 * s)
KINDS = ['slow', 'catch', 'expand', 'three', 'door', 'laser', 'life']
for k, name in enumerate(KINDS):
    for f in range(4):
        picture('capsule/%s%d' % (name, f), 0xB080 + 64 * k + 16 * f, 2, 8, '0x8C52', turned=True)
for w in range(1, 5):
    for s in range(8):
        picture('bat/wide%d' % w + ('_%d' % s if s else ''), 0xAFD0 + 0x240 * w + 0x48 * (s + 1), 6, 12, '0x9B9A', shift=s)
for s in range(8):
    picture('ball/ball' + ('_%d' % s if s else ''), 0xEB54 + 10 * s, 2, 5, '0x93BA', shift=s)
picture('panel/digits', 0xBC00, 1, 160, '0x9AC5, 16 rows for each')
picture('panel/score', 0xBCA0, 6, 24, '0x9657')
picture('panel/hi', 0xBD30, 6, 24, '0x9669')
picture('panel/round', 0xBDC0, 6, 24, '0x9674')
add('panel/colours', 'attributes', 0xBE50, 192, width=8, used_by='0x9634')

seen = {}
ALIENS = [('cone', 0x7656, 16, 15), ('cube', 0x7746, 26, 11), ('ring', 0x7696, 12, 12), ('orbs', 0x76C6, 32, 16), ('missile', 0x77AE, 18, 16),
          ('burst', 0xEA9C, 14, 11)]
for name, table, step, rows in ALIENS:
    moved = table < 0x7800
    add('aliens/%s_table' % name, 'table', table, step * 4, moved, entry='word', used_by='0x8808')
    for s in range(4):
        for f in range(step // 2):
            p = word(table + (MOVED if moved else 0) + s * step + f * 2)
            if p not in seen:
                seen[p] = 1
                n = sum(1 for i in items if i['id'].startswith('aliens/%s_%d_' % (name, s)))
                picture('aliens/%s_%d_%d' % (name, s, n), p, 3 if s == 3 else 2, rows, 'aliens/%s_table' % name, shift=2 * s)

# --- the last round ---
for n in range(5):
    picture('doh/mouth%d' % (n + 1), 0xD866 + 72 * (n + 1), 3, 20, '0x9927')
picture('doh/face', 0xDA10, 7, 80, '0x97FF')

# --- title and story ---
picture('title/logo', 0xDC40, 20, 64, '0x808E')
picture('title/ship', 0xE140, 19, 88, '0x82B9')
add('text/story', 'text', 0xE7C8, 0xE87B - 0xE7C8, used_by='0x8280')
add('text/ending', 'text', 0xE87B, 0xE953 - 0xE87B, used_by='0x9D5F')
add('title/logo_colours', 'attributes', 0xE953, 8, width=1, used_by='0x80A3')
add('text/head', 'text', 0xE95C - 1, 27, used_by='0x80C8')
add('text/scores', 'text', 0xE976, 7 * 26, used_by='0x80D3')
add('text/round', 'text', 0x9F04, 7, used_by='0x9A78')

# --- letters ---
picture('font/letters', 0x7C00, 1, 312, '0x9CED: 0 to 9, comma, stop, quote, A to Z')
picture('block/halves', 0x7D38, 1, 16, '0x9B0F')
picture('border/pieces', 0x7D48, 1, 104, '0x9A07')
add('unused/glyphs', 'bytes', 0x7DB0, 0x8000 - 0x7DB0)
add('unused/blocks', 'bytes', 0x7B00, 256)
add('unused/after_tables', 'bytes', 0x77F6, 10, True)

# --- tables ---
add('table/angles', 'table', 0xEA2C, 48, entry='word', used_by='0x8F76: y and x of the 12 angles')
add('border/top', 'text', 0xEA5C, 24, used_by='0x9A07')
add('border/sides', 'text', 0xEA74, 24, used_by='0x9A33')
add('table/directions', 'table', 0xEA8C, 16, entry='signed byte', used_by='0x85DC')
add('block/light', 'table', 0xEAD4, 128, entry='7 words of 16', used_by='0x9367')
add('variables/play', 'bytes', 0x94B8, 0x9570 - 0x94B8)
add('text/cheat', 'text', 0x9570, 21, used_by='0x823A, 0x826A')
add('text/over', 'text', 0x9585, 11, used_by='0x83C7')
add('variables/sound', 'bytes', 0x9590, 7)
SOUNDS = [('hard', 0x9597), ('break', 0x959C), ('shot', 0x95A1), ('grow', 0x95AC), ('life', 0x95C1), ('alien', 0x95DF), ('bat', 0x95EC)]
for (name, a), (_, b) in zip(SOUNDS, SOUNDS[1:] + [('', 0x95F2)]):
    add('sound/' + name, 'periods', a, b - a, used_by='0x848F')
add('variables/aliens', 'bytes', 0x95F2, 9)
add('sound/lost', 'periods', 0x95FB, 9, used_by='0x848F')
add('sound/leave', 'periods', 0x9604, 11, used_by='0x848F')
add('table/widths', 'table', 0x960F, 26, entry='byte', used_by='0x8AB2')
add('variables/doh', 'bytes', 0x9F02, 2)
add('table/points', 'table', 0x9F0B, 8, entry='byte', used_by='0x9203')
add('sound/doh', 'periods', 0x9F13, 27, used_by='0x848F')
add('sound/dissolve', 'periods', 0x9F2E, 7, used_by='0x848F')
add('doh/dissolve', 'table', 0x9F35, 64, entry='8 masks of 8 rows', used_by='0x9D6C')
add('variables/doh2', 'bytes', 0x9F75, 5)
add('variables/mouth', 'bytes', 0x9EDE, 1)
add('panel/lives', 'table', 0x9CCC, 10, entry='word', used_by='0x9C9A')
add('unused/monitor', 'bytes', 0x9DD4, 0x9EDE - 0x9DD4)
add('unused/monitor_text', 'bytes', 0x9EDF, 0x9F02 - 0x9EDF)
add('unused/spare9f7a', 'bytes', 0x9F7A, 0xA000 - 0x9F7A)
add('unused/spareae', 'bytes', 0xAE00, 0x200)
add('panel/no_life', 'bytes', 0xEF80, 32, used_by='0x83AE')
add('font/space', 'bytes', 0xEFF8, 8, used_by='0x9CF5')

# --- the four tunes ---
for name, a in (('start', 0xF000), ('story', 0xF129), ('over', 0xF296), ('title', 0xF3C1)):
    first = {'start': 0xF109, 'story': 0xF232, 'over': 0xF39F, 'title': 0xF4CA}[name]
    second = {'start': 0xF118, 'story': 0xF264, 'over': 0xF3B0, 'title': 0xF54C}[name]
    table = {'start': 0xF0D4, 'story': 0xF1FD, 'over': 0xF36A, 'title': 0xF495}[name]
    end = {'start': 0xF127, 'story': 0xF296, 'over': 0xF3C1, 'title': 0xF5CE}[name]
    add('tune/%s_player' % name, 'code', a, table - a)
    add('tune/%s_periods' % name, 'table', table, first + 1 - table, entry='byte')
    add('tune/%s_a' % name, 'notes', first + 1, second + 1 - first - 1, used_by='tune/%s_player' % name)
    add('tune/%s_b' % name, 'notes', second + 1, end - second - 1, used_by='tune/%s_player' % name)

# --- code: what is reached, less what has an item ---
have = set()
for i in items:
    for p in i['pieces']:
        have.update(range(p['offset'], p['offset'] + p['length']))
code, _, _ = dis.trace(dis.entries())
reached = sorted({a for pc, (n, _) in code.items() for a in range(pc, pc + n) if a < 0xF000 and SRC[a] not in have})
runs = []
for a in reached:
    if runs and sum(runs[-1]) == a:
        runs[-1][1] += 1
    else:
        runs.append([a, 1])
for a, n in runs:
    add('code/c%04x' % a, 'code', a, n)

# --- runs of zeros that nothing uses ---
have = set()
for i in items:
    for p in i['pieces']:
        have.update(range(p['offset'], p['offset'] + p['length']))
n, a = 0, 0x7800
while a < 0xF916:
    b = a
    while b < 0xF916 and SRC[b] >= 0 and SRC[b] not in have:
        b += 1
    if b - a >= 1 and not any(MEM[a:b]):
        add('unused/zero%04x' % a, 'bytes', a, b - a)
    a = b + 1

with open(os.path.join(HERE, 'map.json'), 'w') as f:
    f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in items) + '\n]\n')
print(len(items), 'items')

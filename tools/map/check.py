#!/usr/bin/env python3
"""Decodes every item of map.json to build/map/, and checks the map.

Stops when an item is outside the file, when two items share bytes that are not
the same picture, when a table leads to no item, or when a text or a tune does
not end where its item ends. Then lists what is in no item.
"""
import json
import os
import sys

from PIL import Image

from orig import DATA, MEM, OUT, SRC

ITEMS = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'map.json')))
BY_ADDRESS = {i['address']: i for i in ITEMS if i['kind'] == 'bitmap'}
owner = [None] * len(DATA)


def stop(text):
    sys.exit('map: ' + text)


def data(i):
    return b''.join(DATA[p['offset']:p['offset'] + p['length']] for p in i['pieces'])


def letters(b):
    return ''.join(chr(c) if 32 <= c < 127 else chr(c + 48) if c < 10 else '|' for c in b)


def draw(i, b):
    w, h = i['width_bytes'], i['height']
    m = Image.new('L', (w * 8, h))
    for y in range(h):
        row = b[y * w:y * w + w]
        if i.get('turned') and y & 1:
            row = row[::-1]
        for x in range(w * 8):
            m.putpixel((x, y), 255 if row[x >> 3] >> (7 - (x & 7)) & 1 else 0)
    return m


def screen(b):
    m = Image.new('L', (256, 192))
    for y in range(192):
        a = (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2
        for x in range(256):
            m.putpixel((x, y), 255 if b[a + (x >> 3)] >> (7 - (x & 7)) & 1 else 0)
    return m


ids = set()
texts = open(os.path.join(OUT, 'texts.txt'), 'w')
for i in ITEMS:
    if i['id'] in ids:
        stop('two items are ' + i['id'])
    ids.add(i['id'])
    for p in i['pieces']:
        if p['offset'] < 0 or p['offset'] + p['length'] > len(DATA):
            stop(i['id'] + ' is outside the file')
        for o in range(p['offset'], p['offset'] + p['length']):
            if owner[o] and not i['id'].startswith(owner[o].split('/')[0]):
                stop('%s and %s share offset %d' % (i['id'], owner[o], o))
            owner[o] = i['id']
    b, kind = data(i), i['kind']
    group, name = i['id'].split('/')
    os.makedirs(os.path.join(OUT, group), exist_ok=True)
    if kind == 'bitmap':
        draw(i, b).save(os.path.join(OUT, group, name + '.png'))
    elif kind == 'screen':
        screen(b).save(os.path.join(OUT, group, name + '.png'))
    elif kind == 'round':
        rows = [b[7 + 12 * r:7 + 12 * r + 11] for r in range(15)]
        if any(v & 15 in (1, 2, 3, 4, 5, 8) or v >> 4 > 7 for r in rows for v in r):
            stop(i['id'] + ' has a block of an unknown kind')
        texts.write(i['id'] + ' ' + b[:7].hex() + '\n' + '\n'.join(' '.join('%02x' % v if v else '..' for v in r) for r in rows) + '\n')
    elif kind == 'table' and name.endswith('_table'):
        for n in range(0, len(b), 2):
            if '0x%04X' % (b[n] | b[n + 1] << 8) not in BY_ADDRESS:
                stop('%s leads to no picture at entry %d' % (i['id'], n // 2))
    elif kind == 'text':
        texts.write(i['id'] + ' ' + letters(b) + '\n')
        if name in ('story', 'ending') and b[-1] != 0xFE:
            stop(i['id'] + ' does not end')
        if name in ('head', 'round', 'over') and b[-1] != 0xFF:
            stop(i['id'] + ' does not end')
    elif kind == 'periods':
        if b[-1] or 0 in b[1:].rstrip(b'\0'):
            stop(i['id'] + ' does not end')
        texts.write('%s %s\n' % (i['id'], list(b[1:].rstrip(b'\0'))))
    elif kind == 'notes':
        if 0x40 not in b:
            stop(i['id'] + ' does not end')
        texts.write('%s %s\n' % (i['id'], list(b[:b.index(0x40)])))
texts.close()

left = []
for o in range(len(DATA)):
    if owner[o] is None:
        if left and sum(left[-1]) == o:
            left[-1][1] += 1
        else:
            left.append([o, 1])
print(len(ITEMS), 'items,', sum(o is not None for o in owner), 'of', len(DATA), 'bytes')
for o, n in left:
    a = SRC.index(o) if o in SRC else None
    print('in no item: offset %d, %d bytes%s: %s' % (o, n, ', address 0x%04X' % a if a else '', DATA[o:o + min(n, 12)].hex(' ')))

#!/usr/bin/env python3
"""Writes gfx/pictures.json from map.json: the pictures that the program draws.

A sprite of the Next goes to any pixel, so only the first of the copies that the
original moved by some pixels is here. A picture of more than 8192 pixels is in
two halves."""
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
MAP = {i['id']: i for i in json.load(open(os.path.join(HERE, 'map.json')))}
FIRST = 0x6000
PIECES = [(37115 - (0x61D7 - FIRST), 0x84FF - FIRST), (46119, 961), (8983 + 8, 0xA7E4 - 0x88C0), (17001, 20080)]

pictures, groups = [], []


def offset(a):
    a -= FIRST
    for o, n in PIECES:
        if a < n:
            return o + a
        a -= n
    raise SystemExit('address outside the region')


def add(id_, source=None, first=0, rows=None, sets='play'):
    i = MAP[source or id_]
    a, w, h = int(i['address'], 16), i['width_bytes'], rows or i['height']
    a += first * w
    # The map and the region must agree on where the bytes are.
    want = i['pieces'][0]['offset'] + first * w
    if offset(a) != want or offset(a + w * h - 1) != want + w * h - 1:
        raise SystemExit('%s: the map and the region disagree' % id_)
    pictures.append({'id': id_, 'region': 'game', 'address': '0x%04X' % a, 'kind': 'bitmap', 'width_bytes': w, 'height': h, 'sets': [sets]})
    g = id_.split('/')[0]
    if g not in groups:
        groups.append(g)


for i in MAP.values():
    if i['kind'] != 'bitmap':
        continue
    group = i['id'].split('/')[0]
    if group in ('bat', 'ball', 'shot', 'capsule', 'aliens'):
        if not i.get('shift') and not i['id'].startswith('bat/burst0'):
            add(i['id'], sets='sprites')
    elif group in ('panel', 'doh', 'font', 'border', 'door'):
        add(i['id'])
add('block/plain', 'block/halves')
add('block/silver', 'block/halves')
add('block/gold', 'block/halves')
for name, rows in (('logo', 32), ('ship', 44)):
    add('title/%s_top' % name, 'title/' + name, 0, rows, 'title')
    add('title/%s_bottom' % name, 'title/' + name, rows, rows, 'title')

table = {
    'regions': [{'name': 'game', 'page': 48, 'first': '0x%04X' % FIRST,
                 'pieces': [{'file': 1, 'offset': o, 'length': n} for o, n in PIECES]}],
    'groups': [{'name': 'game', 'region': 'game', 'page': 53, 'pages': 9, 'pictures': groups}],
    'sets': [{'name': 'play', 'first': 0, 'count': 256}, {'name': 'sprites', 'first': 0, 'count': 256},
             {'name': 'title', 'first': 0, 'count': 256}],
    'pictures': pictures,
    'data': [],
}
with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
    f.write('{\n')
    parts = []
    for key in ('regions', 'groups', 'sets', 'pictures', 'data'):
        parts.append(' "%s": [\n%s\n ]' % (key, ',\n'.join('  ' + json.dumps(x) for x in table[key])) if table[key] else ' "%s": []' % key)
    f.write(',\n'.join(parts) + '\n}\n')
print(len(pictures), 'pictures')

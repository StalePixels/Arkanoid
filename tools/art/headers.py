#!/usr/bin/env python3
"""Writes src/game/colours.h: where the ramps are, and the colours of the ground."""
import os

import plan

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
out = ['/* Written by tools/art/headers.py from tools/art/plan.py. */', '#ifndef COLOURS_H', '#define COLOURS_H', '']
for name, at in (('', plan.PLAY_AT),):
    for k, v in at.items():
        out.append('#define RAMP_%s%s %d' % (name, k.upper().ljust(10), v))
out += ['', '/* The ground, 2 bytes for each colour: 8 in the light, 8 in shadow. */', '#define GROUND_BLUE  0', '#define GROUND_RED   1',
        '#define GROUND_DARK  2', '#ifdef GROUND_COLOURS', 'static const uint8_t ground_room[3 * 32] = {']
for name in ('blue', 'red', 'dark'):
    c = plan.GROUNDS[name]
    c = c + [plan.shadow(x) for x in c]
    b = [v for x in c for v in plan.nxp(x)]
    out += ['    ' + ' '.join('0x%02X,' % v for v in b[n:n + 16]) for n in (0, 16)]
out += ['};', '/* The stone of the last round, from its own colours to nearly white. */', 'static const uint8_t stone_room[6 * 16] = {']
for step in range(6):
    b = [v for x in plan.STONE for v in plan.nxp(tuple(min(7, c + (7 - c) * step // 6 + (step > 2)) for c in x))]
    out.append('    ' + ' '.join('0x%02X,' % v for v in b))
out += ['};', '#endif', '', '#endif', '']
open(os.path.join(ROOT, 'src/game/colours.h'), 'w').write('\n'.join(out))

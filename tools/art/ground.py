#!/usr/bin/env python3
"""Draws the five patterns of the ground: data/ground.bin, 32 x 32 pixels each,
one byte for a pixel, 0 to 7 in the ramp of the ground. They are not in the
original, which has a plain colour there.

The patterns go with the kinds of aliens, and the last is for the last round.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
N = 32


def relief(depth, base=3):
    """Shades a height map that joins with itself: lit from the top left."""
    out = []
    for y in range(N):
        for x in range(N):
            here = depth(x, y)
            d = (here - depth((x - 1) % N, y)) + (here - depth(x, (y - 1) % N))
            out.append(max(0, min(7, base + here + (d > 0) - (d < 0))))
    return out


def hexagons(x, y):
    """Cells of 16 x 16 with cut corners, every second row moved by half"""
    row = y // 16
    u, v = (x + 8 * (row & 1)) % 16, y % 16
    if v == 0 or u == 0 or u + v < 5 or (15 - u) + v < 4:
        return -2
    return 1 if 4 <= u <= 12 and 5 <= v <= 12 else 0


def plates(x, y):
    """Large plates with rivets"""
    u, v = x % 32, y % 32
    if u in (0,) or v in (0,):
        return -2
    if (u in (4, 5, 27, 28)) and (v in (4, 5, 27, 28)):
        return 2
    if 9 <= u <= 23 and 9 <= v <= 23:
        return -1 if u in (9, 23) or v in (9, 23) else 1
    return 0


def diamonds(x, y):
    u, v = (x + y) % 16, (x - y) % 16
    if u == 0 or v == 0:
        return -2
    return 1 if 4 <= u <= 12 and 4 <= v <= 12 else 0


TRACKS = ['................................', '.oo.............................', '.oo-----------.........oo.......', '...............-.......oo-------',
          '................-........-......', '.................--------.-.....', '...........................-....', '......oo-----...............----',
          '......oo.....-..................', '..............-.....oo..........', '---............-----oo......----', '...-......................-.....',
          '....-....................-......', '.....--------........----.......', '.............-......-...........', '..oo..........------............',
          '..oo------......................', '..........-..........oo.........', '...........----------oo----.....', '...........................-....',
          '-----.......................----', '.....-........oo................', '......--------oo-----...........', '.....................-..........',
          '......................----oo----', '..........................oo....', '---oo........................---', '...oo-------............-----...',
          '............-..........-........', '.............----------.........', '.........................oo.....', '.........................oo.....']


def circuit(x, y):
    c = TRACKS[y][x]
    return {'.': 0, '-': -2, 'o': 2}[c]


def stones(x, y):
    """Blocks of a wall, every second row moved by half"""
    row = y // 8
    u, v = (x + 8 * (row & 1)) % 16, y % 8
    if u == 0 or v == 0:
        return -2
    return [0, 1, 0, -1][(row * 3 + (x + 8 * (row & 1)) % 32 // 16) % 4]


if __name__ == '__main__':
    data = b''.join(bytes(relief(f)) for f in (hexagons, circuit, plates, diamonds, stones))
    os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
    open(os.path.join(ROOT, 'data', 'ground.bin'), 'wb').write(data)

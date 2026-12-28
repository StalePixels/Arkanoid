"""The colours of the program: its palettes, and the ramps in them.

A colour is (red, green, blue), 0 to 7. A ramp goes from dark to light. PLAY is
the palette of Layer 2 in a round, TITLE that of the title and the story, SPRITES
that of the sprites. Index 227 is transparent in all of them.
"""
CLEAR = 227

METAL = [(1, 1, 1), (2, 2, 2), (3, 3, 4), (4, 4, 5), (5, 5, 6), (6, 6, 7), (7, 7, 7)]
STEEL = [(0, 0, 1), (0, 1, 2), (0, 2, 3), (1, 3, 5), (2, 5, 6), (5, 7, 7)]
RED = [(1, 0, 0), (3, 0, 0), (5, 0, 0), (7, 1, 0), (7, 3, 1), (7, 5, 3)]
GREEN = [(0, 1, 0), (0, 2, 0), (0, 4, 1), (1, 5, 1), (3, 7, 2), (6, 7, 4)]
PINK = [(1, 0, 1), (3, 0, 2), (4, 0, 4), (6, 1, 5), (7, 3, 6), (7, 6, 7)]
GOLD = [(2, 1, 0), (3, 2, 0), (5, 3, 0), (6, 4, 0), (7, 6, 1), (7, 7, 4)]
BLUE = [(0, 0, 2), (0, 0, 4), (0, 1, 6), (1, 3, 7), (3, 5, 7), (6, 7, 7)]
ORANGE = [(2, 0, 0), (4, 1, 0), (6, 2, 0), (7, 3, 0), (7, 5, 1), (7, 6, 3)]
STONE = [(1, 0, 1), (2, 1, 2), (3, 2, 2), (4, 2, 3), (5, 3, 3), (6, 4, 3), (7, 5, 4), (7, 7, 5)]

# The blocks, 8 colours each: edge, side, low, body, body, top, light, spark
BLOCKS = [
    ('blue', [(0, 0, 1), (0, 0, 3), (0, 0, 4), (0, 1, 6), (0, 2, 7), (1, 3, 7), (3, 5, 7), (6, 7, 7)]),
    ('red', [(1, 0, 0), (2, 0, 0), (4, 0, 0), (6, 0, 0), (7, 1, 0), (7, 2, 1), (7, 4, 3), (7, 6, 6)]),
    ('magenta', [(1, 0, 1), (2, 0, 2), (4, 0, 3), (5, 0, 5), (6, 1, 6), (7, 2, 6), (7, 4, 7), (7, 6, 7)]),
    ('green', [(0, 1, 0), (0, 2, 0), (0, 3, 0), (0, 5, 0), (1, 6, 1), (2, 7, 2), (5, 7, 4), (7, 7, 6)]),
    ('cyan', [(0, 1, 1), (0, 2, 2), (0, 3, 4), (0, 5, 5), (1, 6, 6), (3, 7, 7), (5, 7, 7), (7, 7, 7)]),
    ('yellow', [(1, 1, 0), (3, 2, 0), (4, 3, 0), (6, 5, 0), (7, 6, 0), (7, 7, 1), (7, 7, 4), (7, 7, 6)]),
    ('white', [(1, 1, 1), (3, 3, 3), (4, 4, 4), (5, 5, 5), (6, 6, 6), (7, 7, 6), (7, 7, 7), (7, 7, 7)]),
    ('silver', [(1, 1, 1), (2, 2, 3), (3, 3, 4), (4, 4, 5), (4, 5, 6), (5, 6, 6), (6, 7, 7), (7, 7, 7)]),
    ('gold', [(1, 0, 0), (2, 1, 0), (4, 2, 0), (5, 3, 0), (6, 4, 0), (7, 5, 0), (7, 6, 2), (7, 7, 5)]),
]

# The ground: 8 colours in the light, then 8 in shadow
GROUNDS = {
    'blue': [(0, 0, 2), (0, 0, 3), (0, 1, 3), (0, 1, 4), (0, 1, 5), (0, 2, 5), (1, 2, 6), (1, 3, 6)],
    'red': [(2, 0, 0), (3, 0, 0), (3, 0, 1), (4, 0, 1), (4, 1, 1), (5, 1, 1), (5, 1, 2), (6, 2, 2)],
    'dark': [(0, 0, 0), (0, 0, 1), (1, 0, 1), (1, 0, 2), (1, 1, 2), (2, 1, 2), (2, 1, 3), (3, 2, 3)],
}
GROUND = 208


def shadow(c):
    return tuple(v // 2 for v in c)


def palette(ramps, first=1, blocks=False):
    """(256 colours, first index of each ramp)"""
    colours, at, n = [(0, 0, 0)] * 256, {}, first
    for name, ramp in ramps:
        at[name] = n
        colours[n:n + len(ramp)] = ramp
        n += len(ramp)
    if blocks:
        assert n <= 128
        at['block'] = 128
        for k, (name, ramp) in enumerate(BLOCKS):
            colours[128 + k * 8:136 + k * 8] = ramp
        at['ground'] = GROUND
        colours[GROUND:GROUND + 8] = GROUNDS['blue']
        colours[GROUND + 8:GROUND + 16] = [shadow(c) for c in GROUNDS['blue']]
    assert n <= CLEAR
    colours[CLEAR] = (7, 0, 7)
    return colours, at


COMMON = [('metal', METAL), ('steel', STEEL), ('red', RED), ('green', GREEN), ('pink', PINK), ('gold', GOLD), ('blue', BLUE),
          ('orange', ORANGE)]
PLAY, PLAY_AT = palette(COMMON + [('stone', STONE)], blocks=True)
TITLE, TITLE_AT = palette(COMMON)
SPRITES, SPRITES_AT = palette(COMMON)


def rgb(c):
    """The colour as MAME and tools/masks.py show it: 3 bits to 8."""
    return tuple((v << 5 | v << 2 | v >> 1) for v in c)


def flat(colours):
    return [v for c in colours for v in rgb(c)]


def nxp(c):
    """The two bytes of a colour in an .nxp file"""
    r, g, b = c
    return r << 5 | g << 2 | b >> 1, b & 1

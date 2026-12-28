"""The original's memory as the game starts, with the file offset of every byte.

MEM is the 64K, SRC has the offset in the file for each address, or -1. The
blocks are in the order of the tape, and a later one covers an earlier one.
Nothing is packed or scrambled in the file. The game starts at 0x8000.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
FILE = os.path.join(ROOT, 'original', 'Arkanoid.tap')
START, STACK = 0x8000, 0xFDE7

# offset in the file, address, length
BLOCKS = [
    (275, 0xF916, 1770),    # the loader
    (2067, 0x4000, 6912),   # the loading screen
    (8983, 0x88B8, 8000),
    (16987, 0xFE04, 2),     # changes of the loader
    (16993, 0xFE3C, 4),
    (17001, 0xA7E4, 20080),
    (37085, 0xFF63, 26),    # the end of the loader, which starts the game
    (37115, 0x61D7, 9000),
    (46119, 0x84FF, 961),
]

with open(FILE, 'rb') as f:
    DATA = f.read()
MEM = bytearray(65536)
SRC = [-1] * 65536
for offset, start, size in BLOCKS:
    MEM[start:start + size] = DATA[offset:offset + size]
    SRC[start:start + size] = range(offset, offset + size)
os.makedirs(OUT, exist_ok=True)

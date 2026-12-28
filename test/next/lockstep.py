#!/usr/bin/env python3
"""Compares the rules on the Next with the same rules on this computer, and the
time of the passes with that of the original.

usage: lockstep.py [-r] [-60] [-a] [NAME ...]    lists of test/rules/lists/
       -r  the release build, -60 with the video at 60 Hz, -a all lists.
       With no name, some that have everything in them

Run test/rules/run.py first: it compares the rules on this computer with the
original, and leaves the logs. This test takes their keys and chance, and plays a
whole game with them on both. A pass must take a frame, as in the original.
"""
import concurrent.futures
import os
import subprocess
import sys

import next as N

LISTS = os.path.join(N.ROOT, 'test', 'rules', 'lists')
SOME = 'one round4 round8 round15 round21 round27 laser1 laser3 fast wide hold door last won'.split()
names = [a for a in sys.argv[1:] if not a.startswith('-')] or (sorted(os.listdir(LISTS)) if '-a' in sys.argv else SOME)


def run(name):
    ours, theirs, log = [os.path.join(N.WORK, name + x) for x in ('.next', '.raw', '.log')]
    round_no = next(x.split()[1] for x in open(os.path.join(LISTS, name)) if x.startswith('round '))
    N.play('step-' + name, 75, [(12, 'a')], probe='lockstep.lua', probe_path=os.path.join(N.HERE, 'probe.lua'), log=log, out=ours, round=round_no)
    with open(theirs, 'w') as f:
        subprocess.run([os.path.join(N.WORK, 'host'), os.path.join(N.ROOT, 'original', 'Arkanoid.tap'), log, round_no], stdout=f)
    a, b = [[x.split() for x in open(f)] for f in (ours, theirs)]
    a = [x for x in a if len(x) == 4 and len(x[3]) == len(b[0][3])]
    for x, y in zip(a, b):
        if x[3] != y[3]:
            bad = ['byte %d is %s, not %s' % (i // 2, x[3][i:i + 2], y[3][i:i + 2]) for i in range(0, len(y[3]), 2) if x[3][i:i + 2] != y[3][i:i + 2]]
            return False, '%s: pass %s: %s' % (name, x[1], '; '.join(bad[:10]))
    n = min(len(a), len(b))
    times = [float(x[2]) for x in a[:n]]
    steps = [q - p for p, q in zip(times, times[1:]) if q - p < 0.1]    # without what is between lives and rounds
    mean = 1000 * sum(steps) / max(1, len(steps))
    most = 20.9 if N.SIXTY else 20.5                                   # ms. The frames of the Next are 20.26 and 17.19
    return n > 100 and mean < most, '%s: %d passes equal, %.2f ms each' % (name, n, mean)


with concurrent.futures.ThreadPoolExecutor(4) as pool:
    results = list(pool.map(run, names))
for ok, text in results:
    print(('ok    ' if ok else 'FAIL  ') + text)
sys.exit(not all(ok for ok, _ in results))

#!/usr/bin/env python3
"""Measures how long each picture takes on the Next.

usage: frames.py [-r] [-60] [ROUND ...]    -r the release build, -60 at 60 Hz

A player plays some rounds, and round 14 again with the busiest scene, which the
probe holds by writing the state: three balls, three aliens, and a capsule or a
shot. Nearly every frame of play must have a new picture. The frame in which a bat
is lost does not count.
"""
import concurrent.futures
import os
import sys

import next as N

rounds = [int(a) for a in sys.argv[1:] if not a.startswith('-')] or [1, 14, 20, 29, 33]


def run(job):
    n, worst = job
    name = 'frames%d%s' % (n, 'w' * worst)
    out = os.path.join(N.WORK, name + '.txt')
    N.play(name, 60, [(12, 'a')], probe='time.lua', probe_path=os.path.join(N.HERE, 'probe.lua'), out=out, worst=int(worst), round=n, player=n)
    lines = [x.split() for x in open(out)]
    t = sorted(int(x[2]) for x in lines if x[0] == 'F')
    d = sorted(int(x[1]) for x in lines if x[0] == 'F')
    pictures, missed, lost = [int(x) for x in lines[-1][1:]]
    missed = max(0, missed - lost)
    return missed * (100 if worst else 200) < pictures, 'round %d%s: %d pictures, %d frames with none. Drawn after %d lines (half), %d (most); the next one ready after %d ' \
        '(half), %d (99 of 100), %d (most)' % (n, ', the busiest scene' if worst else '', pictures, missed, d[len(d) // 2], d[-1], t[len(t) // 2],
                                              t[len(t) * 99 // 100], t[-1])


if __name__ == '__main__':
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        results = list(pool.map(run, [(n, False) for n in rounds] + [(14, True)]))
    for ok, text in results:
        print(('ok    ' if ok else 'FAIL  ') + text)
    sys.exit(not all(ok for ok, _ in results))

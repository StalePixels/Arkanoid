#!/usr/bin/env python3
"""Plays long games, and checks that the program never stops.

usage: soak.py [-r]    -r the release build

A player that follows the ball plays for some minutes from each of a few rounds. The
longest time with no pass must be that of a change of scene.
"""
import concurrent.futures
import os
import sys

import next as N

SECONDS = 260


def run(n):
    out = os.path.join(N.WORK, 'soak%d.txt' % n)
    N.play('soak%d' % n, SECONDS, [(12, 'a')], probe='soak.lua', probe_path=os.path.join(N.HERE, 'probe.lua'), out=out, round=n, player=n)
    passes, longest, rounds = open(out).read().split()
    return float(longest) < 6 and int(passes) > 5000, 'from round %d: %s passes, rounds %s, at most %s seconds with none' % (n, passes, rounds, longest)


if __name__ == '__main__':
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        results = list(pool.map(run, (1, 2, 3, 4, 13, 18, 22, 29)))
    for ok, text in results:
        print(('ok    ' if ok else 'FAIL  ') + text)
    sys.exit(not all(ok for ok, _ in results))

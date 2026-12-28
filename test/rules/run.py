#!/usr/bin/env python3
"""Compares what the rules in src/rules/ do with what the original does.

usage: run.py [-k] [-v] [NAME ...]    lists in test/rules/lists/; all with no name
       -k  uses the logs of the original that are there already, -v shows passes that differ

The original runs in MAME (original.sh, which needs ARKANOID_ROMS) and writes its
state at each pass. host.c starts from each of them, plays one pass with the same
keys, and compares what the player sees after it: the bat, balls and aliens to a
pixel, the angles, speed, score, blocks, capsule, shot and lives.
"""
import concurrent.futures
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
WORK = os.path.join(ROOT, 'build', 'test')
TAPE = os.path.join(ROOT, 'original', 'Arkanoid.tap')
keep = '-k' in sys.argv
names = [a for a in sys.argv[1:] if a not in ('-k', '-v')] or sorted(os.listdir(os.path.join(HERE, 'lists')))


def run(name):
    listed, log = os.path.join(HERE, 'lists', name), os.path.join(WORK, name + '.log')
    if not keep or not os.path.exists(log):
        if os.path.exists(log):
            os.remove(log)
        subprocess.run([os.path.join(HERE, 'original.sh'), listed, log], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    ours = subprocess.run([os.path.join(WORK, 'host'), TAPE, log], stdout=subprocess.PIPE, text=True).stdout.splitlines()
    if not ours or not ours[-1].startswith('END'):
        return False, name + ': the rules stopped', []
    passes, bad, soft, ends, mine, theirs = [int(x) for x in ours[-1].split()[1:]]
    return bad * 500 <= passes and passes > 100, '%s: %d passes, %d differ. Aliens burst %d times, in the original %d' % (name, passes, bad, mine, theirs), ours[:-1]


os.makedirs(WORK, exist_ok=True)
subprocess.run(['cc', '-O1', '-std=c99', '-Wall', '-Wno-int-to-void-pointer-cast', '-I' + os.path.join(ROOT, 'src'), '-o', os.path.join(WORK, 'host'),
                os.path.join(HERE, 'host.c')], check=True)
bad = 0
with concurrent.futures.ThreadPoolExecutor(6) as pool:
    for ok, text, lines in pool.map(run, names):
        print('ok  ' if ok else 'BAD ', text)
        if not ok or '-v' in sys.argv:
            print('\n'.join(lines))
        bad += not ok
sys.exit(bad != 0)

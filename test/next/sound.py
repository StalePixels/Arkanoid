#!/usr/bin/env python3
"""Compares the sound with the speaker of the original.

usage: sound.py [-r]

For the effects, the original runs in a 48K Spectrum in MAME (ARKANOID_ROMS) and gives
the times of its speaker. The times between the changes must be the same, to a part of
a video line. For the tune of the title, each note must have as many changes, as much
time on, and the same length. Nothing here plays or records any sound.
"""
import concurrent.futures
import os
import subprocess
import sys
import tempfile

import next as N

sys.path.insert(0, os.path.join(N.ROOT, 'tools', 'map'))
from orig import MEM  # noqa: E402

ROMS = os.environ.get('ARKANOID_ROMS') or sys.exit('ARKANOID_ROMS is not set: the folder that has the spectrum ROM set of MAME')
PINESY = os.environ.get('PINESY', '/Applications/Pinesy.app/Contents/MacOS/Pinesy')
LINE = 224 / 3.5e6
REST, LOUD = 0x40, 0x28
N_FRAMES = 8            # of an effect. Later, play can have another sound
EFFECTS = {'alien': 0x95DF, 'life': 0x95C1, 'grow': 0x95AC, 'leave': 0x9604, 'shot': 0x95A1}


def original(name, what, seconds):
    log = os.path.join(N.WORK, 'speaker-' + name)
    with tempfile.TemporaryDirectory(dir=N.WORK) as w:
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', ARKANOID_TAP=os.path.join(N.ROOT, 'original', 'Arkanoid.tap'), ARKANOID_LOG=log, ARKANOID_SOUND=what)
        subprocess.run(['timeout', '-k', '5', '60', PINESY, '--', 'spectrum', '-rompath', ROMS, '-video', 'none', '-sound', 'none', '-nothrottle',
                        '-skip_gameinfo', '-noplugins', '-autoboot_script', os.path.join(N.HERE, 'speaker.lua'), '-autoboot_delay', '0', '-seconds_to_run',
                        str(seconds), '-cfg_directory', w, '-nvram_directory', w, '-snapshot_directory', w], env=env, stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL)
    rows = [x.split() for x in open(log)]
    return float(rows[0][1]), [(int(x[0]), float(x[1])) for x in rows[1:] if x[0] in '01']


def gaps(times):
    return [b - a for a, b in zip(times, times[1:])]


def frames(times):
    out = [[]]
    for g in times:
        if g < 60:
            out[-1].append(g)
        else:
            out.append([])
    return out[1:]


def effect(name):
    start, edges = original(name, 'effect %d' % EFFECTS[name], 3)
    want = [g / LINE for g in gaps([t for _, t in edges])]
    out = os.path.join(N.WORK, 'effect-' + name)
    N.play('sound-' + name, 40, [(12, 'a')], probe='sound.lua', probe_path=os.path.join(N.HERE, 'probe.lua'), out=out, effect='37 %d' % EFFECTS[name])
    rows = [x.strip() for x in open(out)]
    rows = [int(x) for x in rows[rows.index('EFFECT') + 1:] if x.isdigit()]
    at, last, level = [], REST, 0
    for n, v in enumerate(rows):                # the place of a change, from the mixed line
        now = v - REST
        if level == 0 and now > 0:
            at.append(n + 1 - now / LOUD)
            level = 1
        elif level == 1 and now < LOUD:
            at.append(n + now / LOUD)
            level = 0
    got = gaps(at)
    # Frame by frame: between two frames the speaker rests. A change at the very end
    # of the picture can be in one of the two only.
    want, got = frames(want), frames(got)
    pairs = [(a, b) for x, y in zip(want[:N_FRAMES], got[:N_FRAMES]) for a, b in zip(x, y)]
    n, worst = len(pairs), max((abs(a - b) for a, b in pairs), default=99)
    if any(abs(len(x) - len(y)) > 1 + len(x) // 10 for x, y in zip(want[:N_FRAMES], got[:N_FRAMES])):
        worst = 99
    return worst < 0.5 and n > 5, '%s: %d changes of the speaker, at most %.2f lines from the original' % (name, n, worst)


def in_note(edges, start, end):
    """(changes of the speaker, the part of the time that it is on)"""
    inside = [(v, t) for v, t in edges if start <= t < end]
    on = sum(q - p for (v, p), (_, q) in zip(inside, inside[1:]) if v)
    return len(inside), on / (end - start)


def tunes():
    """The tune of the title with the original's, note for note. The others have the
    same loop, so there the notes are compared."""
    notes = MEM[0xF4CB:].index(0x40)
    start, theirs = original('title', 'tune 62401', 30)
    each = (theirs[-1][1] - start) / notes
    out = os.path.join(N.WORK, 'tunes')
    N.play('sound-tunes', 45, [(20, 'a')], probe='sound.lua', probe_path=os.path.join(N.HERE, 'probe.lua'), out=out)
    rows = [x.split() for x in open(out)]
    ours = [(int(x[1]), float(x[2])) for x in rows if x[0] == 'S']
    begun = [(float(x[1]), int(x[2]), int(x[3])) for x in rows if x[0] == 'NOTE']
    poor, worst = [], 0
    for k in range(40):
        a, b = in_note(ours, begun[k][0], begun[k + 1][0]), in_note(theirs, start + k * each, start + (k + 1) * each)
        off = max(abs(a[0] / b[0] - 1), abs(a[1] - b[1]), abs((begun[k + 1][0] - begun[k][0]) / each - 1))
        worst = max(worst, off)
        if off > 0.03:
            poor.append(k)
    want = []
    for a, b, table in ((0xF4CB, 0xF54D, 0xF495), (0xF233, 0xF265, 0xF1FD), (0xF10A, 0xF119, 0xF0D4)):
        n = MEM[a:].index(0x40)
        want.append([(MEM[table + (MEM[a + k] + 12 & 255)], MEM[table + (MEM[b + k] + 12 & 255)]) for k in range(n) if MEM[b + k] != 0x40])
    got = [n[1:] for n in begun]
    title = next(k for k in range(len(got)) if got[k] != want[0][k % len(want[0])])
    story = got[title:title + len(want[1])] == want[1]
    life = any(got[k:k + len(want[2])] == want[2] for k in range(title, len(got)))
    return not poor and story and life, 'tunes: the title differs by at most %.1f percent in 40 notes%s; story %s; start of a life %s' % (
        100 * worst, ' (poor: %s)' % poor if poor else '', 'right' if story else 'WRONG', 'right' if life else 'WRONG')


if __name__ == '__main__':
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        jobs = [pool.submit(tunes)] + [pool.submit(effect, n) for n in EFFECTS]
        results = [j.result() for j in jobs]
    for ok, text in results:
        print(('ok    ' if ok else 'FAIL  ') + text)
    sys.exit(not all(ok for ok, _ in results))

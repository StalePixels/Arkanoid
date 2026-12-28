#!/usr/bin/env python3
"""Plays what is around a game, and checks what the program has then.

usage: scenes.py [-r] [NAME ...]    -r the release build. All scenes with no name

It also makes a sheet of pictures of each scene, build/test/scene-NAME.png. In
`download` the original is not on the card, and the program gets it from the
server, so this one needs a network and runs at real speed.
"""
import concurrent.futures
import os
import sys

from PIL import Image

import next as N

START = [(12, 'a')]
PLAY = 36                       # the first passes, when a key starts the game at 12


def value(seen, name, time):
    return next(bytes.fromhex(x[2]) for x in seen if x[1] == name and float(x[0]) == time)


# seconds, keys, times of pictures, pokes, what to see, and what must be true
SCENES = {
    'start': dict(seconds=12, snaps=[8.6, 9], see=[]),
    'download': dict(seconds=26, snaps=[9, 11, 13, 24], see=[(25, 'best', 0, 6)], original=False,
                     check=lambda s: value(s, 'best', 25)[1] == 5),
    # no key: the tune four times, then the demonstration, then the title again
    'demo': dict(seconds=172, snaps=[60, 105, 112, 170], see=[(110, 'demo', 0, 1), (110, 'round_no', 0, 1), (171, 'round_no', 0, 1)],
                 check=lambda s: value(s, 'demo', 110) == b'\1' and value(s, 'round_no', 110) == b'\1' and value(s, 'round_no', 171) == b'\0'),
    # the last bat goes with a high score. The name is AB
    'name': dict(seconds=62, keys=START + [(49.2, 'm'), (50.5, 'g'), (51.5, 'mm'), (53.2, 'g'), (54.5, '{ENTER}'), (55.2, '{ENTER}'), (55.9, '{ENTER}')], timing='0.18 0.35 0.3',
                 snaps=[PLAY + 1, 41, 45, 48, 51, 56], pokes=[(PLAY, 'lives', 0, 1), (PLAY, 'score', 1, 7), (PLAY, 'balls', 1, 170), (PLAY, 'balls', 3, 150)],
                 see=[(60, 'table_room', 0, 26), (60, 'best', 0, 6)],
                 check=lambda s: value(s, 'table_room', 60)[:3].strip().isalpha() and value(s, 'best', 60)[1] == 7),
    # the cheat: after a game in round 5, SPACE plays round 5 again
    'cheat': dict(seconds=62, keys=START + [(47, 'a'), (48.2, '{SPACE}')], round=5, snaps=[PLAY + 1, 41, 46, 48, 50, 58],
                  pokes=[(PLAY, 'lives', 0, 1), (PLAY, 'balls', 3, 176), (PLAY, 'balls', 1, 170), (40, 'cheat', 0, 1), (46, 'cheat', 0, 1)],
                  see=[(60, 'round_no', 0, 1), (60, 'lives', 0, 1), (60, 'score', 0, 2)],
                  check=lambda s: value(s, 'round_no', 60) == b'\5' and value(s, 'lives', 60)[0] > 2),
    # the exit: the next round, and points for the blocks that are left
    'leave': dict(seconds=PLAY + 12, keys=START, player=2, pokes=[(PLAY, 'power', 0, 4)], snaps=[PLAY + 1, PLAY + 2, PLAY + 3, PLAY + 4, PLAY + 6, PLAY + 8],
                  see=[(PLAY + 10, 'round_no', 0, 1), (PLAY + 10, 'score', 0, 6)],
                  check=lambda s: value(s, 'round_no', PLAY + 10) == b'\2' and value(s, 'score', PLAY + 10)[2] > 3),
    # the last round is won: the face goes, the end of the story, the title
    'won': dict(seconds=80, keys=START, player=4, round=33, pokes=[(PLAY + 1, 'doh_hits', 0, 1), (PLAY + 5, 'doh_hits', 0, 1)],
                snaps=[PLAY + 1, 42, 44, 50, 60, 66, 72, 79], see=[(79, 'round_no', 0, 1), (79, 'doh', 0, 1), (79, 'text', 0, 2)],
                check=lambda s: value(s, 'text', 79) == bytes((0x53, 0xE9))),
    'capsules': dict(seconds=PLAY + 26, keys=START, player=6, round=6, snaps=[PLAY + 2 + 3 * n for n in range(8)],
                     pokes=[(PLAY + 1 + 3 * n, *p) for n, k in enumerate((2, 5, 3, 1, 0, 6, 4)) for p in
                            (('capsule', 3, k), ('capsule', 1, 72), ('capsule', 2, 150), ('capsule', 0, 1))], see=[]),
}
names = [a for a in sys.argv[1:] if not a.startswith('-')] or list(SCENES)


def run(name):
    s = SCENES[name]
    seen, loading = os.path.join(N.WORK, 'seen-' + name), os.path.join(N.WORK, 'loading.bin')
    more = {k: s[k] for k in ('player', 'round') if k in s}
    if name == 'start':
        more['loading'] = loading
    folder, _ = N.play('scene-' + name, s['seconds'], s.get('keys', ()), s['snaps'], original=s.get('original', True), timing=s.get('timing', '0.4 0.1 0.1'),
                       pokes=';'.join('%s %s %d %d' % p for p in s.get('pokes', ())), see=';'.join('%s %s %d %d' % p for p in s['see']), seen=seen, **more)
    shots = sorted(x for x in os.listdir(os.path.join(folder, 'snap')) if x.endswith('.png'))[:len(s['snaps'])]
    sheet = Image.new('RGB', (4 * 516, (len(shots) + 3) // 4 * 388))
    for n, shot in enumerate(shots):
        im = Image.open(os.path.join(folder, 'snap', shot)).convert('RGB').crop((104, 48, 616, 240))
        sheet.paste(im.resize((512, 384), Image.NEAREST), (n % 4 * 516, n // 4 * 388))
    out = os.path.join(N.WORK, 'scene-%s.png' % name)
    sheet.save(out)
    if name == 'start':
        want = Image.open(os.path.join(N.ROOT, 'art', 'loading', 'screen.png')).tobytes()
        same = open(loading, 'rb').read() == want
        return same, 'start: Layer 2 %s the loading screen' % ('is' if same else 'is not')
    rows = [x.split() for x in open(seen)]
    if 'check' not in s:
        return True, '%s: to look at, %s' % (name, out)
    ok = len(rows) == len(s['see']) and s['check'](rows)
    return ok, '%s: %s  %s' % (name, ', '.join('%s at %s is %s' % (r[1], r[0], r[2]) for r in rows), out)


if __name__ == '__main__':
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        results = list(pool.map(run, names))
    for ok, text in results:
        print(('ok    ' if ok else 'FAIL  ') + text)
    sys.exit(not all(ok for ok, _ in results))

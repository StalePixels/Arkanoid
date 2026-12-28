"""What the tests on the Next share: they start the program from NextZXOS in MAME
with pinesy-harness, and give it a probe. ARKANOID_HARNESS is the harness's folder.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
WORK = os.path.join(ROOT, 'build', 'test')
HARNESS = os.environ.get('ARKANOID_HARNESS') or sys.exit('ARKANOID_HARNESS is not set: the folder of pinesy-harness')
BUILD = os.path.join(ROOT, 'build', 'release' if '-r' in sys.argv else 'debug')
SIXTY = '-60' in sys.argv
os.makedirs(WORK, exist_ok=True)


def play(name, seconds, keys=(), snaps=(), original=True, probe='probe.lua', timing='0.4 0.1 0.1', **variables):
    """Runs the program. Returns the folder of the run, and whether it went well.
    The variables go to the probe, as ARKANOID_NAME."""
    lines = ['put %s/Arkanoid.nex /Arkanoid/Arkanoid.nex' % BUILD]
    if original:
        lines += ['put %s/original/Arkanoid.tap /Arkanoid/Arkanoid.tap' % ROOT, 'no-network', 'mame -nothrottle']
    lines += ['autostart .cd "/Arkanoid"', 'autostart .nexload Arkanoid.nex', 'keytiming ' + timing]
    lines += ['key %s %s' % k for k in keys] + ['seconds %s' % seconds]
    if snaps:
        lines.append('snap ' + ' '.join(map(str, snaps)))
    scn = os.path.join(WORK, name + '.scn')
    with open(scn, 'w') as f:
        f.write('\n'.join(lines) + '\n')
    env = dict(os.environ, ARKANOID_MAP=os.path.join(BUILD, 'tmp', 'Arkanoid.map'), ARKANOID_60='1' if SIXTY else '',
               PINESY_HARNESS_PROBE=os.path.join(HERE, probe))
    env.update({'ARKANOID_' + k.upper(): str(v) for k, v in variables.items()})
    r = subprocess.run([os.path.join(HARNESS, 'run.py'), scn], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    folder = [x.split()[-1] for x in r.stdout.splitlines() if x.startswith('run dir')]
    if not folder:
        sys.exit(r.stdout)
    return folder[0], r.returncode == 0

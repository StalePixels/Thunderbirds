#!/usr/bin/env python3
"""replay.py [MISSION [SECONDS [BUILD [SEED]]]]: records a mission on the Next and
plays it again on this computer. The state after each pass must be equal."""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
NAMES = [w + n for w in ('A ', 'B ') for n in ('control', 'dead', 'state', 'frame', 'x', 'y', 'step', 'room', 'act',
                                              'climbing', 'chosen', 'item 1', 'item 2', 'health')] \
    + ['hot', 'room', 'kind', 'time', 'hand', 'seed 0', 'seed 1', 'seed 2', 'seed 3']

mission = int(sys.argv[1]) if len(sys.argv) > 1 else 3
seconds = sys.argv[2] if len(sys.argv) > 2 else '90'
build = sys.argv[3] if len(sys.argv) > 3 else 'release'
seed = sys.argv[4] if len(sys.argv) > 4 else '1'
name = 'replay%d-%s' % (mission, seed)
log = os.path.join(OUT, name + '.log')
env = dict(os.environ, TB_PROBE=os.path.join(HERE, 'play.lua'), TB_STEPS=os.path.join(HERE, 'record.lua'), TB_LOG=log,
           TB_MISSION=str(mission), TB_SEED=seed)
run = subprocess.run([os.path.join(HERE, 'run.sh'), name, seconds, build], env=env, input='', text=True, capture_output=True)
if 'exit 0' not in run.stdout:
    sys.exit('the run on the Next failed: ' + run.stdout + run.stderr)
tool = os.path.join(OUT, 'replay-%d-%s' % (mission, seed))
rules = [os.path.join(ROOT, 'src/rules', f) for f in ('state.c', 'who.c', 'pass.c', 'm1.c', 'm2.c', 'm3.c', 'm4.c')]
subprocess.run(['cc', '-DHOST', '-O1', '-w', '-I' + os.path.join(ROOT, 'src'), '-o', tool, os.path.join(HERE, 'replay.c')] + rules,
               check=True)
file = os.path.join(ROOT, 'build/map/side%d-TBIRDS%d' % (1 + (mission > 2), mission))
if not os.path.exists(file):
    subprocess.run([sys.executable, os.path.join(ROOT, 'tools/map/disk.py')], stdout=subprocess.DEVNULL, check=True)
ours = subprocess.run([tool, file, log], capture_output=True, text=True, check=True).stdout.split('\n')
text = open(log).read()
its = re.findall(r'STATE (.*)', text)
rooms = {s.split()[29] for s in its}
for n, (a, b) in enumerate(zip(its, ours)):
    a, b = a.split(), b.split()
    if a != b:
        diff = ['%s: the Next %s, here %s' % (NAMES[i] if i < len(NAMES) else 'sprite value %d' % (i - len(NAMES)), x, y)
                for i, (x, y) in enumerate(zip(a, b)) if x != y]
        sys.exit('mission %d: pass %d of %d differs in room %s, kind %s\n  ' % (mission, n, len(its), a[29], a[30]) + '\n  '.join(diff[:12]))
if 'ERROR' in text or len(its) < 50:
    sys.exit('mission %d: only %d passes: %s' % (mission, len(its), text[-300:]))
print('mission %d: %d passes on the Next in %d rooms, all equal' % (mission, len(its), len(rooms)))

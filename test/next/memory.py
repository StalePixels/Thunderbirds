#!/usr/bin/env python3
"""memory.py [MISSION [SECONDS [BUILD [SEED]]]]: what the hardware has, against
what the state says: sprites, patterns, palettes and the room in Layer 2. It
needs Pillow and the PNGs in art/. TB_DARK=1 is mission 1 without a light."""
import os
import re
import subprocess
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
HEADS = {1: 25, 2: 36, 3: 21, 4: 33}
TOP = 88

mission = int(sys.argv[1]) if len(sys.argv) > 1 else 1
seconds = sys.argv[2] if len(sys.argv) > 2 else '80'
build = sys.argv[3] if len(sys.argv) > 3 else 'release'
seed = sys.argv[4] if len(sys.argv) > 4 else '1'
name = 'memory%d-%s%s' % (mission, seed, '-dark' if os.getenv('TB_DARK') else '')
log = os.path.join(OUT, name + '.log')

# The places of three values in the state of missions 1 and 2, from the compiler.
probe = os.path.join(OUT, name + '-places')
with open(probe + '.c', 'w') as f:
    f.write('#include <stdio.h>\n#include <stddef.h>\n#include "rules/rules.h"\n'
            'int main(void) { printf("%d %d %d %d", (int)((char *)&m1.depth - (char *)&m1), (int)((char *)&m2.depth - (char *)&m2),'
            '(int)((char *)&m1.lit_shown - (char *)&m1), (int)sizeof(thing_t)); }\n')
subprocess.run(['cc', '-DHOST', '-w', '-I' + os.path.join(ROOT, 'src'), '-o', probe, probe + '.c',
                os.path.join(ROOT, 'src/rules/state.c')], check=True)
d1, d2, lit, size = subprocess.run([probe], capture_output=True, text=True, check=True).stdout.split()
size = int(size)

env = dict(os.environ, TB_PROBE=os.path.join(HERE, 'play.lua'), TB_STEPS=os.path.join(HERE, 'memory.lua'), TB_LOG=log,
           TB_MISSION=str(mission), TB_SEED=seed, TB_DEPTH1=d1, TB_DEPTH2=d2, TB_LIT=lit, TB_THING=str(size))
if os.getenv('TB_DARK'):
    env['TB_ROOM'] = '25'
run = subprocess.run([os.path.join(HERE, 'run.sh'), name, seconds, build], env=env, input='', text=True, capture_output=True)
if 'exit 0' not in run.stdout:
    sys.exit('the run on the Next failed: ' + run.stdout + run.stderr)
text = open(log).read()
if 'ERROR' in text:
    sys.exit(text[text.index('ERROR'):][:300])

faults, seen = [], {}


def colours(name):
    """The 256 colours of a palette file, 3 bits each."""
    b = open(os.path.join(ROOT, 'gfx/palettes', name + '.nxp'), 'rb').read()
    return [(b[2 * i] >> 5, b[2 * i] >> 2 & 7, (b[2 * i] & 3) << 1 | b[2 * i + 1] & 1) for i in range(len(b) // 2)]


ROOM, PEOPLE, PANEL = (colours('%s%d' % (w, mission)) for w in ('room', 'people', 'panel'))


def tiles(path, rows, across):
    """A PNG in columns of 8 pixels as tiles of 16 x 16, with None for clear."""
    im = Image.open(os.path.join(ROOT, 'art', path)).convert('RGB').load()

    def at(x, y):
        if x >= 8 * across or y >= rows:
            return None
        c = im[x & 7, (x >> 3) * rows + y]
        return None if c == (255, 0, 255) else tuple(v >> 5 for v in c)
    return [[at(x + 16 * i, y + 16 * j) for y in range(16) for x in range(16)]
            for j in range(2 if rows > 16 else 1) for i in range(2 if across > 2 else 1)]


def picture(small, n):
    if (small, n) not in seen:
        if not small:
            t = tiles('bodies%d/%02d.png' % (mission, n), 24, 3)
        elif n < HEADS[mission]:
            t = tiles('heads%d/%02d.png' % (mission, n), 16, 2)
        elif n == HEADS[mission]:
            t = [[None] * 256]
        else:
            t = tiles('items%d/%02d.png' % (mission, n - HEADS[mission]), 16, 2)
        seen[small, n] = t
    return seen[small, n]


def check(fault, *what):
    if fault:
        faults.append('look %d, room %d: ' % (looks, room) + ' '.join(map(str, what)))


looks, things_seen, rooms, dark_seen, wet_seen, most = 0, 0, set(), 0, 0, 0
for part in text.split(' LOOK ')[1:]:
    looks += 1
    lines = part.split('\n')
    m, room, deep1, deep2, light = map(int, lines[0].split())
    d = {k: bytes.fromhex(v) for k, v in re.findall(r'\d+\.\d+ (\w+) ([0-9a-f]+)$', part, re.M) if k in
         ('THINGS', 'OBJECTS', 'SPRITES', 'PATTERNS', 'PENS', 'LAYER', 'ROOM')}
    if len(d) < 7:
        break
    rooms.add(room)
    sprite = [d['SPRITES'][5 * i:5 * i + 5] for i in range(128)]
    pattern = [d['PATTERNS'][256 * i:256 * i + 256] for i in range(28)]
    want = {}

    def same(p, t):
        return all((v == 227) if c is None else (v != 227 and PEOPLE[v] == c) for v, c in zip(pattern[p], t))

    here = 0
    for n in range(6):
        x, y, pic, small, owner = d['THINGS'][size * n:size * n + 5]
        if pic & 127 == 127:
            continue
        here += 1
        turned = pic >> 7
        for i, t in enumerate(picture(small, pic & 127)):
            check(not same(4 * n + i, t), 'thing', n, 'has another pattern', i, 'than picture', pic & 127)
            a = x + 32 + (0 if small else ((8, -8)[i & 1] if turned else 16 * (i & 1)))
            b = y + TOP - 24 + 32 + 16 * (i >> 1)
            want[4 + 4 * n + i] = (a & 511, b & 255, 0 if small and pic & 127 > HEADS[mission] else owner, turned, 4 * n + i)
    things_seen += here
    most = max(most, here)
    lying = [(d['OBJECTS'][i] >> 4, d['OBJECTS'][i] & 15) for i in range(0, 24, 2)
             if 255 not in d['OBJECTS'][:i + 1:2] and d['OBJECTS'][i] >> 4 and d['OBJECTS'][i + 1] == room][:4]
    for i, (k, x) in enumerate(lying):
        check(not same(24 + i, picture(1, HEADS[mission] + k)[0]), 'item', k, 'has another pattern')
        want[i] = (16 * x + 32, 0x68 + TOP - 24 + 32, 0, 0, 24 + i)
    for i, s in enumerate(sprite):
        shows = s[3] >> 7
        check(shows != (i in want), 'sprite', i, 'shows' if shows else 'is missing')
        if shows and i in want:
            got = (s[0] | (s[2] & 1) << 8, s[1], s[2] >> 6, s[2] >> 3 & 1, s[3] & 63)
            check(got != want[i], 'sprite', i, got, 'not', want[i])
    pens = [tuple(v >> 5 for v in d['PENS'][3 * i:3 * i + 3]) for i in range(768)]
    dark = mission == 1 and not light
    dark_seen += dark
    for i in range(128):
        check(not dark and i < len(ROOM) and pens[i] != ROOM[i], 'room colour', i, pens[i], ROOM[i])
        check(pens[i] != pens[i + 128], 'room colour', i, 'is not that in front')
        check(dark and (pens[i][0], pens[i][1] > 1) != (0, False), 'dark colour', i, pens[i])
    for i, c in enumerate(PANEL):
        check(pens[256 + i] != c, 'panel colour', i)
    for i, c in enumerate(PEOPLE):
        check(pens[512 + i] != c, 'sprite colour', i, pens[512 + i], c)
    deep = deep1 if mission == 1 else deep2 if mission == 2 else 0
    dry = 104 if deep < 2 else 104 - deep
    wet_seen += dry < 104
    bad = sum((r | 0x40 if i >> 8 >= dry else r) != s for i, (r, s) in enumerate(zip(d['ROOM'], d['LAYER'])))
    check(bad, bad, 'pixels of Layer 2 are not those of the room')
print('mission %d: %d looks in %d rooms, %d things, at most %d at once, %d in the dark, %d with water: %d faults'
      % (mission, looks, len(rooms), things_seen, most, dark_seen, wet_seen, len(faults)))
print('\n'.join(faults[:12]))
sys.exit(1 if faults or looks < 5 else 0)

#!/usr/bin/env python3
"""rooms.py [MISSION ...]: paints every room with src/paint/paint.c on this
computer, from the PNGs in art/. It compares which pixels the blocks cover with
a painter of its own, and writes a sheet of all rooms to build/test/."""
import ctypes
import os
import subprocess
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import disk
import tables

OUT = os.path.join(ROOT, 'build', 'test')
os.makedirs(OUT, exist_ok=True)
HOST = '''
#include "paint/paint.h"
u8 mem[65536], art[2][256 * 64], picture[104 * 256];
u8 og(u16 a) { return mem[a]; }
const u8 *og_at(u16 a) { return mem + a; }
const u8 *tile_art(u8 set, u8 n) { return art[set] + 64 * n; }
u8 *room_line(u8 y) { return picture + 256 * y; }
'''
open(os.path.join(OUT, 'rooms_host.c'), 'w').write(HOST)
LIB = os.path.join(OUT, 'rooms-%d.so' % os.getpid())
subprocess.run(['cc', '-shared', '-fPIC', '-DHOST', '-O2', '-I' + os.path.join(ROOT, 'src'), '-o', LIB,
                os.path.join(OUT, 'rooms_host.c'), os.path.join(ROOT, 'src/paint/paint.c')], check=True)
lib = ctypes.CDLL(LIB)
os.remove(LIB)
TABLES = {1: (0x61D8, 0x6278, 0x8072, 69), 2: (0x6298, 0x6338, 0x7F34, 46),
          3: (0x6298, 0x6338, 0x7678, 38), 4: (0x6298, 0x6338, 0x790E, 36)}


def covered(mem, m, r, art):
    """{(x, y): is in front} for each pixel that a block covers."""
    rooms, lists, blocks, count = TABLES[m]
    at = rooms + 2 * ((r or count) - 1)
    a = mem[at] | mem[at + 1] << 8
    n = (mem[at + 2] - mem[at] & 255) >> 1      # the original counts in one byte
    b = a + 2 * (0x19 if n == 0x44 else n)
    out = {}
    for front in (0, 1):
        for i in range(a, b, 2):
            place, n = mem[lists + i], mem[lists + i + 1]
            if (n >= 0xC0) != front:
                continue
            s = int(0x60 <= n < 0xC0)
            base = tables.MISSIONS[m]['chars'][s]
            ch = [mem[blocks + 16 * (n - 0xC0 if front else n) + k] for k in range(16)]
            on = {(x, y) for y in range(32) for x in range(32)
                  if mem[base + 8 * ch[(y >> 3) * 4 + (x >> 3)] + (y & 7)] >> (7 - (x & 7)) & 1}
            for y in range(32):
                for x in range(32):
                    c = ch[(y >> 3) * 4 + (x >> 3)]
                    if any((x + i, y + j) in on for i in (-1, 0, 1) for j in (-1, 0, 1)) \
                            or art[s][64 * c + (y & 7) * 8 + (x & 7)] != 227:
                        X, Y = (place & 31) * 8 + x, (place >> 5) * 16 + y
                        if X < 256 and Y < 96:
                            out[X, Y] = front
    return out


bad = 0
for m in [int(a) for a in sys.argv[1:]] or [1, 2, 3, 4]:
    side, file, _ = tables.FILES[m]
    mem = (ctypes.c_ubyte * 65536).in_dll(lib, 'mem')
    data = disk.Disk(side).read(file)[1]
    ctypes.memmove(ctypes.addressof(mem) + 0x6000, data, len(data))
    arts = []
    for s in (0, 1):
        art, k = b'', 0
        while os.path.exists(os.path.join(ROOT, 'art/tiles%d/set%d-%d.png' % (m, s, k))):
            im = Image.open(os.path.join(ROOT, 'art/tiles%d/set%d-%d.png' % (m, s, k)))
            art, k, pal = art + im.tobytes(), k + 1, im.getpalette()
        arts.append(art.ljust(256 * 64, b'\xE3'))
    ctypes.memmove(ctypes.addressof((ctypes.c_ubyte * 32768).in_dll(lib, 'art')), arts[0] + arts[1], 32768)
    pal = pal[:384] + pal[:384]
    count = TABLES[m][3]
    sheet = Image.new('RGB', (4 * 516, (count + 3) // 4 * 212), (90, 90, 90))
    for r in range(count):
        lib.room_paint(m, r)
        px = bytes((ctypes.c_ubyte * (104 * 256)).in_dll(lib, 'picture'))
        want = covered(mem, m, r, arts)
        for y in range(96):
            for x in range(256):
                v = px[y * 256 + x]
                c = want.get((x, y))
                if c is None:
                    bad += v not in (0, 2)
                else:
                    bad += (v >> 7 != c) or (v & 127) in (0, 2)
        im = Image.frombytes('P', (256, 104), px)
        im.putpalette(pal)
        sheet.paste(im.convert('RGB').resize((512, 208), 0), (r % 4 * 516, r // 4 * 212))
    sheet.save(os.path.join(OUT, 'rooms%d.png' % m))
    print('mission %d: %d rooms, %d wrong pixels so far' % (m, count, bad))
sys.exit(bad != 0)

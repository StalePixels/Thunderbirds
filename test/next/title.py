#!/usr/bin/env python3
"""title.py RUN: the Layer 2 dump `title` of a run shows the original loading
screen, pixel by pixel. For a loading screen with no mask."""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import disk

screen = disk.Disk(1).read('PLUS3SCR')[1]
ram = open(os.path.join(sys.argv[1], 'dump-title-ram.bin'), 'rb').read()
pal = open(os.path.join(sys.argv[1], 'dump-title-pal.bin'), 'rb').read()
seen, bad = {}, 0
for y in range(192):
    for x in range(256):
        bits = screen[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3]
        cell = screen[6144 + (y >> 3) * 32 + (x >> 3)]
        ink = bits >> (7 - (x & 7)) & 1
        colour = (cell & 7 if ink else cell >> 3 & 7), cell >> 6 & 1
        if colour[0] == 0:
            colour = (0, 0)
        i = ram[y * 256 + x]
        rgb = pal[2 * i], pal[2 * i + 1] & 1
        bad += seen.setdefault(colour, rgb) != rgb
        # bright magenta is 0xE7: 0xE3 is the transparent colour
        c = 0xE3 if rgb[0] == 0xE7 else rgb[0]
        # each of red, green and blue is on exactly when the Spectrum colour has it
        bad += (bool(c & 0xE0), bool(c & 0x1C), bool(c & 3 or rgb[1])) != (
            bool(colour[0] & 2), bool(colour[0] & 4), bool(colour[0] & 1))
print('%d colours, %d wrong pixels' % (len(seen), bad))
sys.exit(bad != 0 or len(seen) < 2)

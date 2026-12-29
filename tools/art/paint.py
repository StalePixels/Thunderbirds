#!/usr/bin/env python3
"""paint.py [1 2 3 4]: paints the pictures of a mission, from the original's
pixels in original/. It writes art/*.png with the palettes in its header, for
tools/masks.py. Nothing of the original is in this file.

The light comes from the top left. A shape has the hue that the original's
colour cell gives it, in four shades. The dark pixels inside a shape, which the
original needs for its grey, get the darkest shade."""
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import disk
import tables

CLEAR = 227
RED, MAGENTA, GREEN, CYAN, YELLOW, WHITE = 2, 3, 4, 5, 6, 7

# Ramps from light to dark, in the Next's levels of 0 to 7 for red, green, blue.
STONE = ((6, 6, 7), (4, 5, 5), (2, 3, 4), (1, 1, 2))
STEEL = ((6, 7, 7), (3, 5, 6), (1, 3, 5), (0, 1, 2))
GOLD = ((7, 7, 4), (7, 5, 1), (5, 3, 0), (2, 1, 0))
SAND = ((7, 6, 4), (6, 4, 2), (4, 3, 1), (2, 1, 0))
BRICK = ((7, 4, 3), (5, 2, 1), (3, 1, 1), (2, 0, 0))
PURPLE = ((7, 5, 7), (5, 3, 6), (3, 1, 4), (1, 0, 2))
WOOD = ((7, 5, 3), (5, 3, 1), (3, 2, 1), (1, 1, 0))
MOSS = ((5, 7, 3), (2, 5, 1), (1, 3, 1), (0, 1, 0))
LEAF = ((5, 7, 2), (1, 5, 1), (0, 3, 1), (0, 1, 0))
PAPER = ((7, 7, 7), (5, 5, 6), (3, 3, 4), (1, 1, 2))
NAVY = ((3, 5, 7), (1, 3, 6), (0, 1, 4), (0, 0, 2))
ROSE = ((7, 5, 6), (7, 3, 5), (5, 1, 3), (2, 0, 1))
MARBLE = ((7, 7, 7), (5, 6, 7), (3, 4, 5), (1, 2, 3))

# The material of each colour of the original, by mission.
ROOMS = {
    1: {1: NAVY, RED: BRICK, MAGENTA: PURPLE, GREEN: MOSS, CYAN: STONE, YELLOW: SAND, WHITE: STEEL},
    2: {1: NAVY, RED: BRICK, MAGENTA: PURPLE, GREEN: LEAF, CYAN: STEEL, YELLOW: GOLD, WHITE: PAPER},
    3: {1: NAVY, RED: BRICK, MAGENTA: ROSE, GREEN: LEAF, CYAN: MARBLE, YELLOW: GOLD, WHITE: PAPER},
    4: {1: NAVY, RED: BRICK, MAGENTA: WOOD, GREEN: LEAF, CYAN: STEEL, YELLOW: GOLD, WHITE: PAPER},
}
# The wall behind everything, its noise, and the ground in two shades.
WALL = {1: (1, 0, 0), 2: (0, 1, 1), 3: (0, 0, 1), 4: (0, 0, 1)}
FLOOR = {1: ((2, 1, 1), (4, 2, 1), (2, 1, 0)), 2: ((1, 2, 2), (2, 3, 4), (1, 1, 2)),
         3: ((1, 1, 2), (5, 2, 1), (2, 1, 0)), 4: ((1, 1, 2), (5, 3, 1), (2, 1, 0))}
COLOURS = {1: 0x9072, 2: 0x87EC, 3: 0x7ED0, 4: 0x820E}      # of the first set
BLOCKS = {1: 0x8072, 2: 0x7F34, 3: 0x7678, 4: 0x790E}
LAST_COLOUR = {1: 0x9272, 2: 0x89EC, 3: 0x80D0, 4: 0x840E}

SKIN = ((7, 6, 4), (6, 4, 3), (4, 2, 1), (2, 1, 0))
SUIT = ((4, 6, 7), (2, 4, 7), (1, 2, 5), (0, 1, 2))
PINK = ((7, 6, 7), (7, 4, 6), (5, 2, 4), (2, 0, 2))
GREY = ((6, 6, 6), (4, 4, 5), (2, 2, 3), (1, 1, 1))
BROWN = ((6, 5, 3), (5, 3, 2), (3, 2, 1), (1, 1, 0))
GREEN_SUIT = ((5, 6, 3), (3, 4, 2), (2, 3, 1), (1, 1, 0))
BLOND = ((7, 7, 3), (7, 5, 1), (5, 3, 0), (2, 1, 0))
# Suit and hat of the first character, of the second one, and of all others.
PEOPLE = {1: ((SUIT, SUIT), (BROWN, SUIT), (GREY, SUIT)), 2: ((SUIT, SUIT), (SUIT, SUIT), (GREY, NAVY)),
          3: ((PINK, BLOND), (GREY, NAVY), (NAVY, NAVY)), 4: ((SUIT, SUIT), (SUIT, SUIT), (GREEN_SUIT, GREEN_SUIT))}
SASH = {1: ((7, 7, 7), (7, 5, 0), (7, 5, 0)), 2: ((7, 7, 7), (7, 4, 1), (7, 7, 7)),
        3: ((7, 7, 7), (1, 1, 2), (7, 6, 1)), 4: ((3, 6, 7), (7, 7, 1), (7, 1, 1))}
BOOTS = {1: (NAVY, NAVY, GREY), 2: (NAVY, NAVY, GREY), 3: (PAPER, GREY, GREY), 4: (NAVY, NAVY, BROWN)}


class Palette:
    def __init__(self, first):
        self.colours = [(0, 0, 0)] * 256
        self.next = first
        self.known = {}

    def set(self, n, c):
        self.colours[n] = c

    def ramp(self, r):
        if r not in self.known:
            self.known[r] = self.next
            for c in r:
                self.colours[self.next] = c
                self.next += 1
        return self.known[r]

    def one(self, c):
        return self.ramp((c,))

    def png(self):
        out = []
        for r, g, b in self.colours:
            out += [r * 255 // 7, g * 255 // 7, b * 255 // 7]
        out[CLEAR * 3:CLEAR * 3 + 3] = [255, 0, 255]
        return out


def save(name, w, h, pixels, palette):
    path = os.path.join(ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    waiting.append((path, w, h, pixels, palette))


waiting = []        # a palette is complete only when all of its pictures are painted


def write_all():
    for path, w, h, pixels, palette in waiting:
        im = Image.new('P', (w, h))
        im.putpalette(palette.png())
        im.putdata(pixels)
        im.save(path)


def shade(get, x, y):
    """0 to 3 for a set pixel: lit at the top and the left of a shape."""
    above, left = get(x, y - 1), get(x - 1, y)
    below, right = get(x, y + 1), get(x + 1, y)
    if not above or (not left and below):
        return 0
    if not below or not right:
        return 2
    return 1


def inside(get, x, y, need):
    """A dark pixel in a shape: enough of its neighbours are set."""
    n = sum(1 for j in (-1, 0, 1) for i in (-1, 0, 1) if (i or j) and get(x + i, y + j))
    across = (get(x - 1, y) and get(x + 1, y)) or (get(x, y - 1) and get(x, y + 1))
    return n >= need or (across and n >= need - 1)


def dust(get, x, y):
    """A dot alone, as the original draws light and shade around a thing."""
    return not (get(x, y - 1) or get(x, y + 1) or get(x - 1, y) or get(x + 1, y))


def around_dust(get, x, y):
    """Nothing but such dots near it: no black edge here."""
    near = [(x + i, y + j) for j in (-1, 0, 1) for i in (-1, 0, 1) if (i or j) and get(x + i, y + j)]
    return near and all(dust(get, *p) for p in near)


def tiles(m, mem):
    """The characters, each as it looks in the first block that has it."""
    pal = Palette(10)
    pal.set(0, WALL[m])
    pal.set(1, (0, 0, 0))
    for n, c in enumerate(FLOOR[m]):
        pal.set(2 + n, c)
    for n, c in enumerate(((6, 7, 7), (3, 4, 5), (1, 2, 3))):
        pal.set(5 + n, c)
    pal.set(8, (3, 7, 2))
    pal.set(9, (1, 4, 1))
    wall = pal.one(WALL[m])
    first, second = tables.MISSIONS[m]['chars']
    count = tables.counts(m, (first, second))
    ends = {1: 0x9072, 2: 0x87EC, 3: 0x7ED0, 4: 0x820E}
    at = BLOCKS[m]
    done = {}

    def paint(set_, n, get, ox, oy):
        ink = mem[COLOURS[m] + 256 * set_ + n] & 7
        r = pal.ramp(ROOMS[m].get(ink, STONE))
        out = []
        for y in range(8):
            for x in range(8):
                X, Y = ox + x, oy + y
                if get(X, Y):
                    out.append(r + (2 if dust(get, X, Y) else shade(get, X, Y)))
                elif inside(get, X, Y, 4):
                    out.append(r + 3)
                elif around_dust(get, X, Y):
                    out.append(wall)
                else:
                    out.append(CLEAR)
        done[set_, n] = out

    for block in range((ends[m] - at) // 16):
        set_ = 1 if 0x60 <= block < 0xC0 else 0
        ch = mem[at + 16 * block:at + 16 * block + 16]
        base = second if set_ else first

        def get(x, y):
            # A shape at the edge of a block goes on in the next one.
            x, y = min(max(x, 0), 31), min(max(y, 0), 31)
            c = ch[(y >> 3) * 4 + (x >> 3)]
            return mem[base + 8 * c + (y & 7)] >> (7 - (x & 7)) & 1

        for k, c in enumerate(ch):
            if c < count[set_] and (set_, c) not in done:
                paint(set_, c, get, k % 4 * 8, k // 4 * 8)
    for set_ in (0, 1):
        base = second if set_ else first
        for n in range(count[set_]):
            if (set_, n) not in done:
                paint(set_, n, lambda x, y: 0 <= x < 8 and 0 <= y < 8
                      and mem[base + 8 * n + y] >> (7 - x) & 1, 0, 0)
        for part in range(0, count[set_], 128):
            pixels = []
            for n in range(part, min(part + 128, count[set_])):
                pixels += done[set_, n]
            save('tiles%d/set%d-%d' % (m, set_, part // 128), 8, len(pixels) // 8, pixels, pal)
    # The same colours under water, at + 64.
    assert pal.next <= 64, pal.next
    for n in range(64):
        r, g, b = pal.colours[n]
        pal.set(64 + n, (r // 3, (g + 1) // 2 + (0 if n > 1 else 1), min(7, (b + 5) // 2 + 1) if n > 1 else 2))
    return pal


def column_picture(mem, at, columns, rows):
    def get(x, y):
        if not (0 <= x < 8 * columns and 0 <= y < rows):
            return 0
        return mem[at + (x >> 3) * rows + y] >> (7 - (x & 7)) & 1
    return get


def in_frames(mem):
    """The heads and bodies that a person has. The rest are things."""
    return ({mem[0x6098 + 4 * f] for f in range(0x4A)}, {mem[0x6099 + 4 * f] for f in range(0x4A)})


# A person is painted in these indexes. Both characters have the same bodies in
# most missions, so each has its own colours for them, 64 indexes apart: the
# first one, the second one, and all others. The sprite's palette offset
# chooses. Things use the ramp of the suit.
EDGE, SKIN_AT, SUIT_AT, BOOTS_AT, HAT_AT, SASH_AT = 1, 4, 8, 12, 16, 20


def people(m, mem):
    pal = Palette(192)
    for who in range(3):
        at = 64 * who
        suit, hat = PEOPLE[m][who]
        pal.set(at + EDGE, (0, 0, 0))
        for first, r in ((SKIN_AT, SKIN), (SUIT_AT, suit), (BOOTS_AT, BOOTS[m][who]), (HAT_AT, hat)):
            for n, c in enumerate(r):
                pal.set(at + first + n, c)
        pal.set(at + SASH_AT, SASH[m][who])
    edge = EDGE
    t = tables.MISSIONS[m]
    heads, bodies = in_frames(mem)
    for n in range(t['bodies'][1]):
        get = column_picture(mem, t['bodies'][0] + 72 * n, 3, 24)
        rows = [y for y in range(24) for x in range(24) if get(x, y)]
        top, bottom = (min(rows), max(rows)) if rows else (0, 23)
        tall = bottom - top >= 20 and n in bodies
        out = {}
        for y in range(24):
            for x in range(24):
                if get(x, y):
                    s = shade(get, x, y)
                    if tall and y in (top + 11, top + 12) and s:
                        out[x, y] = SASH_AT
                    else:
                        out[x, y] = (BOOTS_AT if tall and y >= bottom - 2 else SUIT_AT) + s
                elif inside(get, x, y, 5):
                    out[x, y] = SUIT_AT + 3
                elif get(x - 1, y) or get(x + 1, y):
                    out[x, y] = edge
                else:
                    out[x, y] = CLEAR
        save('bodies%d/%02d' % (m, n), 8, 72, [out[c * 8 + x, y] for c in range(3) for y in range(24) for x in range(8)], pal)
    for n in range(t['heads'][1]):
        get = column_picture(mem, t['heads'][0] + 32 * n, 2, 16)
        rows = [y for y in range(16) for x in range(16) if get(x, y)]
        top = min(rows) if rows else 0
        out = {}
        for y in range(16):
            r = SUIT_AT if n not in heads else HAT_AT if y < top + 5 else SKIN_AT
            for x in range(16):
                if get(x, y):
                    out[x, y] = r + shade(get, x, y)
                elif inside(get, x, y, 5):
                    out[x, y] = r + 3
                elif get(x - 1, y) or get(x + 1, y):
                    out[x, y] = edge
                else:
                    out[x, y] = CLEAR
        save('heads%d/%02d' % (m, n), 8, 32, [out[c * 8 + x, y] for c in range(2) for y in range(16) for x in range(8)], pal)
    for c in range(2, 8):
        pal.ramp(ICONS[c])
    colour_at = {1: 0xA155, 2: 0x9397, 3: 0x8BB5, 4: 0x8EC7}[m]
    for n in range(1, t['items'][1]):
        get = column_picture(mem, t['items'][0] + 32 * n, 2, 16)
        # After the items of mission 2 comes the lever of a torpedo, up and down.
        r = pal.ramp(BRICK if m == 2 and n > 8 else ICONS.get(mem[colour_at + n] & 7, PAPER))
        out = {}
        for y in range(16):
            for x in range(16):
                out[x, y] = r + shade(get, x, y) if get(x, y) else r + 3 if inside(get, x, y, 5) else \
                    edge if get(x - 1, y) or get(x + 1, y) else CLEAR
        save('items%d/%02d' % (m, n), 8, 32, [out[c * 8 + x, y] for c in range(2) for y in range(16) for x in range(8)], pal)
    assert pal.next < CLEAR
    return pal


# Items show in a room, as sprites, and in the panel: the same indexes in both
# palettes. From 240 on are the colours that the program draws the panel with.
ITEMS_AT = 192
ICONS = {7: PAPER, 6: GOLD, 5: STEEL, 4: LEAF, 3: ROSE, 2: BRICK}
DRAWN = ((7, 7, 7), (4, 4, 5), (2, 7, 2), (1, 4, 1), (7, 6, 1), (7, 3, 0), (7, 1, 1), (3, 0, 0),
         (3, 6, 7), (1, 2, 5), (0, 1, 3), (1, 1, 2), (7, 5, 6), (0, 0, 0))

# The panel and the full screens: the Spectrum's hue, shaded in the same way.
PANEL = {0: PAPER, 1: NAVY, RED: ((7, 3, 2), (6, 1, 1), (3, 0, 1), (1, 0, 0)), MAGENTA: PURPLE, GREEN: LEAF,
         CYAN: STEEL, YELLOW: GOLD, WHITE: PAPER}


# Skin, where the original has only white: a box in the picture for each.
FACES = {'panel1/all': ((103, 98, 136, 123),), 'panel2/all': ((52, 110, 81, 139), (0, 170, 24, 192), (94, 168, 113, 192))}


def screen(name, data):
    pal = Palette(ITEMS_AT)
    for c in range(2, 8):
        pal.ramp(ICONS[c])
    pal.next, pal.known = 16, {}
    for c in range(1, 8):       # the two titles share one palette
        pal.ramp(PANEL[c])
    pal.set(1, (0, 0, 0))
    for n, c in enumerate(DRAWN):
        pal.set(240 + n, c)

    def cell(x, y):
        return data[6144 + (y >> 3) * 32 + (x >> 3)]

    def bit(x, y):
        return data[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1

    def hue(x, y):
        c = cell(x, y)
        return c & 7 if bit(x, y) else c >> 3 & 7

    def same(h):
        return lambda x, y: 0 <= x < 256 and 0 <= y < 192 and hue(x, y) == h

    out = []
    for y in range(192):
        for x in range(256):
            h = hue(x, y)
            if h == 0:
                # Black inside one colour is its darkest shade; else it is black.
                near = [hue(x + i, y + j) for j in (-1, 0, 1) for i in (-1, 0, 1)
                        if (i or j) and 0 <= x + i < 256 and 0 <= y + j < 192]
                best = max(set(near), key=near.count)
                other = [n for n in near if n]
                if other and len(other) >= 4:
                    best = max(set(other), key=other.count)
                    out.append(pal.ramp(PANEL[best]) + 3)
                else:
                    out.append(1)
            else:
                skin = h == WHITE and any(a <= x < c and b <= y < d for a, b, c, d in FACES.get(name, ()))
                out.append(pal.ramp(SKIN if skin else PANEL[h]) + shade(same(h), x, y))
    assert pal.next <= 128
    save(name, 256, 192, out, pal)


def main():
    todo = [int(a) for a in sys.argv[1:]] or [1, 2, 3, 4]
    disks = {1: disk.Disk(1), 2: disk.Disk(2)}
    for m in todo:
        side, file, scr = tables.FILES[m]
        mem = bytearray(65536)
        mem[0x6000:0x6000 + 40960] = disks[side].read(file)[1]
        a, b = tiles(m, mem), people(m, mem)
        screen('panel%d/all' % m, disks[side].read(scr)[1])
        print('mission', m, 'room colours', a.next, 'people colours', b.next)
    screen('title/second', disks[2].read('PLUS3SCB')[1])
    screen('loading/screen', disks[1].read('PLUS3SCR')[1])
    write_all()


if __name__ == '__main__':
    main()

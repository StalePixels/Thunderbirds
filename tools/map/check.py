#!/usr/bin/env python3
"""check.py: decodes every item of map.json, and stops at one that is outside its
file, that shares bytes with another one, or that points at something that is no
item. PNGs and texts go to build/map/items/. At the end it lists the bytes of the
disks that are in no item."""
import json
import os
import struct
import sys
import zlib

import disk

OUT = os.path.join(disk.ROOT, 'build', 'map', 'items')
DISKS = {1: disk.Disk(1), 2: disk.Disk(2)}
ITEMS = json.load(open(os.path.join(disk.ROOT, 'tools', 'map', 'map.json')))
BY_ID = {i['id']: i for i in ITEMS}


def stop(text):
    sys.exit('check.py: ' + text)


def data(item):
    out = b''
    for p in item['pieces']:
        d = DISKS[p['file']].data
        if p['offset'] + p['length'] > len(d):
            stop(item['id'] + ' is outside the file')
        out += d[p['offset']:p['offset'] + p['length']]
    return out


def png(name, w, h, bit):
    rows = b''.join(b'\0' + bytes(255 * bit(x, y) for x in range(w)) for y in range(h))

    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))
    path = os.path.join(OUT, name.replace('/', '-') + '.png')
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 0, 0, 0, 0))
                           + chunk(b'IDAT', zlib.compress(rows)) + chunk(b'IEND', b''))


def text(name, s):
    open(os.path.join(OUT, name.replace('/', '-') + '.txt'), 'w').write(s)


def picture(item, d):
    kind = item['kind']
    if kind == 'screen':
        png(item['id'], 256, 192, lambda x, y: d[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1)
    elif kind == 'bitmap':
        w, h = item['width_bytes'], item['height']
        if w * h != len(d):
            stop('%s has %d bytes, and its size needs %d' % (item['id'], len(d), w * h))
        png(item['id'], w * 8, h, lambda x, y: d[y * w + (x >> 3)] >> (7 - (x & 7)) & 1)
    else:
        c, r = item['columns'], item['rows']
        n = len(d) // (c * r)
        if n * c * r != len(d):
            stop(item['id'] + ' does not end at a picture')
        png(item['id'], c * 8, r * n, lambda x, y: d[y // r * c * r + (x >> 3) * r + y % r] >> (7 - (x & 7)) & 1)


def word(d, n):
    return d[n] | d[n + 1] << 8


def mission(n):
    """What points at what."""
    def get(name):
        return data(BY_ID['mission%d/%s' % (n, name)])

    def at(name):
        return int(BY_ID['mission%d/%s' % (n, name)]['address'], 16)
    rooms, lists, blocks = get('rooms'), get('lists'), get('blocks')
    tiles = len(get('tiles0')) // 8, len(get('tiles1')) // 8
    count = len(rooms) // 2
    after = get('frames') and data(BY_ID['mission%d/lists' % n])
    used = set()
    for r in range(count):
        a = word(rooms, 2 * r)
        size = (rooms[2 * r + 2] - rooms[2 * r] & 255) >> 1 if r + 1 < count else 0
        for i in range(a, a + 2 * size, 2):
            if i + 1 >= len(lists):
                stop('mission %d: the list of room %d leaves its item' % (n, r))
            used.add(lists[i + 1])
    for b in used:
        s = b - 0xC0 if b >= 0xC0 else b
        for c in blocks[16 * s:16 * s + 16]:
            if c >= tiles[0x60 <= b < 0xC0]:
                stop('mission %d: block %02X has character %d' % (n, b, c))
    for i, e in enumerate(get('exits')):
        if not e & 0x80 and e >= count:
            stop('mission %d: exit %d leads to room %d' % (n, i, e))
    frames, bodies, heads = get('frames'), len(get('bodies')) // 72, len(get('heads')) // 32
    table, texts, first = get('message-table'), get('messages'), at('messages')
    out = []
    for i in range(len(table) // 2):
        a = word(table, 2 * i) - first
        if not 0 <= a < len(texts):
            stop('mission %d: message %d is outside its item' % (n, i))
        out.append('%02X %s' % (i, texts[a:texts.index(0, a)].decode('latin-1')))
    text('mission%d-messages' % n, '\n'.join(out) + '\n')
    print('mission %d: %d rooms, %d blocks in use, %d bodies, %d heads, %d messages, %d frames'
          % (n, count, len(used), bodies, heads, len(out), len(frames) // 4))


def main():
    os.makedirs(OUT, exist_ok=True)
    owner = {1: {}, 2: {}}
    for item in ITEMS:
        d = data(item)
        for p in item['pieces']:
            for o in range(p['offset'], p['offset'] + p['length']):
                if o in owner[p['file']]:
                    stop('%s and %s share byte %d of file %d' % (item['id'], owner[p['file']][o], o, p['file']))
                owner[p['file']][o] = item['id']
        if item['kind'] in ('screen', 'bitmap', 'columns'):
            picture(item, d)
    for n in (1, 2, 3, 4):
        mission(n)
    for side, dsk in DISKS.items():
        in_file = {}
        for name in dsk.files:
            head, body, places = dsk.read(name)
            for i, o in enumerate(places):
                in_file[o] = name, i
        rest = {}
        for o, (name, i) in in_file.items():
            if o not in owner[side]:
                rest.setdefault(name, []).append(i)
        for name, list_ in sorted(rest.items()):
            list_.sort()
            body = dsk.read(name)[1]
            zero = sum(1 for i in list_ if body[i] == 0)
            print('side %d %s: %d bytes in no item, %d of them 0' % (side, name, len(list_), zero))
            runs = []
            for i in list_:
                if runs and runs[-1][1] == i:
                    runs[-1][1] += 1
                else:
                    runs.append([i, i + 1])
            base = 0x6000 if name.startswith('TBIRDS') else 0
            print('  ' + ' '.join('%04X+%d' % (base + a, b - a) for a, b in runs if b - a > 40))
        other = len(dsk.data) - len(in_file)
        print('side %d: %d bytes are in no file: headers, the directory and free blocks' % (side, other))
    print(len(ITEMS), 'items are right')


if __name__ == '__main__':
    main()

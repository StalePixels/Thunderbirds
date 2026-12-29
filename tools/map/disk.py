"""The files on the two disks, with the place of every byte in the .dsk.

A +3DOS disk: 40 tracks of 9 sectors of 512 bytes, one reserved track, blocks
of 1K, 64 directory entries. A file starts with a +3DOS header of 128 bytes.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NAMES = ['Thunderbirds - Side A.dsk', 'Thunderbirds - Side B.dsk']


class Disk:
    def __init__(self, number):
        """number is 1 or 2, as in game.cfg."""
        self.number = number
        self.data = open(os.path.join(ROOT, 'original', NAMES[number - 1]), 'rb').read()
        d = self.data
        self.logical = []               # offset in the .dsk of each logical byte
        at = 256
        for track in range(d[48] * d[49]):
            size = d[52 + track] * 256
            sectors, place = [], at + 256
            for n in range(d[at + 21]):
                info = d[at + 24 + 8 * n:at + 32 + 8 * n]
                length = info[6] + 256 * info[7]
                sectors.append((info[2], place, length))
                place += length
            for _, start, length in sorted(sectors):
                self.logical.extend(range(start, start + length))
            at += size
        base = 9 * 512                  # after the reserved track
        self.files = {}
        for entry in range(64):
            e = bytes(d[self.logical[base + entry * 32 + i]] for i in range(32))
            if e[0] != 0:
                continue
            name = bytes(c & 127 for c in e[1:12]).decode()
            name = (name[:8].strip() + '.' + name[8:].strip()).rstrip('.')
            extent = self.files.setdefault(name, {})
            blocks = [b for b in e[16:32] if b]
            extent[e[12]] = (blocks, e[15])
        for name, extents in self.files.items():
            places = []
            for number_ in sorted(extents):
                blocks, records = extents[number_]
                part = []
                for b in blocks:
                    part.extend(self.logical[base + b * 1024:base + (b + 1) * 1024])
                places.extend(part[:records * 128])
            self.files[name] = places

    def read(self, name):
        """(+3DOS header or None, bytes, places) of a file, without its header."""
        places = self.files[name]
        raw = bytes(self.data[p] for p in places)
        if raw[:8] == b'PLUS3DOS' and sum(raw[:127]) & 255 == raw[127]:
            size = int.from_bytes(raw[11:15], 'little')
            return raw[:128], raw[128:size], places[128:size]
        return None, raw, places


def pieces(places):
    """[(offset, length)] of a list of places."""
    out = []
    for p in places:
        if out and out[-1][0] + out[-1][1] == p:
            out[-1][1] += 1
        else:
            out.append([p, 1])
    return [tuple(x) for x in out]


if __name__ == '__main__':
    out = os.path.join(ROOT, 'build', 'map')
    os.makedirs(out, exist_ok=True)
    for n in (1, 2):
        disk = Disk(n)
        for name in disk.files:
            head, data, places = disk.read(name)
            info = '' if head is None else 'type %d length %d param1 %d/0x%04X param2 %d' % (
                head[15], head[16] + 256 * head[17], head[18] + 256 * head[19],
                head[18] + 256 * head[19], head[20] + 256 * head[21])
            print(n, name.ljust(12), len(data), info)
            open(os.path.join(out, 'side%d-%s' % (n, name)), 'wb').write(data)

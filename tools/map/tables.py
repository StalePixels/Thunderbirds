#!/usr/bin/env python3
"""tables.py: writes gfx/pictures.json from the map of the original.

Pages, all below 96: 48 to 52 the mission, 53 its screen, 54 the music, 56 to 66
the pictures of the mission, 67 to 72 its screen in colour. The four missions use
the same pages, one at a time."""
import json
import os

import disk

ROOT = disk.ROOT

# docs/map.md has these addresses.
MISSIONS = {
    1: dict(chars=(0x7072, 0x7872), bodies=(0xB125, 50), heads=(0xBF35, 25), items=(0xC255, 14)),
    2: dict(chars=(0x6F34, 0x7734), bodies=(0xA409, 41), heads=(0xAF91, 36), items=(0xB411, 11)),
    3: dict(chars=(0x6BF8, 0x7078), bodies=(0x9B89, 47), heads=(0xA8C1, 21), items=(0xAB61, 9)),
    4: dict(chars=(0x6B0E, 0x710E), bodies=(0x9F8D, 49), heads=(0xAD55, 33), items=(0xB175, 10)),
}
FILES = {1: (1, 'TBIRDS1', 'L1SCR'), 2: (1, 'TBIRDS2', 'L2SCR'),
         3: (2, 'TBIRDS3', 'L3SCR'), 4: (2, 'TBIRDS4', 'L4SCR')}


def counts(mission, chars):
    """How many characters the two sets have: to the next table."""
    first, second = chars
    ends = {1: 0x8072, 2: 0x7F34, 3: 0x7678, 4: 0x790E}
    return (second - first) // 8, (ends[mission] - second) // 8


def main():
    disks = {1: disk.Disk(1), 2: disk.Disk(2)}
    out = {'regions': [], 'groups': [], 'sets': [], 'pictures': [], 'data': []}

    def region(name, page, first, side, file):
        places = disks[side].read(file)[2]
        out['regions'].append({'name': name, 'page': page, 'first': '0x%04X' % first, 'pieces': [
            {'file': side, 'offset': o, 'length': n} for o, n in disk.pieces(places)]})

    def picture(id_, reg, address, width, height, set_, kind='bitmap'):
        out['pictures'].append({'id': id_, 'region': reg, 'address': '0x%04X' % address, 'kind': kind,
                                'width_bytes': width, 'height': height, 'sets': [set_]})

    for m, t in MISSIONS.items():
        side, file, screen = FILES[m]
        name = 'm%d' % m
        region(name, 48, 0x6000, side, file)
        region('screen%d' % m, 53, 0x4000, side, screen)
        out['groups'].append({'name': name, 'region': name, 'page': 56, 'pages': 11,
                              'pictures': ['tiles%d' % m, 'bodies%d' % m, 'heads%d' % m, 'items%d' % m]})
        out['groups'].append({'name': 'screen%d' % m, 'region': 'screen%d' % m, 'page': 67, 'pages': 6,
                              'pictures': ['panel%d' % m]})
        out['sets'] += [{'name': 'room%d' % m, 'first': 0, 'count': 128},
                        {'name': 'people%d' % m, 'first': 0, 'count': 256},
                        {'name': 'panel%d' % m, 'first': 0, 'count': 256}]
        for s, count in enumerate(counts(m, t['chars'])):
            for part in range(0, count, 128):
                picture('tiles%d/set%d-%d' % (m, s, part // 128), name, t['chars'][s] + part * 8,
                        1, 8 * min(128, count - part), 'room%d' % m)
        # Columns of 8 pixels, one under the other: 3 of 24 rows, or 2 of 16.
        for n in range(t['bodies'][1]):
            picture('bodies%d/%02d' % (m, n), name, t['bodies'][0] + 72 * n, 1, 72, 'people%d' % m)
        for n in range(t['heads'][1]):
            picture('heads%d/%02d' % (m, n), name, t['heads'][0] + 32 * n, 1, 32, 'people%d' % m)
        for n in range(1, t['items'][1]):
            picture('items%d/%02d' % (m, n), name, t['items'][0] + 32 * n, 1, 32, 'people%d' % m)
        picture('panel%d/all' % m, 'screen%d' % m, 0x4000, 32, 192, 'panel%d' % m, 'screen')
    region('music', 54, 0xC000, 1, 'MUSIC')
    out['groups'].append({'name': 'music', 'region': 'music', 'page': 55, 'pages': 0, 'pictures': []})
    region('title', 53, 0x4000, 2, 'PLUS3SCB')
    out['groups'].append({'name': 'title', 'region': 'title', 'page': 67, 'pages': 6, 'pictures': ['title']})
    out['sets'].append({'name': 'title', 'first': 0, 'count': 256})
    picture('title/second', 'title', 0x4000, 32, 192, 'title', 'screen')

    lines = ['{']
    for key in ('regions', 'groups', 'sets', 'pictures', 'data'):
        lines.append(' "%s": [' % key)
        lines += ['  ' + json.dumps(x) + ',' for x in out[key]]
        lines[-1] = lines[-1].rstrip(',')
        lines.append(' ]' + ('' if key == 'data' else ','))
    lines.append('}')
    if not out['data']:
        lines = [x for x in lines if x != ' "data": [' and x != ' ]'] + []
        lines.insert(-1, ' "data": []')
        lines = [x if x != '  ' else '' for x in lines]
    text = '\n'.join(lines) + '\n'
    json.loads(text)
    open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w').write(text)
    print(len(out['pictures']), 'pictures')


if __name__ == '__main__':
    main()

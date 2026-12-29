#!/usr/bin/env python3
"""Writes gfx/pictures.json from the original's own tables."""
import json
import os

import orig

SPRITES, PIXELS = 0x9AFA, 0x7E92
BOSS_SIZE = 0xD00


def side_b(n):
    """The offsets in side B of file n: 0 to 20 the levels, 21 to 26 the tiles,
    27 to 30 the bosses, 31 the sprites again, -1 the last picture."""
    return [o + i for _, o, size in orig.TB[n + 8] for i in range(size)][14:]


def pieces(file, places):
    out = []
    for o in places:
        if out and out[-1]['offset'] + out[-1]['length'] == o:
            out[-1]['length'] += 1
        else:
            out.append({'file': file, 'offset': o, 'length': 1})
    return out


def sprites(table):
    """(number from 1, offset, width in bytes, height, middle, foot) of each entry."""
    out = []
    for i in range(len(table) // 6):
        e = table[6 * i:6 * i + 6]
        if e[2] and e[3]:
            out.append((i + 1, e[0] | e[1] << 8, *e[2:]))
    return out


def boss_sprites(k):
    p = side_b(27 + k)
    return [s for s in sprites(bytes(orig.B[o] for o in p[BOSS_SIZE:BOSS_SIZE + 24 * 6])) if s[0] >= 20]


def build():
    t = {'regions': [], 'groups': [], 'sets': [], 'pictures': [], 'data': []}

    def region(name, page, first, file, places):
        t['regions'].append({'name': name, 'page': page, 'first': '0x%04X' % first, 'pieces': pieces(file, places)})

    def group(name, reg, page=48, pages=0, pictures=()):
        t['groups'].append({'name': name, 'region': reg, 'page': page, 'pages': pages, 'pictures': list(pictures)})

    region('program', 48, 0x6000, 1, orig.SRC[0x6000:0xB800])
    region('tables', 52, 0xC000, 1, orig.SRC[0xC000:0xFE00])
    region('sound', 54, 0xC000, 1, orig.SRC1)
    group('things', 'program', 56, 8, ['things'])
    group('tables', 'tables')
    group('sound', 'sound')
    t['sets'].append({'name': 'things', 'first': 0, 'count': 256})
    # Entry 140 is not a picture: from 140 on, a number in a list is a code.
    for n, off, w, h, _, _ in sprites(orig.MEM[SPRITES:SPRITES + 834]):
        t['pictures'].append({'id': 'things/s%03d' % n, 'region': 'program', 'address': '0x%04X' % (PIXELS + off), 'kind': 'bitmap',
                              'width_bytes': w, 'height': h, 'ink': 'black', 'sets': ['things']})
    for k in range(6):
        name = 'tiles%d' % (k + 1)
        region(name, 51, 0x6200, 2, side_b(21 + k)[:0xC00])
        group(name, name, 56, 2, [name])
        t['sets'].append({'name': name, 'first': 0, 'count': 256})
        # Row r of tile t is at 256 * r + t: 64 lines of 32 bytes.
        t['pictures'].append({'id': name + '/set', 'region': name, 'address': '0x6200', 'kind': 'bitmap',
                              'width_bytes': 32, 'height': 64, 'ink': 'black', 'sets': [name]})
    for k in range(4):
        name = 'boss%d' % (k + 1)
        region(name, 51, PIXELS, 2, side_b(27 + k)[:0xE00])
        group(name, name, 56, 4, [name])
        t['sets'].append({'name': name, 'first': 192, 'count': 64})
        for n, off, w, h, _, _ in boss_sprites(k):
            # A picture of more than 8K is in two parts: 64 lines, and the rest.
            for part, line, lines in [('', 0, h)] if w * 8 * h <= 8192 else [('', 0, 64), ('low', 64, h - 64)]:
                t['pictures'].append({'id': '%s/s%02d%s' % (name, n, part), 'region': name, 'address': '0x%04X' % (PIXELS + off + w * line),
                                      'kind': 'bitmap', 'width_bytes': w, 'height': lines, 'ink': 'black', 'sets': [name]})
    region('ending', 51, 0xD1D6, 2, side_b(-1)[:0x1200 - 14])
    group('ending', 'ending')
    for name, reg, first, last in [('hatch', 'program', 0xB14E, 0xB15A), ('spawn', 'program', 0xB244, 0xB24E), ('arena', 'program', 0xB417, 0xB427),
                                   ('sprites', 'program', SPRITES, SPRITES + 840),
                                   ('gifts', 'tables', 0xCABE, 0xCAC6), ('texts', 'tables', 0xD13A, 0xD20B),
                                   ('menu', 'tables', 0xDFBC, 0xE12C), ('font', 'tables', 0xFC00, 0xFDFE)]:
        t['data'].append({'id': name, 'region': reg, 'address': '0x%04X' % first, 'length': last - first})
    return t


if __name__ == '__main__':
    with open(os.path.join(orig.ROOT, 'gfx', 'pictures.json'), 'w') as f:
        json.dump(build(), f, indent=1)
        f.write('\n')
    print('levels in side B:', ' '.join(str(side_b(n)[0]) for n in range(21)), len(pieces(2, side_b(0))))

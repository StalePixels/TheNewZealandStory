#!/usr/bin/env python3
"""Writes tools/map/map.json: every item of the two disks, with its place."""
import json
import os

import orig
import tables

items = []


def add(name, kind, places, file=1, address=None, **more):
    it = {'id': name, 'kind': kind, 'pieces': tables.pieces(file, places)}
    if address is not None:
        it['address'] = '0x%04X' % address
    it.update(more)
    items.append(it)


def mem(name, kind, first, last, **more):
    """Bytes of the program, from first to last, at their addresses."""
    add(name, kind, orig.SRC[first:last + 1], 1, first, **more)


def bank1(name, kind, first, last, **more):
    add(name, kind, orig.SRC1[first - 0xC000:last + 1 - 0xC000], 1, first, **more)


def disk(file, data, tracks, side):
    add('disk/header%s' % side, 'disk', range(256), file)
    end = 256
    for t, sectors in tracks.items():
        first = min(o for _, o, _ in sectors)
        add('disk/track%s%d' % (side, t), 'disk', range(first - 256, first), file)
        end = max(end, max(o + n for _, o, n in sectors))
    if end < len(data):
        add('disk/end%s' % side, 'disk', range(end, len(data)), file)


disk(1, orig.A, orig.TA, 'A')
disk(2, orig.B, orig.TB, 'B')
boot = [o + i for _, o, n in orig.TA[0] for i in range(n)]
add('boot/loader', 'code', boot, note='sector 1 is the start, then the protection and the loader. The game does not need it')
add('loading/screen', 'screen', orig.SCREEN, 1, 0x4000)

for name, kind, first, last in [('player', 'code', 0xC000, 0xC479), ('periods', 'words', 0xC47A, 0xC539), ('chords', 'bytes', 0xC53A, 0xC558),
                                ('shapes', 'bytes', 0xC559, 0xC5C8), ('lists', 'code', 0xC5C9, 0xC72E), ('effects', 'effects', 0xC72F, 0xC812),
                                ('state', 'state', 0xC813, 0xC825), ('chance', 'code', 0xC826, 0xC840), ('seed', 'bytes', 0xC841, 0xC844),
                                ('tunes', 'tunes', 0xC845, 0xCF1E), ('disk', 'code', 0xCF1F, 0xCFFF)]:
    bank1('sound/' + name, kind, first, last)

for name, kind, first, last in [
        ('program/loader', 'code', 0x6000, 0x61AF), ('program/space', 'state', 0x61B0, 0x61FF), ('tiles/first', 'tiles', 0x6200, 0x6DFF),
        ('levels/first', 'state', 0x6E00, 0x7E91)]:
    mem(name, kind, first, last)
for n, off, w, h, x, y in tables.sprites(orig.MEM[tables.SPRITES:tables.SPRITES + 834]):
    a = tables.PIXELS + off
    mem('things/s%03d' % n, 'bitmap', a, a + w * h - 1, width_bytes=w, height=h, middle=x, foot=y)
mem('things/table', 'sprites', 0x9AFA, 0x9E41)
for name, kind, first, last in [
        ('rules/copied', 'code', 0x9E42, 0xA1FF), ('rules/start', 'code', 0xA200, 0xA3E8), ('rules/interrupt', 'code', 0xA3E9, 0xA4DC),
        ('rules/pass', 'code', 0xA4DD, 0xB107), ('rules/kinds', 'words', 0xB108, 0xB14D), ('rules/hatch', 'bytes', 0xB14E, 0xB159),
        ('rules/bosses', 'code', 0xB15A, 0xB243), ('rules/spawn', 'words', 0xB244, 0xB24D), ('rules/gifts', 'code', 0xB24E, 0xB416),
        ('rules/arena', 'bytes', 0xB417, 0xB426), ('rules/foes', 'code', 0xB427, 0xB7FF), ('rules/foes2', 'code', 0xB800, 0xBFFF),
        ('rules/player', 'code', 0xC000, 0xCABD), ('rules/kinds2', 'bytes', 0xCABE, 0xCAC5), ('rules/cells', 'code', 0xCAC6, 0xCEF8),
        ('lists/bar', 'bytes', 0xCEF9, 0xCF00), ('panel/air', 'bitmap', 0xCF01, 0xCF08), ('panel/life', 'bitmap', 0xCF09, 0xCF18),
        ('lists/anims', 'lists', 0xCF19, 0xD139), ('texts/game', 'texts', 0xD13A, 0xD20A), ('lists/doors', 'scripts', 0xD20B, 0xD31D),
        ('view/text', 'code', 0xD31E, 0xD655), ('menu/cheats', 'bytes', 0xD656, 0xD664), ('view/map', 'code', 0xD665, 0xDFA8),
        ('view/masks', 'bytes', 0xDFA9, 0xDFBB), ('menu/keys', 'bytes', 0xDFBC, 0xE00D), ('menu/texts', 'texts', 0xE00E, 0xE12D),
        ('rules/seeds', 'code', 0xE12E, 0xE2DC), ('program/space2', 'state', 0xE2DD, 0xFBFF), ('font/letters', 'font', 0xFC00, 0xFDFF)]:
    more = {'width_bytes': 1, 'height': last - first + 1} if kind == 'bitmap' else {}
    mem(name, kind, first, last, **more)
add('disk/fillA', 'fill', orig.REST)

for t in range(7):
    if t in orig.TB:
        add('disk/fillB%d' % t, 'fill', [o + i for _, o, n in orig.TB[t] for i in range(n)], 2)
for n, name in [(-1, 'ending/picture')] + [(k, 'levels/level%02d' % k) for k in range(21)] + [(21 + k, 'tiles/set%d' % (k + 1)) for k in range(6)] \
        + [(27 + k, 'boss%d' % (k + 1)) for k in range(4)] + [(31, 'things/again')]:
    whole = [o + i for _, o, size in orig.TB[n + 8] for i in range(size)]
    group = name.split('/')[0]
    add(name.replace('/', '/name_') if '/' in name else name + '/name', 'name', whole[:14], 2)
    p = whole[14:]
    if n < 0:
        add(name, 'packed', p[:2141], 2, 0x4000)
        used = 2141
    elif n < 21:
        add(name, 'level', p[:0x1092], 2, 0x6E00)
        used = 0x1092
    elif n < 27:
        add(name, 'tiles', p[:0xC00], 2, 0x6200)
        used = 0xC00
    elif n < 31:
        for s, off, w, h, x, y in tables.boss_sprites(n - 27):
            add('%s/s%02d' % (name, s), 'bitmap', p[off:off + w * h], 2, tables.PIXELS + off, width_bytes=w, height=h, middle=x, foot=y)
        add(name + '/table', 'sprites', p[0xD00:0xE00], 2, 0x9AFA)
        first = min(off for _, off, *_ in tables.boss_sprites(n - 27))
        last = max(off + w * h for _, off, w, h, *_ in tables.boss_sprites(n - 27))
        add(name + '/same', 'copy', p[:first], 2, tables.PIXELS, note='as things/s001 to s019')
        if last < 0xD00:
            add(name + '/left', 'bytes', p[last:0xD00], 2, note='no sprite of the table uses it')
        used = 0xE00
    else:
        add(name, 'copy', p[:0xE00], 2, tables.PIXELS, note='the first sprites and their table, for after a boss')
        used = 0xE00
    add((name if '/' in name else name + '/x').split('/')[0] + '/tail_%02d' % (n + 1), 'fill', p[used:], 2)

with open(os.path.join(orig.ROOT, 'tools', 'map', 'map.json'), 'w') as f:
    f.write('[\n' + ',\n'.join(json.dumps(i) for i in items) + '\n]\n')
print(len(items), 'items')

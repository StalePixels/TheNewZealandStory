#!/usr/bin/env python3
"""Decodes every item of tools/map/map.json and writes it to build/map. It stops at
an item outside its file, and at a pointer or a stream that leads nowhere. It lists
the bytes that are in no item, and those in two."""
import json
import os
import sys

from PIL import Image

import orig

OUT = os.path.join(orig.ROOT, 'build', 'map', 'items')
FILES = {1: orig.A, 2: orig.B}
items = json.load(open(os.path.join(orig.ROOT, 'tools', 'map', 'map.json')))
errors = []


def fail(it, text):
    errors.append('%s: %s' % (it['id'], text))


def bitmap(name, data, w, h):
    im = Image.frombytes('1', (w * 8, h), bytes(data))
    path = os.path.join(OUT, name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def level(it, d):
    w, h = d[0], d[1]
    if (w, h) not in ((64, 14), (64, 32), (64, 64), (32, 48), (34, 48)):
        fail(it, 'size %d x %d' % (w, h))
    if not d[0x1002]:
        fail(it, 'no time')
    at, starts = 0x1003, 0
    while d[at] != 0xFF:
        kind, x, y, v = d[at:at + 4]
        starts += kind == 0
        if x >= w or y > h or (kind == 0x1F and v > 0x11) or (kind != 0x1F and v > 0x22):
            fail(it, 'a thing at %04X: %s' % (0x6E00 + at, d[at:at + 4].hex(' ')))
        at += 4
        if at > len(d) - 1:
            return fail(it, 'the list of things has no end')
    if starts != 1:
        fail(it, '%d starts' % starts)


def tiles(it, d):
    bitmap(it['id'], d[:0x800], 32, 64)
    if any(v & 0xF7 not in range(0x30, 0x38) and v not in (0x38, 0xB8, 0x3B, 0x08) and v & 7 > 7 for v in d[0x800:0x900]):
        fail(it, 'a type')


def packed(it, d):
    marks, at, n = set(d[1:1 + d[0]]), 1 + d[0], 0
    out = bytearray()
    while len(out) < 6912 and at < len(d):
        v = d[at]
        at += 1
        n = 1
        if v in marks:
            n = d[at] or 256
            at += 1
        out += bytes([v]) * n
    if len(out) != 6912 or at != len(d):
        fail(it, 'ends after %d bytes at %d of %d' % (len(out), at, len(d)))
    screen(it, out)


def screen(it, d):
    if len(d) != 6912:
        return fail(it, 'not 6912 bytes')
    bitmap(it['id'], b''.join(bytes(d[((y & 0xC0) | (y & 7) << 3 | (y >> 3 & 7)) * 32:][:32]) for y in range(192)), 32, 192)


def tunes(it, d):
    def word(a):
        return d[a - 0xC845] | d[a - 0xC844] << 8
    lists = set()
    for n in range(12):
        lists |= {word(0xC845 + 7 * n + 1 + 2 * k) for k in range(3)}
    parts, size = set(), {0x84: 2, 0x88: 2, 0x89: 1}
    for a in lists:
        while True:
            v = word(a)
            if not v:
                break
            if v == 1:
                a += 3
            elif v == 2:
                parts.add(word(a + 3))
                a += 5
            else:
                parts.add(v)
                a += 2
                if d[v - 0xC845:].find(b'\x8e') == 0:
                    break
            if a > 0xCF1C or a in lists:
                break
    for a in parts:
        if not 0xC845 <= a < 0xCF1F:
            fail(it, 'a pattern at %04X' % a)
            continue
        while d[a - 0xC845] not in (0x87, 0x8E):
            a += 1 + size.get(d[a - 0xC845], 0)
            if a >= 0xCF1F:
                fail(it, 'a pattern has no end')
                break
    print('  tunes: %d lists, %d patterns' % (len(lists), len(parts)))


def effects(it, d):
    for n in range(12):
        a = d[2 * n] | d[2 * n + 1] << 8
        if not 0xC747 <= a <= 0xC812 - 16 or (a - 0xC747) % 17:
            fail(it, 'effect %d at %04X' % (n, a))


def scripts(it, d):
    for n in range(18):
        a = (d[2 * n] | d[2 * n + 1] << 8) - 0xD20B + 2
        for _ in range(40):
            v = d[a]
            if v == 0xFE:
                break
            a += 2 if v == 0xFD else 1
            if v < 0x80:
                while d[a] != 0xFF:
                    a += 1
                a += 1
        else:
            fail(it, 'door %d has no end' % n)


def main():
    used = {n: bytearray(len(f)) for n, f in FILES.items()}
    kinds = {'level': level, 'tiles': tiles, 'packed': packed, 'screen': screen, 'tunes': tunes, 'effects': effects, 'scripts': scripts}
    for it in items:
        data = bytearray()
        for p in it['pieces']:
            f = FILES[p['file']]
            if p['offset'] + p['length'] > len(f):
                fail(it, 'outside the file')
            data += f[p['offset']:p['offset'] + p['length']]
            for i in range(p['offset'], p['offset'] + p['length']):
                used[p['file']][i] += 1
        if it['kind'] == 'bitmap':
            if it['width_bytes'] * it['height'] != len(data):
                fail(it, 'size')
            bitmap(it['id'], data, it['width_bytes'], it['height'])
        elif it['kind'] == 'font':
            bitmap(it['id'], data, 1, len(data))
        elif it['kind'] == 'fill':
            if len(set(data)) > 2 and 'tail' not in it['id']:
                fail(it, 'it is not empty')
        elif it['kind'] in kinds:
            kinds[it['kind']](it, bytes(data))
    for n, u in used.items():
        for what, want in (('no item', 0), ('two items', 2)):
            at = 0
            while at < len(u):
                if (u[at] == 0) if want == 0 else u[at] >= 2:
                    end = at
                    while end < len(u) and ((u[end] == 0) if want == 0 else u[end] >= 2):
                        end += 1
                    print('  side %s %d to %d is in %s' % ('AB'[n - 1], at, end - 1, what))
                    at = end
                at += 1
    print(len(items), 'items,', len(errors), 'errors')
    for e in errors:
        print('  ' + e)
    sys.exit(bool(errors))


main()

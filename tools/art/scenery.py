#!/usr/bin/env python3
"""Draws the sceneries behind the map, one for each set of tiles, and that of the
title. They are wholly ours: this program is the drawing.

They are tiles of 8 x 8 pixels with 15 colours and one of 8 rows of colours. A
scenery has at most 176 different tiles, so its far things repeat after 160
pixels. It has less contrast than the map in front of it.

usage: scenery.py          writes data/scenery.bin, and PNGs in build/art to look at
"""
import math
import os

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PAGE, TILES = 8192, 176
W = 320


def rgb(c):
    """'735' is red 7, green 3, blue 5, of 7."""
    return tuple(int(v) for v in c)


class Scene:
    def __init__(self, rows):
        self.rows, self.h = rows, rows * 8
        self.px = [[0] * W for _ in range(self.h)]
        self.colours = [[(0, 0, 0)] * 16 for _ in range(8)]

    def row(self, n, colours):
        for i, c in enumerate(colours.split()):
            self.colours[n][i + 1] = rgb(c)

    def put(self, x, y, row, c):
        if 0 <= y < self.h:
            self.px[int(y)][int(x) % W] = row * 16 + c

    def bands(self, y0, y1, row, first, n):
        """Bands of colour, whole tiles high, so that a sky is few tiles."""
        for y in range(y0, y1):
            c = first + min(n - 1, (y - y0) * n // (y1 - y0))
            for x in range(W):
                self.put(x, y, row, c)

    def peak(self, cx, top, base, half, row, light, dark, snow=0, caps=(0, 0), period=160):
        """A mountain: a lit side, a side in the shade, and snow."""
        for y in range(top, base):
            d = y - top
            wide = d * half / (base - top)
            for x in range(-half, half + 1):
                rough = 2 * math.sin(d * .9 + cx) + 1.5 * math.sin(d * .37)
                if abs(x) > wide + .6 * math.sin(d * 1.3 + (x > 0)):
                    continue
                lit = x < rough + d * .12 * math.sin(d * .21 + cx)
                # A few folds: patches of the other side, wider further down.
                fold = d > 14 and (x + (d * 5 >> 3)) % 34 < 3 + d // 14 and (d + x) % 44 < 30
                c = light if lit != fold else dark
                if d < snow + 4 * math.sin(x * 1.1 + cx) + (3 if lit else -2):
                    c = caps[0] if lit else caps[1]
                for k in range(0, W, period):
                    self.put(cx + x + k, y, row, c)

    def hills(self, base, parts, row, c, edge, period=160, bottom=None):
        for x in range(W):
            t = 2 * math.pi * (x % period) / period
            top = int(base + sum(a * math.sin(k * t + p) for a, k, p in parts))
            for y in range(top, self.h if bottom is None else bottom):
                self.put(x, y, row, edge if y < top + 2 else c)

    def cloud(self, cx, y, size, row, light, mid):
        for bx, by, r in ((-1.5, .35, .7), (-.6, 0, 1), (.5, -.1, 1.1), (1.5, .3, .75)):
            for dy in range(int(-size * r), int(size * .5) + 1):
                for dx in range(int(-size * r), int(size * r) + 1):
                    if dx * dx + dy * dy * 1.6 < (size * r) ** 2 and by * size + dy < size * .55:
                        self.put(cx + bx * size + dx, y + by * size + dy, row, light if dy < size * .1 - dx * .2 else mid)

    def tiles(self):
        found, defs, cells = {}, [], []
        for ty in range(self.rows):
            for tx in range(W // 8):
                rows_used = {self.px[ty * 8 + y][tx * 8 + x] >> 4 for y in range(8) for x in range(8)}
                assert len(rows_used) == 1, ('two rows of colours in a tile', tx, ty, rows_used)
                t = [[self.px[ty * 8 + y][tx * 8 + x] & 15 for x in range(8)] for y in range(8)]
                for flip in range(4):
                    v = [r[::-1] if flip & 1 else r for r in (t[::-1] if flip & 2 else t)]
                    key = tuple(map(tuple, v))
                    if key in found:
                        cells.append((found[key], rows_used.pop() << 4 | (8 if flip & 1 else 0) | (4 if flip & 2 else 0)))
                        break
                else:
                    found[tuple(map(tuple, t))] = len(defs)
                    cells.append((len(defs), rows_used.pop() << 4))
                    defs.append(t)
        return defs, cells

    def data(self, name):
        defs, cells = self.tiles()
        print('%-10s %d tiles' % (name, len(defs)))
        assert len(defs) <= TILES, (name, len(defs))
        out = bytearray([self.rows]) + bytes(15)
        for c in cells:
            out += bytes(c)
        for r in self.colours:
            for c in r:
                out += nine(c)
        for t in defs:
            for r in t:
                out += bytes(r[x] << 4 | r[x + 1] for x in range(0, 8, 2))
        assert len(out) <= PAGE, (name, len(out))
        return bytes(out).ljust(PAGE, b'\0')

    def look(self, name):
        im = Image.new('RGB', (W, self.h))
        im.putdata([tuple(v * 255 // 7 for v in self.colours[p >> 4][p & 15]) for r in self.px for p in r])
        im.save(os.path.join(ROOT, 'build', 'art', 'scenery_%s.png' % name))


def nine(c):
    return bytes([c[0] << 5 | c[1] << 2 | c[2] >> 1, c[2] & 1])


def coast(rows=26, high=False):
    """1: the sea, green hills and a summer sky."""
    s = Scene(rows)
    #        sky, from high to low         clouds   far hills  near hills
    s.row(0, '257 267 367 467 467 567 667 777 677 465 365 354 253 243 142')
    o = 48 if high else 0
    s.bands(0, s.h, 0, 1, 7)
    s.bands(136 + o, s.h, 0, 2, 1)
    for cx, y, z in ((40, 38, 9), (200, 38, 9), (120, 78, 7), (280, 78, 7)):
        s.cloud(cx, y + o // 3, z, 0, 8, 9)
    s.hills(118 + o, ((7, 1, 0), (4, 3, 1)), 0, 10, 11, bottom=136 + o)
    for y in range(140 + o, 168 + o, 6):
        for x in range(0, W, 40):
            for k in range(9):
                s.put(x + k + (y * 7) % 32, y, 0, 6)
    s.hills(166 + o, ((9, 1, 2), (4, 2, 0)), 0, 13, 12)
    s.hills(186 + o, ((6, 1, 4), (3, 3, 0)), 0, 15, 14)
    return s


def springs():
    """2: a volcano and hot springs in the evening."""
    s = Scene(26)
    s.row(0, '314 424 534 644 754 765 766 545 434 323 423 655 544 433 322')
    s.bands(0, 208, 0, 1, 7)
    s.peak(80, 82, 168, 62, 0, 9, 10, 9, (12, 13))
    s.peak(140, 122, 168, 30, 0, 8, 11)
    for k in (30, 190):
        for i in range(5):
            s.cloud(k + 9 * math.sin(i * 1.2), 146 - i * 12, 4 + i * .6, 0, 12, 13)
    s.hills(158, ((5, 1, 1), (3, 4, 0)), 0, 14, 8)
    s.hills(182, ((5, 2, 1), (3, 3, 2)), 0, 15, 14)
    return s


def cave():
    """3: a cave with glow-worms."""
    s = Scene(26)
    s.row(0, '101 112 212 213 324 002 256 467 234 223')
    s.bands(0, 208, 0, 1, 1)

    def teeth(base, c, edge, spikes, up):
        for x in range(W):
            end = base + 2 * math.sin(2 * math.pi * (x % 80) / 80)
            for at, long, half in spikes:
                d = abs((x - at + 80) % 160 - 80)
                if d < half:
                    end = max(end, base + long * (1 - d / half) ** 1.7)
            for d in range(int(end)):
                s.put(x, 207 - d if up else d, 0, edge if d > end - 3 else c)

    far = ((12, 44, 10), (44, 26, 8), (70, 52, 12), (104, 30, 9), (132, 46, 11))
    near = ((0, 40, 14), (30, 20, 9), (58, 34, 12), (88, 48, 15), (118, 18, 9), (144, 26, 10))
    teeth(34, 2, 4, far, False)
    teeth(16, 3, 5, near, False)
    teeth(34, 2, 4, [((a + 40) % 160, b * .8, c) for a, b, c in far], True)
    teeth(18, 3, 5, [((a + 24) % 160, b * .7, c) for a, b, c in near], True)
    for i in range(7):
        x, y = (i * 37) % 160, 92 + (i * 17) % 28
        for k in (0, 160):
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                s.put(x + k + dx, y + dy, 0, 9)
            s.put(x + k, y, 0, 8)
    return s


def strait():
    """4: islands in the strait, and a grey morning."""
    s = Scene(26)
    s.row(0, '145 246 346 356 456 566 667 677 577 345 244 134 123 235')
    s.bands(0, 128, 0, 1, 7)
    for cx, y, z in ((60, 30, 8), (220, 30, 8), (140, 62, 6), (300, 62, 6)):
        s.cloud(cx, y, z, 0, 8, 9)
    s.peak(50, 88, 132, 46, 0, 10, 11)
    s.peak(112, 102, 132, 34, 0, 11, 12)
    s.bands(128, 208, 0, 14, 1)
    for i, y in enumerate(range(130, 208, 6)):
        for x in range(0, W, 32):
            for k in range(12 - i // 2):
                s.put(x + k + i * 13 % 32, y + (k in (0, 1)), 0, 1 if i % 2 else 2)
    return s


def glacier():
    """5: the ice of a glacier under a cold sky."""
    s = Scene(26)
    s.row(0, '013 023 124 134 235 345 456 667 456 345 244 577 356')
    s.bands(0, 208, 0, 1, 7)
    s.peak(36, 72, 168, 56, 0, 10, 4, 26, (8, 9))
    s.peak(116, 52, 168, 66, 0, 10, 4, 36, (8, 9))
    for y in range(150, 208):
        for x in range(W):
            t = 2 * math.pi * (x % 160) / 160
            top = 162 + 7 * math.sin(t) + 5 * abs(math.sin(t * 5))
            if y >= top:
                s.put(x, y, 0, 8 if y < top + 3 else 12 if (x * 2 + y) % 16 < 5 else 13)
    return s


def alps():
    """6: the high mountains at dawn."""
    s = Scene(26)
    s.row(0, '324 434 535 645 755 765 776 777 667 546 435 334 323')
    s.bands(0, 168, 0, 1, 7)
    s.peak(130, 88, 192, 58, 0, 10, 11, 32, (8, 9))
    s.peak(56, 52, 192, 78, 0, 10, 11, 50, (8, 9))
    s.hills(176, ((8, 1, 0), (4, 4, 1)), 0, 13, 12)
    return s


def build():
    out = b''
    for name, f in (('coast', coast), ('springs', springs), ('cave', cave), ('strait', strait), ('glacier', glacier), ('alps', alps),
                    ('title', lambda: coast(32, True))):
        s = f()
        s.look(name)
        out += s.data(name)
    return out


if __name__ == '__main__':
    os.makedirs(os.path.join(ROOT, 'build', 'art'), exist_ok=True)
    data = build()
    end = os.path.join(ROOT, 'data', 'ending.bin')
    data += open(end, 'rb').read() if os.path.exists(end) else bytes(PAGE)
    for n in range(4):
        with open(os.path.join(ROOT, 'data', 'scenery%d.bin' % (n + 1)), 'wb') as f:
            f.write(data[n * 2 * PAGE:(n + 1) * 2 * PAGE])

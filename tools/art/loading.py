#!/usr/bin/env python3
"""Paints the loading screen: each colour of the original becomes a row of shades,
with the light from the upper left, and the sea gets lighter towards the horizon.

usage: loading.py      writes art/loading/screen.png and build/art/loading.png
"""
from PIL import Image

from paint import ROOT, Colours, orig, save

SHADES = {              # edge in the light, body, edge in the shade, deep
    0: '122 001 001 000', 1: '347 014 003 002', 2: '744 610 500 300', 3: '747 616 505 303', 4: '574 253 142 031',
    5: '677 467 357 246', 6: '776 763 742 520', 7: '777 777 665 544'}
SEA = '136 146 247 257 357 367 467 567 577 677 777'


def main():
    s = bytes(orig.A[o] for o in orig.SCREEN)
    c = Colours(1, 4)
    for n, text in SHADES.items():
        c.add(str(n), text)
    c.step = 16
    c.add('sea', SEA)
    what = [[0] * 256 for _ in range(192)]
    for y in range(192):
        for x in range(256):
            b = s[((y & 0xC0) | (y & 7) << 3 | (y >> 3 & 7)) * 32 + x // 8] >> (7 - x % 8) & 1
            a = s[6144 + y // 8 * 32 + x // 8]
            what[y][x] = a & 7 if b else a >> 3 & 7

    def at(x, y):
        return what[min(191, max(0, y))][min(255, max(0, x))]

    out = []
    for y in range(192):
        for x in range(256):
            v = at(x, y)
            lit = at(x - 1, y) != v or at(x, y - 1) != v
            dark = at(x + 1, y) != v or at(x, y + 1) != v
            if v == 5:
                out.append(c['sea'] + min(10, y // 18) - (1 if y >= 18 and lit and not dark else 0))
            else:
                out.append(c[str(v)] + (0 if lit and not dark else 2 if dark and not lit else 1))
    save('loading/screen', 256, 192, out, c.flat())
    Image.open(ROOT + '/art/loading/screen.png').convert('RGB').resize((768, 576), 0).save(ROOT + '/build/art/loading.png')


main()

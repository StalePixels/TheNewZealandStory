#!/usr/bin/env python3
"""Paints the six sets of tiles. A tile is painted as it stands in a level: its
neighbours say where its edges are, and what of it is open air.

usage: tiles.py [SET ...]      1 to 6. Writes art/tilesN/set.png and build/art/levelNN.png
"""
import os
import sys
from concurrent.futures import ProcessPoolExecutor

import numpy as np
from PIL import Image

from paint import CLEAR, ROOT, SETS, Colours, file_b, save

# A solid material: line, edge in the light, light, body, shade, and a second body.
# What is drawn on open air (a sign, a spike): outline, light, body, shade, board.
COLOURS = [
    {'solid': '210 765 653 542 431 532', 'plank': '310 775 763 641 530 740', 'earth': '120 574 463 352 241 342', 'crate': '210 776 764 653 531 642',
     'spike': '112 777 566 455 344', 'thorn': '300 752 710 510 300', 'sign': '510 775 760 740 520', 'water': '136 247 147 467 137 257'},
    {'solid': '213 767 546 435 324 425', 'rock': '212 656 435 324 213 314', 'spike': '112 777 566 455 344', 'thorn': '300 754 720 610 400',
     'sign': '032 676 363 151 040', 'stop': '500 777 730 710 400', 'water': '136 247 147 467 137 257'},
    {'solid': '210 654 543 432 321 332', 'back': '112 435 324 213 113 214', 'spike': '112 777 566 455 344', 'thorn': '300 754 720 610 400',
     'sign': '212 777 666 455 344 777', 'neon': '300 776 730 610 400', 'drip': '247 577 367 257 146', 'spring': '247 777 467 357 146',
     'water': '136 247 147 467 137 257'},
    {'solid': '021 474 253 142 031 143', 'wood': '210 765 653 542 321 531', 'crate': '210 776 764 653 531 642', 'spike': '112 777 566 455 344',
     'sign': '200 777 766 654 432 776', 'arrow': '410 775 760 740 520', 'weed': '020 473 251 130 020', 'water': '125 236 136 357 126 246'},
    {'solid': '124 777 667 457 246 356', 'box': '112 566 345 234 123 224', 'spike': '113 777 577 467 356', 'thorn': '113 777 577 467 356',
     'earth': '210 654 432 321 210 321', 'sign': '112 777 666 455 344 777', 'water': '136 247 147 467 137 257'},
    {'solid': '211 765 644 533 322 433', 'gold': '310 776 763 641 420 742', 'ice': '124 777 667 457 246 356', 'face': '212 776 655 544 323 434',
     'spike': '112 777 566 455 344', 'thorn': '113 777 577 467 356', 'sign': '200 777 766 654 432 776', 'picture': '212 777 765 653 431 776',
     'water': '136 247 147 467 137 257'},
]

# The blocks of the original that are another material than `solid`, or another
# thing than `spike` (deadly) and `sign` (in the air).
BLOCKS = [
    {'plank': [2, 11, 32, 33, 34, 35, 36, 38], 'crate': [12, 13, 14, 39], 'earth': [0, 10], 'thorn': [3, 4, 7, 17, 18, 46, 49, 50]},
    {'rock': [0], 'thorn': [1, 11, 12, 18, 19, 21, 27, 30, 67, 68], 'stop': [104, 105]},
    {'back': [*range(61, 71), 167, 168], 'thorn': [38, 39, 98, 99, 142, 153, 169, 170], 'neon': [*range(79, 84), 87, 88, 118],
     'drip': [*range(50, 60), 115, 146, 147, 148], 'spring': [42, 43, 44, 48, 49, 172, 173]},
    {'wood': [*range(47, 93)], 'crate': [48], 'arrow': [43, 44, 45, 52, 65], 'weed': [29, 30]},
    {'box': [*range(0, 7)], 'earth': [45, 46, 47, 50, 68, 69, 70, 71, 72], 'thorn': [38, 39, 40, 41, 42, 43, 44, 48]},
    {'gold': [*range(6, 14)], 'face': [*range(14, 25), *range(59, 68)], 'ice': [*range(38, 57), 68, 69], 'thorn': [31, 32, 33, 34, 57, 58],
     'picture': [*range(70, 78)]},
]


def shift(a, dy, dx):
    return np.roll(np.roll(a, dy, 0), dx, 1)


def level_maps(n, tiles):
    """The bits, the types, the tiles and the blocks of each pixel of a level."""
    d = np.frombuffer(file_b(n), np.uint8)
    w, h = int(d[0]), int(d[1])
    blocks = d[2:2 + w * h].reshape(h, w)
    quads = tiles[0x900:0xC00].reshape(-1, 4)
    ids = quads[blocks]                             # h, w, 4
    ids = ids.reshape(h, w, 2, 2).transpose(0, 2, 1, 3).reshape(h * 2, w * 2)
    shapes = np.unpackbits(tiles[:0x800].reshape(8, 256).T.reshape(256, 8, 1), axis=2)
    bits = shapes[ids].transpose(0, 2, 1, 3).reshape(h * 16, w * 16)
    big = np.ones((8, 8), np.uint8)
    return bits, np.kron(tiles[0x800:0x900][ids] & 7, big), ids, np.repeat(np.repeat(blocks, 2, 0), 2, 1)


def open_air(bits, types, ids, blank):
    """The paper that is joined to an empty tile by paper in the air."""
    free = (bits == 0) & (types == 0) | (bits == 0) & (types == 7)
    air = free & np.kron(blank[ids], np.ones((8, 8), bool))
    while True:
        more = free & (air | shift(air, 1, 0) | shift(air, -1, 0) | shift(air, 0, 1) | shift(air, 0, -1))
        if (more == air).all():
            return air
        air = more


def paint_set(k):
    raw = np.frombuffer(file_b(21 + k)[:0xC00], np.uint8)
    c = Colours()
    for name, text in COLOURS[k].items():
        c.add(name, text)
    blank = ~raw[:0x800].reshape(8, 256).any(0) & (raw[0x800:0x900] & 7 == 0)
    material = {b: name for name, bs in BLOCKS[k].items() for b in bs}
    out = np.full((256, 8, 8), CLEAR, np.uint8)
    score = np.zeros(256, int)
    levels = []
    for n in SETS[k]:
        bits, types, ids, blocks = level_maps(n, raw)
        levels.append((n, ids))
        air = open_air(bits, types, ids, blank)
        up, left, down, right = (shift(bits, *s) for s in ((1, 0), (0, 1), (-1, 0), (0, -1)))
        yy = np.arange(bits.shape[0])[:, None] & 7
        px = np.full(bits.shape, CLEAR, np.uint8)
        mats = np.vectorize(lambda b: c.names.get(material.get(b, ''), 0))(blocks)
        mats = np.kron(mats, np.ones((8, 8), int))

        def base(default):
            return np.where(mats > 0, mats, c[default])

        # Solid: lines, and between them a face with light from the upper left.
        s = types == 1
        face = np.where((up | left) & (down | right), 3, np.where(up | left, 1, np.where(down | right, 4, np.where(yy < 4, 2, 3))))
        deep = (shift(bits, 2, 0) | shift(bits, 0, 2)) & ~(up | left | down | right) & 1
        face = np.where(deep == 1, 2, face)
        px[s] = (base('solid') + np.where(bits == 1, 0, face))[s]
        # Water: waves on blue, with a light edge on top of each.
        s = (types >= 2) & (types <= 4)
        w = c['water']
        spring = 'spring' in c.names
        wet = np.where(bits == 1, 1, np.where(down == 1, 5, np.where(up == 1, 4, 2)))
        px[s] = (w + wet)[s]
        if spring:
            s2 = types >= 3
            s2 &= types <= 4
            px[s2] = (c['spring'] + np.where(bits == 1, 2, np.where(up == 1, 1, 3)))[s2]
        # In the air: the ink has a lit and a dark side, and what it closes in is a board.
        thin = bits & (1 - (up & down & left & right))
        for t, name in ((0, 'sign'), (7, 'spike')):
            s = types == t
            b = base(name)
            ink = np.where((up == 0) | (left == 0), 1, np.where((down == 0) | (right == 0), 3, 2))
            if t == 0:
                ink = np.where((shift(bits, 1, 0) + shift(bits, -1, 0) + shift(bits, 0, 1) + shift(bits, 0, -1)) < 3, 0, ink)
            else:
                ink = np.where(yy < 3, 1, np.where(yy < 6, 2, 3))
            px[s] = np.where(bits == 1, b + ink, np.where(air, CLEAR, b + (5 if t == 0 else 4)))[s]
        # A tile gets the picture that most of its places agree on.
        cells = px.reshape(ids.shape[0], 8, ids.shape[1], 8).transpose(0, 2, 1, 3).reshape(-1, 8, 8)
        flat = ids.reshape(-1)
        for t in np.unique(flat):
            v, count = np.unique(cells[flat == t], axis=0, return_counts=True)
            if count.max() > score[t]:
                score[t], out[t] = count.max(), v[count.argmax()]
    out[blank] = CLEAR
    # The original's order: row r of tile t is at 256 * r + t.
    save('tiles%d/set' % (k + 1), 256, 64, out.transpose(1, 0, 2).reshape(-1).tolist(), c.flat())
    pal = (np.array(c.colours) * 255 // 7).astype(np.uint8)
    pal[CLEAR] = (120, 190, 230)
    for n, ids in levels:
        im = out[ids].transpose(0, 2, 1, 3).reshape(ids.shape[0] * 8, -1)
        Image.fromarray(pal[im]).save(os.path.join(ROOT, 'build', 'art', 'level%02d.png' % n))


if __name__ == '__main__':
    with ProcessPoolExecutor() as pool:
        list(pool.map(paint_set, [int(a) - 1 for a in sys.argv[1:]] or range(6)))

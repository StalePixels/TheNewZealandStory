#!/usr/bin/env python3
"""Paints the things that move, and the bosses.

A picture of the original has lines and dark areas (ink) and what is between them
(paper). Ink at an edge is the outline; ink inside a dark area gets a colour. The
paper gets the colours of its part of the body, with the light from the upper left.

A picture has one row of 16 colours: 1 outline, 2 and 4 dark areas, 5 to 7, 8 to
10 and 11 to 13 three materials from light to dark, 14 white, 15 a mark. The low
half byte 3 is transparent.

usage: things.py      writes art/things/*.png and art/bossN/*.png
"""
import os

from PIL import Image

from paint import CLEAR, ROOT, orig, rgb, save, tables

A, B, C = 5, 8, 11
#       outline, dark areas       A               B               C            white mark
ROWS = {
    'kiwi':   '011 321 532  776 763 641  764 740 520  577 357 135  777 700',
    'fur':    '101 321 532  765 643 432  653 432 321  776 754 532  777 700',
    'night':  '001 123 246  776 765 543  467 245 123  764 740 520  777 750',
    'leaf':   '010 130 252  676 463 241  765 643 432  766 733 510  777 750',
    'red':    '100 300 510  766 733 510  776 763 641  777 555 333  777 750',
    'metal':  '011 222 444  777 555 333  776 763 641  765 643 432  777 700',
    'violet': '101 213 425  757 535 313  776 754 532  577 357 135  777 750',
    'fire':   '300 510 730  777 775 762  774 750 620  762 710 400  777 777',
    'sea':    '012 125 247  677 457 235  776 763 641  766 733 510  777 700',
    'door':   '101 112 213  665 443 221  776 763 641  547 324 112  777 750',
    'snail':  '101 312 523  776 653 431  757 635 413  675 452 231  777 700',
}
ORDER = list(ROWS)                      # row 11 has the words, 12 to 15 the boss
WORDS = '100 777 777 776 775 774 763 752 741'

# Which row a sprite has, and the materials from its top to its foot: the part of
# the height where each one ends.
KINDS = [
    ([1, 2, 3, 6, 7, 16, 17, 19], 'kiwi', [(.72, A), (1, B)]),
    ([4, 5, 14, 15], 'kiwi', [(.66, A), (1, B)]),
    ([8, 9, 10, 11, 13], 'kiwi', [(.12, A), (.4, C), (.7, A), (1, B)]),
    ([12], 'kiwi', [(.35, B), (.6, A), (.85, C), (1, A)]),
    ([18], 'metal', [(.42, A), (.5, A), (.9, B), (1, C)]),
    ([20, 21, 22], 'violet', [(.34, B), (1, A)]),
    ([23, 24, 25], 'sea', [(.22, C), (.8, A), (1, B)]),
    ([*range(26, 31)], 'night', [(1, B)]),
    ([31, 32, 33], 'violet', [(1, B)]),
    ([34, 35, 36], 'fur', [(.25, B), (.55, C), (1, A)]),
    ([37], 'leaf', [(1, A)]),
    ([38, 39, 40], 'night', [(.28, B), (.5, A), (.85, B), (1, C)]),
    ([41, 42], 'red', [(1, A)]),
    ([43, 44], 'night', [(.75, A), (1, C)]),
    ([45, 46, 47, 48], 'leaf', [(.22, A), (1, B)]),
    ([49], 'leaf', [(1, A)]),
    ([50], 'red', [(1, A)]),
    ([51], 'night', [(1, B)]),
    ([52, 53], 'leaf', [(.7, A), (1, B)]),
    ([54, 55, 56, 57, 58], 'metal', [(.5, A), (1, C)]),
    ([59, 60], 'night', [(1, A)]),
    ([61, 62, 63, 64], 'fur', [(.3, B), (.52, C), (1, A)]),
    ([65, 66], 'violet', [(1, B)]),
    ([67, 68, 69, 70, 71, 72], 'snail', [(.55, B), (1, A)]),
    ([73], 'metal', [(1, A)]),
    ([74, 75, 76], 'door', [(1, C)]),
    ([77, 78, 79], 'fur', [(.45, C), (1, A)]),
    ([80, 81], 'red', [(1, B)]),
    ([82], 'fur', [(1, A)]),
    ([83], 'red', [(.75, A), (1, C)]),
    ([84, 85], 'fire', [(.4, A), (.7, B), (1, C)]),
    ([86, 95], 'kiwi', [(.45, A), (1, A)]),
    ([87, 88], 'sea', [(.78, A), (1, B)]),
    ([89, 90], 'sea', [(.8, A), (1, C)]),
    ([91], 'leaf', [(1, A)]),
    ([92, 93], 'fire', [(1, A)]),
    ([94], 'kiwi', [(.5, A), (1, A)]),
    ([96], 'sea', [(.35, A), (.75, B), (1, A)]),
    ([97], 'kiwi', [(1, A)]),
    ([98, 99], 'metal', [(1, B)]),
    ([100, 101], 'fur', [(1, B)]),
    ([102, 103, 105, 106, 107], 'red', [(1, B)]),
    ([104], 'metal', [(1, A)]),
    ([108], 'red', [(1, A)]),
    ([109, 110], 'violet', [(1, A)]),
    ([111, 112, 128], 'fire', [(1, B)]),
    ([113], 'fire', [(1, C)]),
    ([114], 'fire', [(1, B)]),
    ([115], 'kiwi', [(1, A)]),
    ([116], 'violet', [(1, A)]),
    ([117], 'red', [(1, A)]),
    ([118], 'fur', [(1, C)]),
    ([119], 'snail', [(1, B)]),
    ([120], 'red', [(.45, A), (1, C)]),
    ([121], 'red', [(1, C)]),
    ([122], 'red', [(1, A)]),
    ([123], 'night', [(.4, C), (1, B)]),
    ([124, 125], 'sea', [(1, A)]),
    ([126, 127], 'metal', [(1, A)]),
    ([129], 'leaf', [(1, A)]),
    ([130], 'sea', [(1, A)]),
    ([131, 132, 133], 'fur', [(1, C)]),
    ([134, 135], 'fire', [(1, A)]),
    ([136], 'metal', [(1, A)]),
    ([137, 138], 'red', [(.5, B), (1, A)]),
    ([139], 'door', [(1, C)]),
]

# Pictures with gaps in their outline.
SEALED = (22, 40, 71, 72, 94, 97, 119)

# The bosses: a whale, a turtle or octopus, a nest of dolls and a seal. Rows 12 to
# 15: the first is the body, the second what it throws, the third its other part.
BOSSES = [
    ['012 124 236  677 346 124  776 754 532  766 733 510  777 700', '012 125 247  777 577 357  776 763 641  766 733 510  777 700', None],
    ['010 130 252  676 453 231  776 754 532  765 643 432  777 700', '010 130 252  777 575 352  776 763 641  766 733 510  777 700', None],
    ['200 411 632  776 765 643  766 733 510  775 763 641  777 025', '200 411 632  777 755 733  776 763 641  766 733 510  777 700', None],
    ['112 223 345  677 555 333  776 754 532  766 733 510  777 100', '112 223 345  777 577 357  776 763 641  766 733 510  777 700', '112 223 345  677 555 333  776 754 532  766 733 510  777 100'],
]


def shape(data, off, w, h):
    """1 ink, 0 paper, None where the original shows what is behind: before the
    first dot of the first byte of a line, and after the last of the last byte."""
    out = []
    for y in range(h):
        row = data[off + y * w:off + y * w + w]
        bits = [b >> (7 - i) & 1 for b in row for i in range(8)]
        first = next((i for i in range(8) if bits[i]), 8)
        last = next((i for i in range(8) if bits[-1 - i]), 8)
        out.append([None if i < first or i >= 8 * w - last else b for i, b in enumerate(bits)])
    return out


def outside(s, seal=False):
    """The paper that is joined to the edge of the picture: it is not the body. The
    original has it as a box behind a leg or a wing. seal: a gap of 2 pixels in an
    outline does not let it in."""
    h, w = len(s), len(s[0])
    if seal:
        near = [[s[y][x] == 0 and any(0 <= y + b < h and 0 <= x + a < w and s[y + b][x + a] == 1 for a in (-1, 0, 1) for b in (-1, 0, 1))
                 for x in range(w)] for y in range(h)]
        far = outside([[1 if near[y][x] else s[y][x] for x in range(w)] for y in range(h)])
        return far | {(x, y) for y in range(h) for x in range(w) if near[y][x] and
                      any((x + a, y + b) in far or not (0 <= x + a < w) or not (0 <= y + b < h) or s[y + b][x + a] is None
                          for a in (-1, 0, 1) for b in (-1, 0, 1))}
    todo = [(x, y) for y in range(h) for x in range(w) if s[y][x] is None or
            (s[y][x] == 0 and (x in (0, w - 1) or y in (0, h - 1)))]
    seen = set(todo)
    while todo:
        x, y = todo.pop()
        for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= nx < w and 0 <= ny < h and (nx, ny) not in seen and s[ny][nx] == 0:
                seen.add((nx, ny))
                todo.append((nx, ny))
    return {(x, y) for x, y in seen if s[y][x] == 0}


def paint(s, row, parts, seal=False, body=()):
    h, w = len(s), len(s[0])

    def ink(x, y):
        return 0 <= x < w and 0 <= y < h and s[y][x] == 1

    def there(x, y):
        return 0 <= x < w and 0 <= y < h and s[y][x] is not None

    boxes = outside(s, seal) - set(body)
    out = []
    for y in range(h):
        base = next(m for end, m in parts if (y + 1) / h <= end + 1e-6 or end == 1)
        for x in range(w):
            v = s[y][x]
            if v is None:
                out.append(CLEAR)
            elif v == 1:
                near = sum(ink(x + dx, y + dy) for dx in (-1, 0, 1) for dy in (-1, 0, 1))
                c = 1 if near < 7 else 4 if near == 9 and not (ink(x - 2, y) and ink(x, y - 2)) else 2
                out.append(row * 16 + c)
            elif (x, y) in boxes:
                out.append(CLEAR)
            else:
                lit = ink(x, y - 1) or ink(x - 1, y)
                dark = ink(x, y + 1) or ink(x + 1, y)
                out.append(row * 16 + base + (0 if lit and not dark else 2 if dark and not lit else 1))
    return w, h, out


def under(s):
    """What is below the first and between the last ink of each line."""
    out = []
    for y, line in enumerate(s):
        ink = [x for x, v in enumerate(line) if v == 1]
        if ink:
            out += [(x, y) for x in range(ink[0], ink[-1])]
    return out


def close_body(s):
    """An outline for the round body of the doll, where the original has none."""
    body = []
    for y in range(52, len(s)):
        edge = [x for x in range(24, len(s[0])) if ((x - 30) / 30) ** 2 + ((y - 76) / 26) ** 2 < 1]
        for x in edge:
            s[y][x] = s[y][x] or 0
            body.append((x, y))
        if edge:
            s[y][edge[-1]] = 1
            if y > 98:
                for x in edge:
                    s[y][x] = 1
    return body


def colours(table, boss=None):
    pal = [(0, 0, 0)] * 256

    def put(row, text):
        c = [rgb(v) for v in text.split()]
        for i, v in zip([1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15], c):
            pal[row * 16 + i] = v

    for i, name in enumerate(ORDER):
        put(i, table[name])
    for i, v in zip([1, 4, 5, 6, 7, 8, 9, 10, 11], WORDS.split()):
        pal[11 * 16 + i] = rgb(v)
    for i, text in enumerate(BOSSES[boss] if boss is not None else []):
        if text:
            put(12 + i, text)
    pal[CLEAR] = (7, 0, 7)
    return [v * 255 // 7 for c in pal for v in c]


def main():
    mem = bytes(orig.MEM)
    flat = colours(ROWS)
    kinds = {n: (ORDER.index(row), parts) for ns, row, parts in KINDS for n in ns}
    for n, off, w, h, _, _ in tables.sprites(mem[tables.SPRITES:tables.SPRITES + 834]):
        s = shape(mem, tables.PIXELS + off, w, h)
        save('things/s%03d' % n, *paint(s, *kinds[n], seal=n in SEALED, body=under(s) if n == 97 else ()), flat)
    for k in range(4):
        data = bytes(orig.B[o] for o in tables.side_b(27 + k))
        flat = colours(ROWS, k)
        for i, (n, off, w, h, _, _) in enumerate(tables.boss_sprites(k)):
            s = shape(data, off, w, h)
            row = 12 if w > 4 and n == 20 else 12 if w > 4 else 13
            parts = [(.45, A), (1, B)] if k == 2 and n == 20 else [(1, A)]
            # The doll has no right side below its head.
            body = close_body(s) if k == 2 and n == 20 else ()
            w, h, px = paint(s, row, parts, seal=True, body=body)
            name = 'boss%d/s%02d' % (k + 1, n)
            if len(px) > 8192:
                save(name + 'low', w, h - 64, px[64 * w:], flat)
                h, px = 64, px[:64 * w]
            save(name, w, h, px, flat)


def look():
    for name, folder, per, cw, ch in (('things', ['things'], 20, 72, 52), ('bosses', ['boss1', 'boss2', 'boss3', 'boss4'], 5, 140, 110)):
        files = [os.path.join(ROOT, 'art', f, n) for f in folder for n in sorted(os.listdir(os.path.join(ROOT, 'art', f)))]
        im = Image.new('RGB', (per * cw, -(-len(files) // per) * ch), (110, 170, 215))
        for i, f in enumerate(files):
            p = Image.open(f)
            im.paste(p.convert('RGB'), (i % per * cw, i // per * ch), Image.frombytes('L', p.size, bytes(0 if v == CLEAR else 255 for v in p.tobytes())))
        im.resize((im.width * 2, im.height * 2), 0).save(os.path.join(ROOT, 'build', 'art', name + '.png'))


if __name__ == '__main__':
    main()
    look()

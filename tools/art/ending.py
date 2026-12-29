#!/usr/bin/env python3
"""Writes data/ending.bin: our colours for the last picture. For each cell of 8 x 8
pixels the ink and the paper, then a palette of 256 colours. An ink has 4 shades, and
the program takes one for every 2 lines. src/view/scene.c draws the picture.

After this, run scenery.py: it puts the file in its page.
"""
import os

from paint import ROOT, Colours

SKY = '467 567 577 677 776 775 765 754'       # 8 bands of the ground, from the top
NAVY, RED, LINE, BODY, DEEP = 'navy', 'red', 'line', 'body', 'deep'


def nine(c):
    return bytes([c[0] << 5 | c[1] << 2 | c[2] >> 1, c[2] & 1])


c = Colours(1, 8)
c.add('sky', SKY)
c.add(NAVY, '247 136 025 014')
c.add(RED, '755 733 710 500')
c.add(LINE, '100 100 210 210')
c.add(BODY, '776 765 763 752')                  # the program fills the two with it
c.add(DEEP, '610 500 400 300')
cells = bytearray()
for y in range(24):
    for x in range(32):
        ink = RED if 4 <= y < 8 else LINE if 8 <= y < 14 else DEEP if y >= 22 else NAVY
        cells += bytes([c[ink], c['sky'] + y // 3])
os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
with open(os.path.join(ROOT, 'data', 'ending.bin'), 'wb') as f:
    f.write((bytes(cells) + b''.join(nine(v) for v in c.colours)).ljust(8192, b'\0'))
print('body', c[BODY])

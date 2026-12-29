"""What the programs that paint share: palettes, PNGs, and the levels of the original."""
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import orig  # noqa: E402
import tables  # noqa: E402

CLEAR = 227


def rgb(c):
    return tuple(int(v) for v in c)


class Colours:
    """Materials, each with its own indexes in a row."""

    def __init__(self, first=1, step=8):
        self.at, self.step = first, step
        self.colours = [(0, 0, 0)] * 256
        self.names = {}
        self.colours[CLEAR] = (7, 0, 7)

    def add(self, name, text):
        self.names[name] = self.at
        for i, c in enumerate(text.split()):
            self.colours[self.at + i] = rgb(c)
        self.at += self.step

    def __getitem__(self, name):
        return self.names[name]

    def flat(self):
        return [v * 255 // 7 for c in self.colours for v in c]


def save(name, width, height, pixels, flat):
    path = os.path.join(ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (width, height))
    im.putpalette(flat)
    im.putdata(pixels)
    im.save(path)


def file_b(n):
    return bytes(orig.B[o] for o in tables.side_b(n))


SETS = [range(0, 4), range(4, 8), range(8, 12), range(12, 17), range(17, 19), range(19, 21)]

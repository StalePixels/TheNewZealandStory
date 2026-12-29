"""The original's memory as the program starts, with the file offset of every byte.

MEM is the 64K with bank 1 left out, and SRC has the offset in side A for each
address, or -1. BANK1 and SRC1 are the same for bank 1, from 0xC000.

Side A has 9 sectors of 512 bytes on track 0, then one sector of 6144 bytes on
each of the tracks 1 to 9. The bytes of the tracks 1 to 9, one after the other:
6912 of the loading screen, 4096 of bank 1, then the program from 0x6000 on, and
the last 2048 go to 0xB800. Nothing is packed.
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
SIDES = ['The New Zealand Story - Side A.dsk', 'The New Zealand Story - Side B.dsk']


def tracks(name):
    """{track: [(sector id, offset, length)]} of a disk image."""
    with open(os.path.join(ROOT, 'original', name), 'rb') as f:
        data = f.read()
    out, at = {}, 256
    for t, high in enumerate(data[0x34:0x34 + data[0x30] * data[0x31]]):
        if not high:
            continue
        head, p, sectors = data[at:at + 256], at + 256, []
        for k in range(head[21]):
            s = head[24 + 8 * k:32 + 8 * k]
            n = s[6] | s[7] << 8
            sectors.append((s[2], p, n))
            p += n
        out[t] = sorted(sectors)
        at += high * 256
    return data, out


A, TA = tracks(SIDES[0])
B, TB = tracks(SIDES[1])
STREAM = [o + i for t in range(1, 10) for _, o, n in TA[t] for i in range(n)]
SCREEN = STREAM[:6912]
SRC1 = STREAM[6912:11008]
BANK1 = bytes(A[o] for o in SRC1)
MEM, SRC = bytearray(65536), [-1] * 65536


def put(address, places):
    for a, o in enumerate(places, address):
        SRC[a], MEM[a] = o, A[o]


put(0x6000, STREAM[0x2B00:0x8300])
put(0xC000, STREAM[0x8300:0xC100])
put(0xB800, STREAM[0xC100:0xC900])
REST = STREAM[0xC900:]
START = 0xB800
os.makedirs(OUT, exist_ok=True)

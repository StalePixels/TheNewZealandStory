#!/usr/bin/env python3
"""Compares src/game/sound.c with the original's own player: every tune and effect."""
import os
import subprocess
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import orig  # noqa: E402

WORK = os.path.join(ROOT, 'build', 'test', 'sound')
os.makedirs(WORK, exist_ok=True)
with open(WORK + '/bank1.bin', 'wb') as f:
    f.write(orig.BANK1)
subprocess.run(['cc', '-DHOST', '-O2', '-Wall', '-Wno-unused', '-Wl,-w', '-I' + ROOT + '/src', '-o', WORK + '/compare', HERE + '/compare.c', ROOT + '/src/game/sound.c'], check=True)
sys.exit(subprocess.run([WORK + '/compare', WORK + '/bank1.bin'], timeout=60).returncode)

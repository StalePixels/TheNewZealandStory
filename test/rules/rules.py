#!/usr/bin/env python3
"""Compares the rules in src/rules/ with the original's own code, pass by pass.

usage: rules.py [LEVEL ...]     0 to 20. With none: all of them
It needs the original files in original/, and a C compiler. PASSES and SEEDS
make a run longer.
"""
import concurrent.futures
import os
import subprocess
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import orig  # noqa: E402

WORK = os.path.join(ROOT, 'build', 'test', 'rules')
os.makedirs(WORK, exist_ok=True)
with open(WORK + '/memory.bin', 'wb') as f:
    f.write(bytes(orig.MEM))
with open(WORK + '/files.bin', 'wb') as f:
    for n in [*range(32), -1]:          # the last one is the ending picture
        f.write(b''.join(orig.B[o:o + size] for _, o, size in orig.TB[n + 8]))
src = [os.path.join(ROOT, 'src', d, n) for d in ('rules', 'acts') for n in sorted(os.listdir(os.path.join(ROOT, 'src', d))) if n.endswith('.c') and n != 'entry.c']
subprocess.run(['cc', '-DHOST', '-O2', '-g', '-Wall', '-Wno-unused', '-Wl,-w', '-I' + ROOT + '/src', '-o', WORK + '/compare', HERE + '/compare.c', *src], check=True)
if sys.argv[1:] == ['build']:
    sys.exit()


def run(job):
    env = dict(os.environ, BOSS='1') if job[3] == 'boss' else None
    p = subprocess.run([WORK + '/compare', WORK + '/memory.bin', WORK + '/files.bin', *map(str, job[:3 if env else 4])], capture_output=True, text=True, timeout=100, env=env)
    return p.returncode, p.stdout + p.stderr


levels = [int(a) for a in sys.argv[1:]] or range(21)
passes, seeds = os.environ.get('PASSES', '3000'), int(os.environ.get('SEEDS', '2'))
jobs = [(level, s, passes, w) for level in levels for s in range(seeds) for w in ((0, 120) if s else (0,))]
jobs += [(level, s, 900, 'boss') for level in levels if level in (3, 7, 11, 20) for s in range(1, seeds + 1)]
bad = 0
with concurrent.futures.ThreadPoolExecutor(6) as pool:
    for code, text in pool.map(run, jobs):
        bad |= code != 0
        print(text.rstrip())
sys.exit(bad)

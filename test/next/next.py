#!/usr/bin/env python3
"""Runs a plan on the Next: the program starts from NextZXOS in Pinesy, and the
plan presses keys and reads its variables.  usage: next.py PLAN ...

PINESY_HARNESS is the folder of pinesy-harness, PINESY_HARNESS_IMAGES a folder
for the copies of the SD card. NZS_BUILD is `release` or `debug`."""
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
FILE = 'The New Zealand Story - Side %s.dsk'


def run(plan, seconds=90, build=None, lines='', name=None, env=None):
    """Returns the lines that the plan printed, and the folder of its files."""
    name = name or plan
    harness = os.environ.get('PINESY_HARNESS') or sys.exit('PINESY_HARNESS: the folder of pinesy-harness')
    if not os.environ.get('PINESY_HARNESS_IMAGES'):
        sys.exit('PINESY_HARNESS_IMAGES: a folder for the copies of the SD card')
    build = os.path.join(ROOT, 'build', build or os.environ.get('NZS_BUILD', 'release'))
    out = os.path.join(OUT, name)
    os.makedirs(out, exist_ok=True)
    scn = os.path.join(OUT, name + '.scn')
    with open(scn, 'w') as f:
        # `put` takes no name with a space: the Next gives the files their names.
        f.write('put %s/TheNewZealandStory.nex /nzs/TheNewZealandStory.nex\n' % build)
        for side in '' if (env or {}).get('NZS_BARE') else 'AB':
            short = os.path.join(OUT, side + '.dsk')
            if not os.path.exists(short):
                shutil.copy(os.path.join(ROOT, 'original', FILE % side), short)
            f.write('put %s /nzs/%s.dsk\n' % (short, side))
        f.write('autostart .cd "/nzs"\n')
        for side in '' if (env or {}).get('NZS_BARE') else 'AB':
            f.write('autostart MOVE "%s.dsk" TO "%s"\n' % (side, FILE % side))
        f.write('autostart .nexload TheNewZealandStory.nex\n%sseconds %d\ntimeout 600\n%s' % ('' if (env or {}).get('NZS_REAL') else 'no-network\nmame -nothrottle\n', seconds, lines))
    env = dict(os.environ, PINESY_HARNESS_PROBE=os.path.join(HERE, 'next.lua'), PINESY_HARNESS_RUNS=OUT,
               NZS_MAP=os.path.join(build, 'tmp', 'TheNewZealandStory.map'), NZS_PLAN=os.path.join(HERE, plan + '.plan.lua'), NZS_OUT=out, **(env or {}))
    r = subprocess.run([sys.executable, os.path.join(harness, 'run.py'), scn], env=env, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True)
    latest = os.path.realpath(os.path.join(OUT, name, 'latest'))
    try:
        log = open(os.path.join(latest, 'mame.log'), errors='replace').read().splitlines()
    except OSError:
        return [r.stdout[-600:]], out
    image = os.path.join(latest, 'sd.img')
    if os.path.islink(image) and os.path.exists(image):
        os.remove(os.path.realpath(image))
    said = [x[9:] for x in log if x.startswith('harness: say') or x.startswith('harness: expect')]
    return said or log[-12:], out


if __name__ == '__main__':
    good = True
    with ThreadPoolExecutor(3) as pool:
        for name, (said, out) in zip(sys.argv[1:], pool.map(run, sys.argv[1:])):
            print('==', name, '\n   ' + '\n   '.join(said))
            good &= any('END' in x for x in said) and not any('DIFFERENT' in x for x in said)
    sys.exit(not good)

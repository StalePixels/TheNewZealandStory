#!/usr/bin/env python3
"""The plan look for several places at once.  usage: looks.py LEVEL[,X,Y[,STICK[,WAIT]]] ..."""
import sys
from concurrent.futures import ThreadPoolExecutor

from next import run


def one(place):
    v = place.split(',')
    env = {k: a for k, a in zip(('NZS_LEVEL', 'NZS_X', 'NZS_Y', 'NZS_STICK', 'NZS_WAIT'), v) if a}
    return run('look', 90, name='look_' + place.replace(',', '_'), env=env)


with ThreadPoolExecutor(3) as pool:
    for place, (said, _) in zip(sys.argv[1:], pool.map(one, sys.argv[1:])):
        print(place, *said, sep='\n   ')

#!/usr/bin/env python3
"""Candidates for the screenshots.  usage: shots.py LEVEL,X,Y,STICK ..."""
import sys
from concurrent.futures import ThreadPoolExecutor

from next import run


def one(place):
    v = place.split(',')
    return run('shots', 90, name='shots_' + place.replace(',', '_'), env=dict(zip(('NZS_LEVEL', 'NZS_X', 'NZS_Y', 'NZS_STICK'), v)))


with ThreadPoolExecutor(3) as pool:
    for place, (said, _) in zip(sys.argv[1:], pool.map(one, sys.argv[1:])):
        print(place, *said, sep='\n   ')

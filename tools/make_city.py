#!/usr/bin/env python3
"""Generates the city and writes one file per district.

usage: make_city.py OUTPUT_DIR [preview.ppm]

The city is random but the seed is fixed, so every build gives the same map.
District file: "GTMP", format version, district number, then 64 chunks of 256
tiles. The layout is explained in ARCHITECTURE.md.
"""
import random
import sys
from pathlib import Path

VERSION = 1
SIZE = 256   # tiles per side
CHUNK = 16   # tiles per side
HALF = 8     # chunks per district side

(GRASS, TUFT, PAVEMENT, JUNCTION, ROAD_UP, ROAD_RIGHT, ROAD_DOWN, ROAD_LEFT,
 CROSSING_V, CROSSING_H, SAND, PARKING, WATER, TREE, FENCE, ROOF) = range(16)
VENT = ROOF + 27
BROWN, GREY, SANDY = range(3)

rng = random.Random(84)
city = [[WATER] * SIZE for _ in range(SIZE)]


def fill(x0, y0, x1, y1, tile):
    """Fills a rectangle. The far corner is included."""
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            city[y][x] = tile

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


def road_lines():
    """First tile of each two-tile-wide road, with blocks of varied size."""
    lines = [8]
    while lines[-1] < SIZE - 34:
        lines.append(lines[-1] + rng.randint(15, 24))
    return lines


def lay_roads(columns, rows):
    x0, x1 = columns[0], columns[-1] + 1
    y0, y1 = rows[0], rows[-1] + 1
    for x in columns:
        fill(x - 1, y0 - 1, x + 2, y1 + 1, PAVEMENT)
    for y in rows:
        fill(x0 - 1, y - 1, x1 + 1, y + 2, PAVEMENT)
    # Traffic drives on the right.
    for x in columns:
        fill(x, y0, x, y1, ROAD_DOWN)
        fill(x + 1, y0, x + 1, y1, ROAD_UP)
    for y in rows:
        fill(x0, y, x1, y, ROAD_LEFT)
        fill(x0, y + 1, x1, y + 1, ROAD_RIGHT)
    for x in columns:
        for y in rows:
            fill(x, y, x + 1, y + 1, JUNCTION)
            if y != rows[0]:
                fill(x, y - 1, x + 1, y - 1, CROSSING_V)
            if y != rows[-1]:
                fill(x, y + 2, x + 1, y + 2, CROSSING_V)
            if x != columns[0]:
                fill(x - 1, y, x - 1, y + 1, CROSSING_H)
            if x != columns[-1]:
                fill(x + 2, y, x + 2, y + 1, CROSSING_H)


def building(x0, y0, x1, y1, style):
    """A roof with edges. It must be at least 2x2."""
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            column = 0 if x == x0 else 2 if x == x1 else 1
            row = 0 if y == y0 else 2 if y == y1 else 1
            city[y][x] = ROOF + style * 9 + row * 3 + column
            if row == column == 1 and rng.random() < 0.12:
                city[y][x] = VENT + style


def split(start, end, smallest, largest, gap):
    """Cuts a span into random lengths with a gap between them."""
    parts = []
    while end - start + 1 >= smallest:
        length = rng.randint(smallest, largest)
        if end - start + 1 - length < smallest + gap:
            length = end - start + 1
        parts.append((start, start + length - 1))
        start += length + gap
    return parts


def meadow(x0, y0, x1, y1, trees):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            r = rng.random()
            city[y][x] = TREE if r < trees else TUFT if r < trees + 0.15 else GRASS


def downtown(x0, y0, x1, y1):
    fill(x0, y0, x1, y1, PAVEMENT)
    for bx0, bx1 in split(x0 + 1, x1 - 1, 5, 9, 1):
        for by0, by1 in split(y0 + 1, y1 - 1, 5, 9, 1):
            building(bx0, by0, bx1, by1, rng.choice((GREY, GREY, BROWN, SANDY)))


def houses(x0, y0, x1, y1):
    meadow(x0, y0, x1, y1, 0.04)
    for hx0, hx1 in split(x0 + 1, x1 - 1, 5, 7, 1):
        for hy0, hy1 in split(y0 + 1, y1 - 1, 5, 7, 1):
            building(hx0, hy0, hx0 + rng.randint(2, 3), hy0 + rng.randint(2, 3),
                     rng.choice((BROWN, BROWN, SANDY)))
            if rng.random() < 0.5:
                fill(hx0, hy1, hx1 - 2, hy1, FENCE)


def park(x0, y0, x1, y1):
    meadow(x0, y0, x1, y1, 0.12)
    cx, cy = (x0 + x1) // 2, (y0 + y1) // 2
    fill(cx - 3, cy - 3, cx + 3, cy + 3, SAND)
    fill(cx - 2, cy - 2, cx + 2, cy + 2, WATER)


def car_park(x0, y0, x1, y1):
    fill(x0, y0, x1, y1, JUNCTION)
    for y in range(y0 + 1, y1 - 1, 5):
        fill(x0 + 1, y, x1 - 1, y + 1, PARKING)


def warehouses(x0, y0, x1, y1):
    middle = (y0 + y1) // 2
    fill(x0, y0, x1, y1, PAVEMENT)
    building(x0 + 1, y0 + 1, x1 - 1, middle - 1, GREY)
    car_park(x0, middle + 1, x1, y1)


# What gets built, by quarter of the city: top left, top right, and so on.
QUARTERS = (
    (downtown, downtown, downtown, car_park, park),
    (houses, houses, houses, park),
    (warehouses, warehouses, car_park, downtown),
    (houses, downtown, park, houses, warehouses),
)

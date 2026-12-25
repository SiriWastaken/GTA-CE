#!/usr/bin/env python3
"""Generates the city and writes one file per district, and a C header that says
where things are.

usage: make_city.py OUTPUT_DIR places.h [preview.ppm]

The city is random but the seed is fixed, so every build gives the same map.
District file: "GTMP", format version, district number, then 64 chunks of 256
tiles. The layout is explained in ARCHITECTURE.md.
"""
import random
import sys
from pathlib import Path

VERSION = 2
SIZE = 256   # tiles per side
CHUNK = 16   # tiles per side
HALF = 8     # chunks per district side

(GRASS, TUFT, PAVEMENT, JUNCTION, ROAD_UP, ROAD_RIGHT, ROAD_DOWN, ROAD_LEFT,
 CROSSING_V, CROSSING_H, SAND, PARKING, SPRAY, BOMB, SELL, PHONE,
 WATER, TREE, FENCE, ROOF) = range(20)
VENT = ROOF + 27
HOSPITAL_SIGN, POLICE_SIGN = VENT + 3, VENT + 4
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


blocks = []  # (x0, y0, x1, y1) inside the pavement, by row


def build():
    columns, rows = road_lines(), road_lines()
    # Beach around everything
    fill(columns[0] - 4, rows[0] - 4, columns[-1] + 5, rows[-1] + 5, SAND)
    lay_roads(columns, rows)
    for left, right in zip(columns, columns[1:]):
        for top, bottom in zip(rows, rows[1:]):
            quarter = (left > SIZE // 2 - 10) + 2 * (top > SIZE // 2 - 10)
            rng.choice(QUARTERS[quarter])(left + 3, top + 3, right - 2, bottom - 2)
    for top, bottom in zip(rows, rows[1:]):
        for left, right in zip(columns, columns[1:]):
            blocks.append((left + 3, top + 3, right - 2, bottom - 2))


# How many there are of each kind of place, in the order of places.h
PLACES = (("SPRAY", 4), ("BOMB", 2), ("SELL", 2), ("HOSPITAL", 3), ("POLICE", 3),
          ("PHONE", 10), ("SPOT", 16))
CRATE_KINDS = ("PISTOL", "UZI", "ROCKET", "FLAME", "ARMOUR", "HEALTH", "BRIBE", "LIFE", "FRENZY")
CRATES = 36
places = {name: [] for name, count in PLACES}
crates = []


def shop(block, tile):
    """Rebuilds a block with a drive-in at its left road. Returns the drive-in."""
    x0, y0, x1, y1 = block
    middle = (y0 + y1) // 2
    downtown(x0, y0, x1, y1)
    fill(x0, middle - 2, x0 + 6, middle + 3, PAVEMENT)
    building(x0 + 2, middle - 1, x0 + 6, middle + 2, GREY)
    if tile in (HOSPITAL_SIGN, POLICE_SIGN):
        city[middle][x0 + 4] = tile
    else:
        fill(x0, middle, x0 + 1, middle + 1, tile)
    return x0, middle


def spread(kind, count, free):
    """Picks blocks far from each other and from other places of this kind."""
    chosen = []
    for _ in range(count):
        def distance(block):
            return min((abs(block[0] - b[0]) + abs(block[1] - b[1]) for b in chosen), default=0)
        candidates = rng.sample(free, min(len(free), 12))
        chosen.append(max(candidates, key=distance))
        free.remove(chosen[-1])
    return chosen


def furnish():
    """Adds the places. The first column and row of a block never hold a building,
    so things put there can always be reached from the pavement."""
    big = [b for b in blocks if b[2] - b[0] >= 13 and b[3] - b[1] >= 11 and b != START_BLOCK]
    tiles = {"SPRAY": SPRAY, "BOMB": BOMB, "SELL": SELL,
             "HOSPITAL": HOSPITAL_SIGN, "POLICE": POLICE_SIGN}
    counts = dict(PLACES)
    for kind, tile in tiles.items():
        places[kind] = [shop(block, tile) for block in spread(kind, counts[kind], big)]

    others = [b for b in blocks if b != START_BLOCK]
    phones = [START_BLOCK] + spread("PHONE", counts["PHONE"] - 1, others)
    for x0, y0, _, _ in phones:
        city[y0 + 2][x0] = PHONE
        places["PHONE"].append((x0, y0 + 2))
    for x0, _, _, y1 in spread("SPOT", counts["SPOT"], list(blocks)):
        fill(x0, y1 - 3, x0, y1 - 1, PAVEMENT)
        places["SPOT"].append((x0, y1 - 2))
    for number, (_, y0, x1, y1) in enumerate(spread("CRATE", CRATES, list(blocks))):
        y = rng.randint(y0, y1)
        if city[y][x1] >= WATER:
            city[y][x1] = PAVEMENT
        crates.append((x1, y, CRATE_KINDS[number % len(CRATE_KINDS)]))


def header():
    lines = ["/* Written by tools/make_city.py */", "#pragma once", "#include <stdint.h>", "",
             "typedef struct { uint8_t x, y; } place_t; /* tile */",
             "typedef struct { uint8_t x, y, kind; } crate_place_t;", ""]
    first = 0
    for kind, count in PLACES:
        assert len(places[kind]) == count
        lines += [f"#define {kind}S {count}", f"#define FIRST_{kind} {first}"]
        first += count
    lines += [f"#define PLACES {first}", f"#define CRATES {CRATES}", "",
              "enum { " + ", ".join("CRATE_" + k for k in CRATE_KINDS) + ", CRATE_KINDS };", "",
              "static const place_t places[PLACES] = {"]
    lines += [f"    {{ {x}, {y} }}, /* {kind} */" for kind, _ in PLACES for x, y in places[kind]]
    lines += ["};", "static const crate_place_t crate_places[CRATES] = {"]
    lines += [f"    {{ {x}, {y}, CRATE_{kind} }}," for x, y, kind in crates]
    return "\n".join(lines + ["};", ""])


def district(number):
    data = bytearray(b"GTMP") + bytes((VERSION, number))
    left, top = number % 2 * HALF * CHUNK, number // 2 * HALF * CHUNK
    for chunk in range(HALF * HALF):
        x0 = left + chunk % HALF * CHUNK
        y0 = top + chunk // HALF * CHUNK
        for y in range(y0, y0 + CHUNK):
            data += bytes(city[y][x0:x0 + CHUNK])
    return data


def preview(path):
    """One pixel per tile, for looking at the layout."""
    colors = [(74, 140, 66), (90, 155, 74), (165, 165, 156)] + [(74, 74, 82)] * 7 + [
        (222, 197, 140), (99, 99, 115), (0, 255, 0), (255, 0, 0), (255, 255, 0),
        (255, 0, 255), (41, 99, 165), (33, 82, 33), (132, 90, 57)]
    colors += [(148, 82, 66)] * 9 + [(115, 123, 140)] * 9 + [(206, 181, 140)] * 9
    colors += [(30, 30, 30)] * 3 + [(255, 255, 255), (0, 0, 255)]
    pixels = b"".join(bytes(colors[t]) for row in city for t in row)
    Path(path).write_bytes(b"P6 %d %d 255\n" % (SIZE, SIZE) + pixels)


build()
START_BLOCK = next(b for b in blocks if b[0] >= 104 and b[1] <= 118 <= b[3])
rng = random.Random(85)  # so that changing the places does not change the city
furnish()
out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
for number in range(4):
    (out / f"GTAMAP{number}.bin").write_bytes(district(number))
Path(sys.argv[2]).write_text(header())
if len(sys.argv) > 3:
    preview(sys.argv[3])

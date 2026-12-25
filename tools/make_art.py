#!/usr/bin/env python3
"""Draws src/gfx/tileset.png and src/gfx/player.png. All art here is original.

Overwrites both files, so change the art here and not in an image editor.
"""
import math
import random
import struct
import zlib
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "src" / "gfx"
SIZE = 16
CLEAR = (255, 0, 255)  # palette index 0 in convimg.yaml


def save_sheet(name, tiles, columns):
    rows = math.ceil(len(tiles) / columns)
    raw = bytearray()
    for y in range(rows * SIZE):
        raw.append(0)
        for x in range(columns * SIZE):
            tile = tiles[y // SIZE * columns + x // SIZE]
            raw += bytes(tile[y % SIZE][x % SIZE])

    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))

    header = struct.pack(">IIBBBBB", columns * SIZE, rows * SIZE, 8, 2, 0, 0, 0)
    (OUT / name).write_bytes(
        b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
        + chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))


def tile(color):
    return [[color(x, y) for x in range(SIZE)] for y in range(SIZE)]


def speckle(seed, base, other, count):
    rng = random.Random(seed)
    spots = {(rng.randrange(SIZE), rng.randrange(SIZE)) for _ in range(count)}
    return tile(lambda x, y: other if (x, y) in spots else base)


GRASS, GRASS_DARK, GRASS_LIGHT = (74, 140, 66), (58, 115, 58), (99, 165, 82)
ROAD, ROAD_DARK = (74, 74, 82), (66, 66, 74)
PAVE, PAVE_LINE = (165, 165, 156), (140, 140, 132)
YELLOW, WHITE = (230, 189, 66), (222, 222, 222)
WATER, WATER_LIGHT = (41, 99, 165), (74, 140, 197)
SAND, SAND_DARK = (222, 197, 140), (197, 173, 115)


def over(base, paint):
    """Copies a tile, replacing pixels where paint(x, y) gives a colour."""
    return tile(lambda x, y: paint(x, y) or base[y][x])


grass = speckle(1, GRASS, GRASS_DARK, 14)
road = speckle(2, ROAD, ROAD_DARK, 18)
sand = speckle(3, SAND, SAND_DARK, 16)


def tuft(x, y):
    if (x, y) in {(3, 5), (4, 4), (4, 5), (5, 3), (10, 11), (11, 10), (11, 11), (12, 9)}:
        return GRASS_LIGHT


def tree(x, y):
    r = math.hypot(x - 7.5, y - 7.5)
    if r > 7.6:
        return None
    if r > 6.6:
        return (33, 66, 33)
    return GRASS_LIGHT if math.hypot(x - 5, y - 5) < 2.6 else (49, 107, 49)


def fence(x, y):
    if y in (6, 9) or x % 8 in (3, 4) and 4 <= y <= 11:
        return (132, 90, 57)


def wave(x, y):
    return WATER_LIGHT if (y % 8 == 3 and x % 8 in (1, 2, 3)) or \
        (y % 8 == 7 and x % 8 in (5, 6, 7)) else WATER


def roof(col, row, base, edge, light):
    """One piece of a 3x3 roof: col and row are 0, 1 or 2."""
    def color(x, y):
        dist = min(x if col == 0 else 99, 15 - x if col == 2 else 99,
                   y if row == 0 else 99, 15 - y if row == 2 else 99)
        if dist == 0:
            return (33, 33, 41)
        if dist < 3:
            return edge
        return light if (x + y * 5) % 23 == 0 else base
    return tile(color)


def vent(x, y):
    if 4 <= x <= 11 and 4 <= y <= 11:
        if x in (4, 11) or y in (4, 11):
            return (49, 49, 57)
        return (148, 148, 156) if y % 2 else (99, 99, 107)


BROWN = ((148, 82, 66), (107, 57, 49), (165, 99, 82))
GREY = ((115, 123, 140), (82, 90, 107), (132, 140, 156))
SANDY = ((206, 181, 140), (165, 140, 99), (222, 197, 165))
roofs = [[roof(c, r, *colors) for r in range(3) for c in range(3)]
         for colors in (BROWN, GREY, SANDY)]


def dash_right(x, y):
    return YELLOW if x >= 14 and 4 <= y < 12 else None


def dash_bottom(x, y):
    return YELLOW if y >= 14 and 4 <= x < 12 else None


# The order must match the tile enum in src/world.h.
tiles = [
    grass,
    over(grass, tuft),
    tile(lambda x, y: PAVE_LINE if x == 15 or y == 15 else PAVE),
    road,                      # junction
    road,                      # lane going up, right of the dashes
    road,                      # lane going right, below the dashes
    over(road, dash_right),    # lane going down
    over(road, dash_bottom),   # lane going left
    over(road, lambda x, y: WHITE if x % 8 in (2, 3, 4, 5) else None),
    over(road, lambda x, y: WHITE if y % 8 in (2, 3, 4, 5) else None),
    sand,
    over(road, lambda x, y: WHITE if x == 0 else None),
    tile(wave),
    over(grass, tree),
    over(grass, fence),
    *roofs[0],
    *roofs[1],
    *roofs[2],
    *[over(r[4], vent) for r in roofs],
]
save_sheet("tileset.png", tiles, 1)


def person(heading, frame):
    """A walker seen from above. Heading 0 is up and each step is 45 degrees
    clockwise. Frame 0 stands, 1 and 2 are the two halves of a stride."""
    angle = math.radians(heading * 45)
    stride = (0, 2.5, -2.5)[frame]

    def color(px, py):
        dx, dy = px - 7.5, py - 7.5
        x = dx * math.cos(angle) + dy * math.sin(angle)
        y = -dx * math.sin(angle) + dy * math.cos(angle)
        if math.hypot(x, y) < 2.8:
            return (90, 57, 33) if y > -1.4 else (222, 165, 123)
        body = math.hypot(x / 5.4, y / 2.8)
        if body < 1:
            return (198, 57, 49)
        side = 1 if x > 0 else -1
        if math.hypot(x - side * 4.8, y - side * stride) < 1.6:
            return (222, 165, 123)
        if abs(x - side * 2) < 1.4 and abs(y + side * stride) < 3.4 and frame:
            return (49, 57, 90)
        if body < 1.25:
            return (90, 24, 24)
        return CLEAR
    return tile(color)


save_sheet("player.png", [person(h, f) for h in range(8) for f in range(3)], 3)

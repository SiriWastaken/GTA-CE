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

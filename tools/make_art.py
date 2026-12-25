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

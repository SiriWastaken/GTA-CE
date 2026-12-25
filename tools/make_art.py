#!/usr/bin/env python3
"""Draws the PNGs in src/gfx. All art here is original.

Overwrites them, so change the art here and not in an image editor.
"""
import math
import random
import struct
import zlib
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "src" / "gfx"
SIZE = 16
CLEAR = (255, 0, 255)  # palette index 0 in convimg.yaml


def save_strip(name, tiles):
    """Writes square tiles below each other."""
    size = len(tiles[0])
    raw = bytearray()
    for row in (row for tile in tiles for row in tile):
        raw.append(0)
        for color in row:
            raw += bytes(color)

    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))

    header = struct.pack(">IIBBBBB", size, size * len(tiles), 8, 2, 0, 0, 0)
    (OUT / name).write_bytes(
        b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
        + chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))


def tile(color, size=SIZE):
    return [[color(x, y) for x in range(size)] for y in range(size)]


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


def icon(rows):
    """Pixels marked # of an 8x8 picture in the middle of a tile."""
    return {(x + 4, y + 4) for y, row in enumerate(rows) for x, c in enumerate(row) if c == "#"}


SPRAY_ICON = icon(("..##....", "...#.#.#", ".####...", ".####..#",
                   ".####...", ".####...", ".####...", ".####..."))
BOMB_ICON = icon((".....##.", "....#...", "..####..", ".######.",
                  ".######.", ".######.", ".######.", "..####.."))
CASH_ICON = icon(("...##...", ".######.", ".#.##...", ".######.",
                  "...##.#.", ".######.", "...##...", "........"))
CROSS_ICON = icon(("...##...", "...##...", "...##...", "########",
                   "########", "...##...", "...##...", "...##..."))
STAR_ICON = icon(("...##...", "...##...", "########", ".######.",
                  "..####..", ".######.", ".##..##.", "........"))


def pad(color, picture):
    """A shop's parking spot. Drive onto it to use the shop."""
    return over(road, lambda x, y: color if (x, y) in picture
                or min(x, y, 15 - x, 15 - y) == 1 else None)


def phone(x, y):
    if 3 <= x <= 12 and 3 <= y <= 12:
        if x in (3, 12) or y in (3, 12):
            return (33, 57, 123)
        return (222, 239, 247) if (x + y) % 7 < 2 else (90, 156, 206)
    return PAVE_LINE if x == 15 or y == 15 else PAVE


def sign(base, color, picture):
    return lambda x, y: color if (x, y) in picture else base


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
    pad((66, 206, 99), SPRAY_ICON),
    pad((239, 82, 57), BOMB_ICON),
    pad((239, 189, 41), CASH_ICON),
    tile(phone),
    tile(wave),
    over(grass, tree),
    over(grass, fence),
    *roofs[0],
    *roofs[1],
    *roofs[2],
    *[over(r[4], vent) for r in roofs],
    tile(sign((222, 222, 230), (206, 33, 41), CROSS_ICON)),
    tile(sign((41, 66, 148), (239, 231, 206), STAR_ICON)),
]
save_strip("tileset.png", tiles)


# sprites.c looks for these two to make the other shirts.
SHIRT, SHIRT_DARK = (198, 57, 49), (90, 24, 24)
SKIN, HAIR, TROUSERS = (222, 165, 123), (90, 57, 33), (49, 57, 90)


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
            return HAIR if y > -1.4 else SKIN
        body = math.hypot(x / 5.4, y / 2.8)
        if body < 1:
            return SHIRT
        side = 1 if x > 0 else -1
        if math.hypot(x - side * 4.8, y - side * stride) < 1.6:
            return SKIN
        if abs(x - side * 2) < 1.4 and abs(y + side * stride) < 3.4 and frame:
            return TROUSERS
        if body < 1.25:
            return SHIRT_DARK
        return CLEAR
    return tile(color)


def person_down(x, y):
    """Lying on the ground, head at the top left."""
    along, across = (x + y) / 1.41 - 10.6, (x - y) / 1.41
    if math.hypot(along + 5.8, across) < 2.4:
        return HAIR if along < -5.4 else SKIN
    if -4 < along < 1.5:
        if abs(across) < 2.6:
            return SHIRT
        if abs(across) < 5.5 and -3.4 < along < -1:
            return SKIN if abs(across) > 4 else SHIRT_DARK
    if 1.5 <= along < 7.5 and 0.4 < abs(across) < 2.8:
        return TROUSERS
    return CLEAR


save_strip("person.png", [person(h, f) for h in range(2) for f in range(3)] + [tile(person_down)])


CAR_SIZE = 26
# sprites.c looks for these three to make the other colours.
PAINT, PAINT_DARK, PAINT_LIGHT = (49, 82, 181), (33, 57, 123), (90, 123, 214)
GLASS = (24, 33, 49)
SEDAN, SPORTS, VAN = range(3)


def car(shape, heading):
    """A car seen from above. Heading 0 is up, 16 headings clockwise."""
    angle = math.radians(heading * 22.5)
    middle = (CAR_SIZE - 1) / 2
    wide, long = ((6, 11), (5.6, 10.5), (6.6, 11.6))[shape]

    def color(px, py):
        dx, dy = px - middle, py - middle
        x = abs(dx * math.cos(angle) + dy * math.sin(angle))
        y = -dx * math.sin(angle) + dy * math.cos(angle)
        corner = (1.4, 2.6, 0.6)[shape]
        if x > wide or abs(y) > long or x > wide - corner and abs(y) > long - corner:
            return CLEAR
        if y < -long + 1.4 and x > wide - 3.2:
            return (255, 239, 165)              # headlights
        if y > long - 1.4 and x > wide - 3.2:
            return (206, 33, 33)                # tail lights
        if x > wide - 1 or abs(y) > long - 1:
            return PAINT_DARK
        if shape == VAN:
            if -9 < y < -6:
                return GLASS
            if y > -5 and (x > 4.4 or y < -4 or int(y + 20) % 5 == 0):
                return PAINT_DARK               # ribs on the roof
            return PAINT_LIGHT if y > -5 else PAINT
        if shape == SPORTS:
            if -3.5 < y < -0.5 or 4 < y < 5.5:
                return GLASS
            if 7.4 < y < 8.8:
                return PAINT_DARK               # spoiler
            return PAINT_LIGHT if 1 < x < 2.4 else PAINT
        if -5.5 < y < -2.5 or 5 < y < 7:
            return GLASS
        if -2.5 <= y <= 5:
            return PAINT if x < 3.8 else GLASS
        return PAINT_LIGHT if x < 1 and y < 0 else PAINT
    return tile(color, CAR_SIZE)


# The other headings are quarter turns of these. sprites.c makes them.
save_strip("car.png", [car(s, h) for s in (SEDAN, SPORTS, VAN) for h in range(4)])


# In the order of CRATE_KINDS in make_city.py
CRATE_ICONS = (
    ("........", "#######.", "########", "..##....", ".##.....", ".##....."),   # pistol
    ("########", "#######.", ".##.##..", ".##.##..", "....##..", "....##.."),   # uzi
    ("......##", ".....###", "#..###..", ".###....", "..##....", ".#..#..."),   # rocket
    ("...#....", "..##..#.", ".####.#.", ".#######", ".###.##.", "..###..."),   # flame
    ("##....##", "########", ".######.", ".######.", ".######.", ".######."),   # armour
    ("...##...", "...##...", ".######.", ".######.", "...##...", "...##..."),   # health
    ("########", "#..##..#", "#.####.#", "#.####.#", "#..##..#", "########"),   # bribe
    (".##.##..", "#######.", "#######.", ".#####..", "..###...", "...#...."),   # life
    (".######.", "#..##..#", "#..##..#", "########", ".######.", ".#.##.#."),   # frenzy
)
CRATE_COLORS = ((222, 222, 230), (222, 222, 230), (247, 132, 24), (247, 132, 24), (57, 107, 206),
                (239, 99, 90), (82, 148, 99), (239, 99, 90), (255, 255, 255))


def crate(number):
    def color(x, y):
        edge = min(x, y, 11 - x, 11 - y)
        if edge == 0:
            return (66, 41, 24)
        if edge == 1 and not 2 <= y <= 9:
            return (148, 99, 57)
        if 3 <= y <= 8 and 2 <= x <= 9 and CRATE_ICONS[number][y - 3][x - 2] == "#":
            return CRATE_COLORS[number]
        return (24, 24, 24) if edge > 1 else (148, 99, 57)
    return tile(color, 12)


save_strip("crate.png", [crate(n) for n in range(len(CRATE_ICONS))])

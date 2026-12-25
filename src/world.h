#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>
#include <stdint.h>

/* The order must match tools/make_art.py. */
enum {
    TILE_GRASS,
    TILE_GRASS_TUFT,
    TILE_PAVEMENT,
    TILE_ROAD,
    TILE_ROAD_DASH_V,
    TILE_ROAD_DASH_H,
    TILE_CROSSING_V,
    TILE_CROSSING_H,
    TILE_WATER,
    TILE_SAND,
    TILE_TREE,
    TILE_FENCE,
    TILE_ROOF, /* two 3x3 roofs, then one vent for each */
    TILE_COUNT = TILE_ROOF + 20
};

#define TILE_FLAG_SOLID 1

uint8_t *world_map(void);
uint8_t world_tile_flags(uint8_t tile);

/* Tests a square of side 2 * half around a pixel. Outside the map is solid. */
bool world_blocked(int x, int y, int half);

#endif

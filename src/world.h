#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>
#include <stdint.h>

/* The order must match tools/make_art.py and tools/make_city.py. */
enum {
    TILE_GRASS,
    TILE_GRASS_TUFT,
    TILE_PAVEMENT,
    TILE_JUNCTION, /* also plain tarmac in car parks */
    TILE_ROAD_UP,
    TILE_ROAD_RIGHT,
    TILE_ROAD_DOWN,
    TILE_ROAD_LEFT,
    TILE_CROSSING_V, /* on a vertical road */
    TILE_CROSSING_H,
    TILE_SAND,
    TILE_PARKING,
    TILE_SPRAY_SHOP, /* three kinds of shop that you drive onto */
    TILE_BOMB_SHOP,
    TILE_SELL_SHOP,
    TILE_PHONE,
    TILE_WATER, /* this and everything after it is solid */
    TILE_TREE,
    TILE_FENCE,
    TILE_ROOF, /* three 3x3 roofs, then one vent for each */
    TILE_HOSPITAL_SIGN = TILE_ROOF + 30,
    TILE_POLICE_SIGN,
    TILE_COUNT
};

static inline bool tile_solid(uint8_t tile)
{
    return tile >= TILE_WATER;
}

void world_init(void);

/* Keeps the 3x3 chunks around a world position loaded. Returns how many had to
 * be loaded. */
uint8_t world_center(int x, int y);

/* The rest work in pixels, and only near the last world_center position.
 * Anything not loaded or off the map reads as water. */
uint8_t world_tile_at(int x, int y);

/* Tests a square of side 2 * half around a pixel. */
bool world_blocked(int x, int y, uint8_t half);

/* Copies count tile numbers going right from a tile position. */
void world_copy_row(uint8_t tile_x, uint8_t tile_y, uint8_t count, uint8_t *dst);

#endif

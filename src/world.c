#include "world.h"

#include "config.h"

extern unsigned char map_tiles[]; /* made from assets/maps/test.csv */

uint8_t *world_map(void)
{
    return map_tiles;
}

uint8_t world_tile_flags(uint8_t tile)
{
    return tile == TILE_WATER || tile >= TILE_TREE ? TILE_FLAG_SOLID : 0;
}

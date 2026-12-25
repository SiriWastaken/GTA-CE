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

static bool solid_at(int x, int y)
{
    if (x < 0 || y < 0 || x >= MAP_WIDTH_PIXELS || y >= MAP_HEIGHT_PIXELS) {
        return true;
    }
    uint8_t tile = map_tiles[y / TILE_SIZE * MAP_WIDTH + x / TILE_SIZE];
    return world_tile_flags(tile) & TILE_FLAG_SOLID;
}

/* Only corners are tested, so 2 * half must not exceed TILE_SIZE. */
bool world_blocked(int x, int y, int half)
{
    int left = x - half, right = x + half - 1;
    int top = y - half, bottom = y + half - 1;

    return solid_at(left, top) || solid_at(right, top) ||
           solid_at(left, bottom) || solid_at(right, bottom);
}

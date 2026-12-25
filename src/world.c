#include "world.h"

#include <string.h>

#include "config.h"
#include "storage.h"

/* A 4x4 window onto the world. A chunk always goes in the slot given by the low
 * two bits of its coordinates, so no 3x3 square of chunks can clash and finding
 * one needs no search. */
#define SLOTS 16
#define SLOT(cx, cy) (((cy) & 3) << 2 | ((cx) & 3))
#define CHUNK_ID(cx, cy) ((uint8_t)((cy) << 4 | (cx)))

static uint8_t chunks[SLOTS][CHUNK_BYTES];
static uint8_t chunk_ids[SLOTS];
static uint8_t center_id;

void world_init(void)
{
    /* Mark every slot empty with the ID of a chunk that belongs to another. */
    memset(chunk_ids, CHUNK_ID(0, 0), SLOTS);
    chunk_ids[SLOT(0, 0)] = CHUNK_ID(1, 0);
    center_id = CHUNK_ID(0, 0);
}

uint8_t world_center(int x, int y)
{
    uint8_t cx = (unsigned)x >> 16, cy = (unsigned)y >> 16;
    uint8_t loaded = 0;

    if (CHUNK_ID(cx, cy) == center_id && chunk_ids[SLOT(cx, cy)] == center_id) {
        return 0;
    }
    center_id = CHUNK_ID(cx, cy);

    for (uint8_t ny = cy ? cy - 1 : 0; ny <= cy + 1 && ny < WORLD_CHUNKS; ny++) {
        for (uint8_t nx = cx ? cx - 1 : 0; nx <= cx + 1 && nx < WORLD_CHUNKS; nx++) {
            uint8_t slot = SLOT(nx, ny);
            if (chunk_ids[slot] != CHUNK_ID(nx, ny)) {
                storage_read_chunk(nx, ny, chunks[slot]);
                chunk_ids[slot] = CHUNK_ID(nx, ny);
                loaded++;
            }
        }
    }
    return loaded;
}

uint8_t world_tile_at(int x, int y)
{
    if ((unsigned)x >= WORLD_PIXELS || (unsigned)y >= WORLD_PIXELS) {
        return TILE_WATER;
    }
    uint8_t cx = (unsigned)x >> 8, cy = (unsigned)y >> 8;
    uint8_t slot = SLOT(cx, cy);
    if (chunk_ids[slot] != CHUNK_ID(cx, cy)) {
        return TILE_WATER;
    }
    return chunks[slot][((uint8_t)y & 0xF0) | (uint8_t)x >> 4];
}

/* Only corners are tested, so 2 * half must not exceed TILE_SIZE. */
bool world_blocked(int x, int y, uint8_t half)
{
    int left = x - half, right = x + half - 1;
    int top = y - half, bottom = y + half - 1;

    return tile_solid(world_tile_at(left, top)) || tile_solid(world_tile_at(right, top)) ||
           tile_solid(world_tile_at(left, bottom)) || tile_solid(world_tile_at(right, bottom));
}

void world_copy_row(uint8_t tile_x, uint8_t tile_y, uint8_t count, uint8_t *dst)
{
    uint8_t cx = tile_x / CHUNK_TILES, cy = tile_y / CHUNK_TILES;
    uint8_t from = tile_x % CHUNK_TILES;
    uint8_t row = tile_y % CHUNK_TILES * CHUNK_TILES;

    while (count) {
        uint8_t n = CHUNK_TILES - from;
        if (n > count) {
            n = count;
        }
        uint8_t slot = SLOT(cx, cy);
        if (cx < WORLD_CHUNKS && chunk_ids[slot] == CHUNK_ID(cx, cy)) {
            memcpy(dst, &chunks[slot][row + from], n);
        } else {
            memset(dst, TILE_WATER, n);
        }
        dst += n;
        count -= n;
        from = 0;
        cx++;
    }
}

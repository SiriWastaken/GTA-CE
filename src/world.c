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

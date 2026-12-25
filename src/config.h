#ifndef CONFIG_H
#define CONFIG_H

/* World positions are in 1/256 pixel. The world is 16 chunks of 16 tiles of 16
 * pixels, so bits 16 to 19 of a position are the chunk, 12 to 15 the tile inside
 * it and 8 to 11 the pixel inside that. */
#define UNITS_PER_PIXEL 256
#define TILE_SIZE 16
#define CHUNK_TILES 16
#define WORLD_CHUNKS 16
#define WORLD_PIXELS (WORLD_CHUNKS * CHUNK_TILES * TILE_SIZE)

#define TILE_UNITS (TILE_SIZE * UNITS_PER_PIXEL)

/* Position of the centre of a tile */
#define TILE_CENTER(tile) ((tile) * TILE_UNITS + TILE_UNITS / 2)

#endif

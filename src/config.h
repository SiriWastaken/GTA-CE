#ifndef CONFIG_H
#define CONFIG_H

/* World positions are in 1/256 pixel. */
#define UNITS_PER_PIXEL 256

#define TILE_SIZE 16
#define MAP_WIDTH 32
#define MAP_HEIGHT 32
#define MAP_WIDTH_PIXELS (MAP_WIDTH * TILE_SIZE)
#define MAP_HEIGHT_PIXELS (MAP_HEIGHT * TILE_SIZE)

#endif

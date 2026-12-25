#include "spawn.h"

#include <stdlib.h>

#include "config.h"

/* In tiles from the middle of the screen. Half a screen is 10 by 7 tiles; the
 * rest is room for half a car and for the middle not being on a tile corner. */
#define SEEN_X 12
#define SEEN_Y 9
#define RANGE 15

/* Chunks are certain to be loaded up to 256 pixels from the player. */
#define TOO_FAR (256 * UNITS_PER_PIXEL)

static uint16_t seed;
static int center_x, center_y;
static bool on_screen_allowed;

void spawn_init(void)
{
    seed = 0xACE1;
    on_screen_allowed = false;
}

/* The camera stops at the edge of the world, so the middle does too. */
static int clamp(int position, int margin)
{
    if (position < margin) {
        return margin;
    }
    int end = WORLD_PIXELS * UNITS_PER_PIXEL - margin;
    return position > end ? end : position;
}

void spawn_set_center(int x, int y)
{
    center_x = clamp(x, 160 * UNITS_PER_PIXEL);
    center_y = clamp(y, 112 * UNITS_PER_PIXEL);
}

/* xorshift with a period of 65535 */
uint8_t spawn_random(void)
{
    seed ^= seed << 7;
    seed ^= seed >> 9;
    seed ^= seed << 8;
    return seed;
}

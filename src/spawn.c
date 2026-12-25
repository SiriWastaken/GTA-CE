#include "spawn.h"

#include <stdlib.h>

#include "config.h"

/* In tiles from the middle of the screen. Half a screen is 10 by 7 tiles; the
 * rest is room for half a car and for the middle not being on a tile corner. */
#define SEEN_X 12
#define SEEN_Y 9
#define RANGE 14

/* Chunks are only certain to be loaded up to 256 pixels from the player, and
 * things still move after this is checked. */
#define TOO_FAR (248 * UNITS_PER_PIXEL)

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

void spawn_allow_on_screen(bool allowed)
{
    on_screen_allowed = allowed;
}

bool spawn_pick(int *x, int *y)
{
    int8_t dx = spawn_random() % (2 * RANGE + 1) - RANGE;
    int8_t dy = spawn_random() % (2 * RANGE + 1) - RANGE;

    if (!on_screen_allowed && abs(dx) < SEEN_X && abs(dy) < SEEN_Y) {
        return false;
    }
    *x = ((center_x + dx * TILE_UNITS) & -TILE_UNITS) + TILE_UNITS / 2;
    *y = ((center_y + dy * TILE_UNITS) & -TILE_UNITS) + TILE_UNITS / 2;
    return true;
}

/* One unsigned test per axis is faster than two. */
static inline bool within(int x, int y, int limit_x, int limit_y)
{
    return (unsigned)(x - center_x + limit_x) < (unsigned)limit_x * 2 &&
           (unsigned)(y - center_y + limit_y) < (unsigned)limit_y * 2;
}

bool spawn_too_far(int x, int y)
{
    return !within(x, y, TOO_FAR, TOO_FAR);
}

bool spawn_on_screen(int x, int y)
{
    return within(x, y, SEEN_X * TILE_UNITS, SEEN_Y * TILE_UNITS);
}

#include "player.h"

#include "config.h"
#include "world.h"

#define SPAWN_X ((10 * TILE_SIZE + TILE_SIZE / 2) * UNITS_PER_PIXEL)
#define SPAWN_Y ((14 * TILE_SIZE + TILE_SIZE / 2) * UNITS_PER_PIXEL)
#define HALF_SIZE 5 /* pixels */

/* 1/256 pixel per step. The diagonal one is WALK / sqrt(2). */
#define WALK 512
#define WALK_DIAGONAL 362

static player_t player;

const player_t *player_get(void)
{
    return &player;
}

void player_init(void)
{
    player = (player_t){ .x = SPAWN_X, .y = SPAWN_Y, .heading = 4 };
}

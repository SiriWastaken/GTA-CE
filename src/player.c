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

static bool blocked(int x, int y)
{
    return world_blocked(x / UNITS_PER_PIXEL, y / UNITS_PER_PIXEL, HALF_SIZE);
}

void player_step(int dx, int dy)
{
    static const uint8_t headings[3][3] = { { 7, 0, 1 }, { 6, 0, 2 }, { 5, 4, 3 } };

    if (!dx && !dy) {
        player.stride = 0;
        return;
    }
    player.heading = headings[dy + 1][dx + 1];
    player.stride++;

    /* One axis at a time, so walking into a wall at an angle slides along it. */
    int speed = dx && dy ? WALK_DIAGONAL : WALK;
    int x = player.x + dx * speed;
    int y = player.y + dy * speed;
    if (!blocked(x, player.y)) {
        player.x = x;
    }
    if (!blocked(player.x, y)) {
        player.y = y;
    }
}

uint8_t player_frame(void)
{
    static const uint8_t frames[4] = { 1, 0, 2, 0 };

    return player.stride ? frames[player.stride / 4 % 4] : 0;
}

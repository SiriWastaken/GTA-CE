#include "player.h"

#include <stdlib.h>

#include "angle.h"
#include "config.h"
#include "vehicle.h"
#include "world.h"

/* On the pavement between downtown, a park and a car park */
#define SPAWN_X TILE_CENTER(104)
#define SPAWN_Y TILE_CENTER(120)
#define HALF_SIZE 5 /* pixels */

/* 1/256 pixel per step. The diagonal one is WALK / sqrt(2). */
#define WALK 512
#define WALK_DIAGONAL 362

#define REACH 24        /* pixels to the centre of a car you can get into */
#define CAR_RADIUS 11   /* pixels; how close you can walk to a car's centre */
#define EXIT_SPEED 256  /* fastest you can get out at */

static player_t player;

const player_t *player_get(void)
{
    return &player;
}

void player_init(void)
{
    player = (player_t){
        .x = SPAWN_X, .y = SPAWN_Y, .heading = 4, .vehicle = VEHICLE_NONE,
    };
}

uint8_t walk_frame(uint8_t stride)
{
    static const uint8_t frames[4] = { 1, 0, 2, 0 };

    return stride ? frames[stride / 4 % 4] : 0;
}

static bool blocked(int x, int y)
{
    if (world_blocked(x / UNITS_PER_PIXEL, y / UNITS_PER_PIXEL, HALF_SIZE)) {
        return true;
    }
    uint8_t car = vehicle_near(x, y, CAR_RADIUS, VEHICLE_NONE);
    if (car == VEHICLE_NONE) {
        return false;
    }
    /* Moving away from a car is always allowed, or it could trap you. */
    const vehicle_t *v = vehicle_get(car);
    return abs(v->x - x) + abs(v->y - y) < abs(v->x - player.x) + abs(v->y - player.y);
}

#include "traffic.h"

#include "config.h"
#include "spawn.h"
#include "vehicle.h"
#include "world.h"

#define MAX_PARKED 5
#define ROOM 40 /* pixels kept free around a new car */

static uint8_t count(driver_t driver)
{
    uint8_t n = 0;
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        n += vehicle_get(i)->driver == driver;
    }
    return n;
}

static void try_spawn(void)
{
    int x, y;
    if (!spawn_pick(&x, &y)) {
        return;
    }
    int px = x / UNITS_PER_PIXEL, py = y / UNITS_PER_PIXEL;
    uint8_t tile = world_tile_at(px, py);

    if (tile == TILE_PARKING && count(DRIVER_NONE) < MAX_PARKED) {
        /* A parking space is two tiles long. Park in the middle of it. */
        y += world_tile_at(px, py + TILE_SIZE) == TILE_PARKING ? TILE_UNITS / 2 : -TILE_UNITS / 2;
        if (vehicle_near(x, y, 15, VEHICLE_NONE) == VEHICLE_NONE) {
            vehicle_spawn(x, y, spawn_random() & 128, spawn_random() % VEHICLE_KINDS, DRIVER_NONE);
        }
    }
}

void traffic_init(void)
{
    spawn_allow_on_screen(true);
    for (uint8_t i = 0; i < 200; i++) {
        try_spawn();
    }
    spawn_allow_on_screen(false);
}

void traffic_step(void)
{
    for (uint8_t i = 0; i < VEHICLE_COUNT; i++) {
        vehicle_t *v = vehicle_get(i);
        if (v->driver != DRIVER_FREE && v->driver != DRIVER_PLAYER && spawn_too_far(v->x, v->y)) {
            v->driver = DRIVER_FREE;
        }
    }
    try_spawn();
}

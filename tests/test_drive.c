/* Host test for the car physics and for getting in and out. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "../src/angle.h"
#include "../src/config.h"
#include "../src/player.h"
#include "../src/storage.h"
#include "../src/vehicle.h"
#include "../src/world.h"

static vehicle_t *me(void) { return vehicle_get(player_get()->vehicle); }

static void step(int dx, int dy, bool use)
{
    player_step(&(controls_t){ .dx = dx, .dy = dy, .use = use });
    vehicle_step_empty();
    world_center(player_get()->x, player_get()->y);
}

/* The centre of each half of the car must never be inside something solid. */
static void check_outside_walls(void)
{
    const vehicle_t *v = me();
    int ox = angle_x(v->angle) * 5 / 128, oy = angle_y(v->angle) * 5 / 128;
    int x = v->x / 256, y = v->y / 256;
    assert(!world_blocked(x + ox, y + oy, 6));
    assert(!world_blocked(x - ox, y - oy, 6));
}

/* Puts the player in a new car on the road left of the start, heading up. */
static void start(vehicle_kind_t kind)
{
    world_init();
    vehicle_init();
    player_init();
    world_center(player_get()->x, player_get()->y);
    vehicle_spawn(TILE_CENTER(103), TILE_CENTER(120), 0, kind, DRIVER_NONE);
    step(0, 0, true);
    assert(player_get()->vehicle != VEHICLE_NONE && me()->driver == DRIVER_PLAYER);
}

static void test_speed(void)
{
    int top[VEHICLE_KINDS];

    for (int kind = 0; kind < VEHICLE_KINDS; kind++) {
        start(kind);
        for (int i = 0; i < 60; i++) {
            step(0, -1, false);
        }
        top[kind] = -me()->vy;
        assert(me()->vx == 0 && me()->x == TILE_CENTER(103));
        for (int i = 0; i < 300; i++) {
            step(0, 0, false);
        }
        assert(me()->vx == 0 && me()->vy == 0 && me()->speed == 0);
    }
    assert(top[SPORTS] > top[SEDAN] && top[SEDAN] > top[TAXI]);
}

int main(void)
{
    assert(storage_open());
    test_speed();
    puts("drive ok");
    return 0;
}

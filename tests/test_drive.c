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

static void test_grip(void)
{
    /* At speed in a corner, the sports car slides and the taxi does not. */
    int slip[VEHICLE_KINDS];

    for (int kind = 0; kind < VEHICLE_KINDS; kind++) {
        start(kind);
        me()->speed = 800;
        me()->vy = -800;
        for (int i = 0; i < 4; i++) {
            step(1, 0, false);
        }
        slip[kind] = abs(me()->speed * angle_x(me()->angle) / 128 - me()->vx);
    }
    assert(slip[SPORTS] > slip[SEDAN] && slip[SEDAN] > slip[TAXI]);
}

/* Mashes the keys. In runs the same direction is held so the car gets fast. */
static void test_random_driving(void)
{
    srand(3);
    for (int kind = 0; kind < VEHICLE_KINDS; kind++) {
        start(kind);
        for (int i = 0; i < 4000; i++) {
            int dx = rand() % 3 - 1, dy = rand() % 5 ? -1 : 1;
            for (int hold = rand() % 40; hold; hold--) {
                int x = me()->x, y = me()->y;
                step(dx, dy, false);
                check_outside_walls();
                assert(abs(me()->x - x) < 10 * 256 && abs(me()->y - y) < 10 * 256);
            }
        }
    }
}

static void test_crash(void)
{
    start(SEDAN);
    uint8_t other = vehicle_spawn(TILE_CENTER(103), TILE_CENTER(116), 0, TAXI, DRIVER_TRAFFIC);
    int y = vehicle_get(other)->y;
    for (int i = 0; i < 90; i++) {
        step(0, -1, false);
        assert(vehicle_near(me()->x, me()->y, 14, player_get()->vehicle) == VEHICLE_NONE);
    }
    assert(vehicle_get(other)->driver == DRIVER_NONE);
    assert(vehicle_get(other)->y < y - 5 * 256);
}

static void test_get_out(void)
{
    start(SEDAN);
    uint8_t car = player_get()->vehicle;
    me()->speed = 900;
    step(0, 0, true);
    assert(player_get()->vehicle == car); /* too fast */
    me()->speed = me()->vy = 0;
    step(0, 0, true);
    assert(player_get()->vehicle == VEHICLE_NONE);
    assert(vehicle_get(car)->driver == DRIVER_NONE);
    assert(!world_blocked(player_get()->x / 256, player_get()->y / 256, 5));
    step(0, 0, true);
    assert(player_get()->vehicle == car);
}

int main(void)
{
    assert(storage_open());
    test_speed();
    test_grip();
    test_random_driving();
    test_crash();
    test_get_out();
    puts("drive ok");
    return 0;
}

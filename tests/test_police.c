/* Host test that the police come, arrest and shoot. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "../src/angle.h"
#include "../src/config.h"
#include "../src/game.h"
#include "../src/npc.h"
#include "../src/player.h"
#include "../src/spawn.h"
#include "../src/storage.h"
#include "../src/vehicle.h"
#include "../src/wanted.h"
#include "../src/world.h"

static const controls_t still;

static int count_cars(driver_t driver)
{
    int n = 0;
    for (int i = 0; i < VEHICLE_COUNT; i++) {
        n += vehicle_get(i)->driver == driver;
    }
    return n;
}

static void test_angles(void)
{
    for (int i = 0; i < 256; i++) {
        int8_t off = angle_to(angle_x(i) * 3, angle_y(i) * 3) - i;
        assert(abs(off) <= 1);
    }
}

static void test_levels(void)
{
    wanted_clear();
    assert(wanted_level() == 0);
    for (int i = 0; i < 100; i++) {
        wanted_crime(HEAT_KILL);
    }
    assert(wanted_level() == WANTED_MAX);
    for (int i = 0; i < 10000; i++) {
        wanted_step(true);
    }
    assert(wanted_level() == WANTED_MAX);
    int steps = 0;
    for (; wanted_level(); steps++) {
        wanted_step(false);
    }
    assert(steps == WANTED_MAX * 450);
}

/* Steps until the player loses their freedom or their life. */
static game_state_t wait_for_end(int level, int *steps)
{
    for (*steps = 0; *steps < 30 * 120; ++*steps) {
        wanted_raise(level);
        game_step(&still);
        if (game_state() != GAME_PLAY) {
            return game_state();
        }
    }
    return GAME_PLAY;
}

static void test_standing_still(void)
{
    for (int level = 1; level <= WANTED_MAX; level++) {
        int steps;
        game_init();
        for (int i = 0; i < level * 50; i++) {
            game_step(&still);
        }
        game_state_t end = wait_for_end(level, &steps);
        printf("  level %d: %s after %d seconds\n", level, end == GAME_BUSTED ? "busted" : "wasted",
               steps / 30);
        assert(end == GAME_BUSTED || (end == GAME_WASTED && level > 1));

        /* Back on the street, free and healthy */
        for (int i = 0; i < 100; i++) {
            game_step(&still);
        }
        assert(game_state() == GAME_PLAY && !wanted_level());
        assert(player_get()->health == HEALTH_MAX);
        assert(!world_blocked(player_get()->x / 256, player_get()->y / 256, 5));
    }
}

static void test_in_car(void)
{
    int steps;
    game_init();
    uint8_t car = vehicle_spawn(player_get()->x, player_get()->y, 0, SEDAN, DRIVER_NONE);
    assert(car != VEHICLE_NONE);
    game_step(&(controls_t){ .use = true });
    assert(player_get()->vehicle != VEHICLE_NONE);
    assert(wait_for_end(1, &steps) == GAME_BUSTED);
}

/* Even with every slot taken by ordinary cars, a police car has to turn up. */
static void test_full_streets(void)
{
    for (int seed = 0; seed < 20; seed++) {
        game_init();
        for (int i = 0; i < seed * 7; i++) {
            game_step(&still);
        }
        for (int i = 0; vehicle_free_slots(); i++) {
            vehicle_spawn(player_get()->x + (200 + i) * 256, player_get()->y, 0, VAN, DRIVER_NONE);
        }
        wanted_raise(2);
        int steps = 0;
        while (!count_cars(DRIVER_POLICE)) {
            for (int i = 0; i < NPC_COUNT; i++) { /* or they arrest us first */
                if (npc_get(i)->look == LOOK_POLICE) {
                    npc_get(i)->state = NPC_FREE;
                }
            }
            game_step(&still);
            assert(++steps < 600);
        }
    }
}

int main(void)
{
    assert(storage_open());
    test_angles();
    test_levels();
    test_standing_still();
    test_in_car();
    test_full_streets();
    puts("police ok");
    return 0;
}

/* Host test that plays the whole game with random keys and checks the city's
 * people and traffic after every step. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "../src/config.h"
#include "../src/game.h"
#include "../src/npc.h"
#include "../src/player.h"
#include "../src/sprites.h"
#include "../src/storage.h"
#include "../src/vehicle.h"
#include "../src/world.h"

static int stolen, thrown_out, rides, fleeing, down, driving, turns, most_people;

/* After taking a car from traffic, its driver has to be running next to it. */
static void check_stolen(void)
{
    const player_t *player = player_get();

    stolen++;
    for (int i = 0; i < NPC_COUNT; i++) {
        const npc_t *n = npc_get(i);
        if (n->state == NPC_FLEE && abs(n->x - player->x) < 40 * 256 &&
            abs(n->y - player->y) < 40 * 256) {
            thrown_out++;
            return;
        }
    }
}

static void check_people(void)
{
    int people = 0;

    for (int i = 0; i < NPC_COUNT; i++) {
        const npc_t *n = npc_get(i);
        if (n->state == NPC_FREE) {
            continue;
        }
        people++;
        fleeing += n->state == NPC_FLEE;
        down += n->state == NPC_DOWN;
        /* Always on the line between two tile centres, and never in a wall. */
        assert(n->x % 4096 == 2048 || n->y % 4096 == 2048);
        assert(!tile_solid(world_tile_at(n->x / 256, n->y / 256)));
    }
    if (people > most_people) {
        most_people = people;
    }
}

static void check_traffic(void)
{
    static int lane[VEHICLE_COUNT];

    for (int i = 0; i < VEHICLE_COUNT; i++) {
        const vehicle_t *v = vehicle_get(i);
        if (v->driver != DRIVER_TRAFFIC) {
            lane[i] = -1;
            continue;
        }
        driving++;
        turns += lane[i] >= 0 && lane[i] != v->lane;
        lane[i] = v->lane;
        /* On the road, and never on the wrong side of it. */
        uint8_t tile = world_tile_at(v->x / 256, v->y / 256);
        assert(tile >= TILE_JUNCTION && tile <= TILE_CROSSING_H);
        if (tile >= TILE_ROAD_UP && tile <= TILE_ROAD_LEFT) {
            assert(v->lane == tile - TILE_ROAD_UP);
        }
    }
}

int main(void)
{
    assert(storage_open());
    /* The last sprite made. It would be the red one if the pool was full. */
    sprites_init();
    assert(sprite_person_down(NPC_LOOKS) != sprite_person_down(0));
    srand(7);
    for (int game = 0; game < 20; game++) {
        game_init();
        for (int i = 0; i < 300; i++) {
            controls_t controls = { .dx = rand() % 3 - 1, .dy = rand() % 4 ? -1 : 1 };
            controls.use = rand() % 3 == 0;
            controls.punch = rand() % 3 == 0;
            for (int hold = rand() % 80; hold; hold--) {
                bool walking = player_get()->vehicle == VEHICLE_NONE;
                uint8_t drivers[VEHICLE_COUNT];
                for (int v = 0; v < VEHICLE_COUNT; v++) {
                    drivers[v] = vehicle_get(v)->driver;
                }
                game_step(&controls);
                uint8_t car = player_get()->vehicle;
                if (walking && car != VEHICLE_NONE && drivers[car] == DRIVER_TRAFFIC) {
                    check_stolen();
                }
                controls.use = controls.punch = false;
                rides += player_get()->vehicle != VEHICLE_NONE;
                check_people();
                check_traffic();
            }
        }
    }
    printf("%d cars stolen, %d drivers thrown out\n", stolen, thrown_out);
    printf("city ok: %d ride steps, %d fleeing, %d down, %d driving, %d turns, %d people\n",
           rides, fleeing, down, driving, turns, most_people);
    assert(stolen > 10 && thrown_out == stolen);
    assert(rides && fleeing && down && driving && turns && most_people > 10);
    return 0;
}

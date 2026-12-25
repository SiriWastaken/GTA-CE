/* Host test that plays every mission to the end, with some teleporting. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/config.h"
#include "../src/game.h"
#include "../src/message.h"
#include "../src/mission.h"
#include "../src/npc.h"
#include "../src/player.h"
#include "../src/shops.h"
#include "../src/shots.h"
#include "../src/spawn.h"
#include "../src/storage.h"
#include "../src/vehicle.h"
#include "../src/wanted.h"
#include "../src/world.h"
#include "../src/gfx/places.h"

static const controls_t still;

static void teleport(int x, int y)
{
    player_t *player = player_get();
    player->x = x;
    player->y = y;
    if (player->vehicle != VEHICLE_NONE) {
        vehicle_t *v = vehicle_get(player->vehicle);
        v->x = x;
        v->y = y;
        v->vx = v->vy = v->speed = 0;
    }
    world_center(x, y);
    spawn_set_center(x, y);
}

static void step(const controls_t *controls)
{
    player_get()->health = HEALTH_MAX;
    game_step(controls);
    const char *text = message_get();
    assert(!text || strlen(text) <= 40); /* fits on the screen */
}

/* Does whatever the running mission could want. */
static void help(void)
{
    int x, y;

    wanted_clear();
    player_get()->kills++;
    if (!mission_goal(&x, &y)) {
        step(&still);
        return;
    }
    if (mission_seconds()) {
        int distance = (abs(x - player_get()->x) + abs(y - player_get()->y)) / 256;
        /* A sedan does 117 pixels a second on a free road. */
        assert(distance <= mission_seconds() * 60);
    }
    for (int i = 0; i < NPC_COUNT; i++) {
        npc_t *n = npc_get(i);
        if (n->state != NPC_FREE && n->special) {
            teleport(n->x, n->y);
            npc_hit(n->x, n->y, 5, true);
            step(&still);
            return;
        }
    }
    for (int i = 0; i < VEHICLE_COUNT; i++) {
        vehicle_t *v = vehicle_get(i);
        if (v->driver == DRIVER_NONE && v->special && player_get()->vehicle != VEHICLE_NONE) {
            v->damage = BROKEN; /* it was not the last one to get into */
            teleport(v->x + 60 * 256, v->y);
            for (int wait = 0; wait < 100; wait++) {
                step(&still);
            }
            return;
        }
        if (v->driver == DRIVER_NONE && v->special) {
            /* Get in. If that was not it, the car has to go. */
            teleport(v->x, v->y);
            step(&(controls_t){ .use = true });
            assert(player_get()->vehicle == i);
            step(&still);
            int new_x, new_y;
            if (mission_goal(&new_x, &new_y) && abs(new_x - v->x) < 256 && abs(new_y - v->y) < 256) {
                v->driver = DRIVER_NONE;
                player_get()->vehicle = VEHICLE_NONE;
                v->damage = BROKEN;
                teleport(v->x + 60 * 256, v->y);
                for (int wait = 0; wait < 100; wait++) {
                    step(&still);
                }
            }
            return;
        }
    }
    teleport(x, y);
    step(&still);
}

static void start(int mission)
{
    game_init();
    mission_init(((1u << MISSION_COUNT) - 1) & ~(1u << mission));
    teleport(TILE_CENTER(places[FIRST_PHONE + mission].x), TILE_CENTER(places[FIRST_PHONE + mission].y));
    step(&still);
    assert(mission_running());
}

static void test_all(void)
{
    for (int mission = 0; mission < MISSION_COUNT; mission++) {
        start(mission);
        unsigned money = player_get()->money;
        for (int i = 0; mission_running(); i++) {
            help();
            assert(i < 300);
        }
        assert(mission_done() & 1u << mission);
        assert(player_get()->money >= money + 3000 && player_get()->multiplier == 2);
        for (int i = 0; i < NPC_COUNT; i++) {
            assert(npc_get(i)->state == NPC_FREE || !npc_get(i)->special);
        }
        for (int i = 0; i < VEHICLE_COUNT; i++) {
            assert(vehicle_get(i)->driver == DRIVER_FREE || !vehicle_get(i)->special);
        }
    }
}

static void test_failing(void)
{
    for (int mission = 0; mission < MISSION_COUNT; mission++) {
        start(mission);
        for (int i = 0; i < 5; i++) {
            step(&still);
        }
        player_get()->health = 0;
        game_step(&still);
        assert(game_state() == GAME_WASTED && !mission_running());
        assert(!(mission_done() & 1u << mission) && player_get()->lives == LIVES_START - 1);
    }

    /* Out of time */
    start(5);
    teleport(TILE_CENTER(104), TILE_CENTER(120));
    int seconds = mission_seconds();
    assert(seconds);
    for (int i = 0; i < seconds * 30; i++) {
        wanted_clear();
        step(&still);
    }
    assert(!mission_running());
}

static void test_frenzy_and_goal(void)
{
    game_init();
    assert(mission_start_frenzy() && !mission_start_frenzy());
    assert(player_get()->ammo[UZI] == 200);
    player_get()->kills += 12;
    step(&still);
    assert(!mission_running() && player_get()->money == 5000);
    player_get()->money = CITY_GOAL;
    step(&still);
    assert(mission_done() & CITY_WON);
}

/* Parks a car on a pad. */
static void park(int place)
{
    game_init();
    teleport(TILE_CENTER(places[place].x), TILE_CENTER(places[place].y));
    vehicle_spawn(player_get()->x, player_get()->y, 0, SPORTS, DRIVER_NONE);
    player_get()->money = 1000;
}

static void test_shops(void)
{
    const controls_t use = { .use = true };

    for (int i = 0; i < SPRAYS; i++) {
        park(FIRST_SPRAY + i);
        wanted_raise(3);
        step(&use);
        assert(!wanted_level() && player_get()->money == 1000 - SPRAY_PRICE);
    }
    for (int i = 0; i < SELLS; i++) {
        park(FIRST_SELL + i);
        step(&use);
        assert(player_get()->vehicle == VEHICLE_NONE && player_get()->money == 2000);
    }
    for (int i = 0; i < BOMBS; i++) {
        park(FIRST_BOMB + i);
        step(&use);
        vehicle_t *v = vehicle_get(player_get()->vehicle);
        assert(v->bomb && player_get()->money == 1000 - BOMB_PRICE);
        step(&(controls_t){ .fire = true });
        assert(v->fuse && !v->bomb);
        for (int wait = 0; wait < 150 && game_state() == GAME_PLAY; wait++) {
            step(&still);
        }
        assert(game_state() == GAME_WASTED);
    }
}

/* Every crate can be reached and does something. */
static void test_crates(void)
{
    for (int i = 0; i < CRATES; i++) {
        game_init();
        player_get()->health = 50;
        wanted_raise(1);
        teleport(TILE_CENTER(crate_places[i].x), TILE_CENTER(crate_places[i].y));
        assert(!world_blocked(player_get()->x / 256, player_get()->y / 256, 5));
        game_step(&still);
        const player_t *p = player_get();
        switch (crate_places[i].kind) {
            case CRATE_PISTOL: assert(p->ammo[PISTOL] && p->weapon == PISTOL); break;
            case CRATE_UZI: assert(p->ammo[UZI]); break;
            case CRATE_ROCKET: assert(p->ammo[ROCKET]); break;
            case CRATE_FLAME: assert(p->ammo[FLAME]); break;
            case CRATE_ARMOUR: assert(p->armour == ARMOUR_MAX); break;
            case CRATE_HEALTH: assert(p->health == HEALTH_MAX); break;
            case CRATE_BRIBE: assert(!wanted_level()); break;
            case CRATE_LIFE: assert(p->lives == LIVES_START + 1); break;
            case CRATE_FRENZY: assert(mission_running()); break;
        }
    }
}

int main(void)
{
    assert(storage_open());
    test_all();
    test_failing();
    test_frenzy_and_goal();
    test_shops();
    test_crates();
    puts("mission ok");
    return 0;
}

#include "game.h"

#include <stdlib.h>

#include "config.h"
#include "crates.h"
#include "gfx/places.h"
#include "message.h"
#include "mission.h"
#include "npc.h"
#include "player.h"
#include "police.h"
#include "shops.h"
#include "shots.h"
#include "spawn.h"
#include "traffic.h"
#include "vehicle.h"
#include "wanted.h"
#include "world.h"

#define END_STEPS 90 /* how long WASTED and BUSTED stay on screen */

static game_state_t state;
static uint8_t state_left;

static void follow_player(void)
{
    const player_t *player = player_get();

    world_center(player->x, player->y);
    spawn_set_center(player->x, player->y);
}

/* Empties the streets and fills them again around the player. */
static void populate(void)
{
    vehicle_init();
    shots_init();
    police_init();
    follow_player();
    traffic_init();
    npc_init();
}

void game_init(void)
{
    state = GAME_PLAY;
    world_init();
    spawn_init();
    wanted_clear();
    crates_init();
    mission_init(0);
    player_init();
    populate();
}

game_state_t game_state(void)
{
    return state;
}

static const place_t *nearest(uint8_t first, uint8_t count)
{
    const player_t *player = player_get();
    int best = 0x7FFFFF;
    const place_t *found = NULL;

    for (uint8_t i = first; i < first + count; i++) {
        int distance = abs(TILE_CENTER(places[i].x) - player->x) / UNITS_PER_PIXEL +
                       abs(TILE_CENTER(places[i].y) - player->y) / UNITS_PER_PIXEL;
        if (distance < best) {
            best = distance;
            found = &places[i];
        }
    }
    return found;
}

static void end_life(game_state_t how)
{
    player_t *player = player_get();

    state = how;
    state_left = END_STEPS;
    mission_fail();
    if (how == GAME_WASTED) {
        player->lives--;
    } else if (player->multiplier > 1) {
        player->multiplier /= 2;
    }
}

static void next_life(void)
{
    if (!player_get()->lives) {
        state = GAME_OVER;
        return;
    }
    const place_t *place = state == GAME_WASTED ? nearest(FIRST_HOSPITAL, HOSPITALS)
                                                : nearest(FIRST_POLICE, POLICES);
    state = GAME_PLAY;
    wanted_clear();
    player_place(place->x, place->y);
    populate();
}

void game_step(const controls_t *controls)
{
    if (state == GAME_OVER) {
        return;
    }
    if (state == GAME_PLAY) {
        player_step(controls);
        follow_player();
    }
    vehicle_step_empty();
    traffic_step();
    npc_step();
    shots_step();
    message_step();
    if (state != GAME_PLAY) {
        if (!--state_left) {
            next_life();
        }
        return;
    }
    police_step();
    shops_step();
    crates_step();
    mission_step();
    if (!player_get()->health) {
        end_life(GAME_WASTED);
    } else if (police_arrested()) {
        end_life(GAME_BUSTED);
    }
}

#include "game.h"

#include "npc.h"
#include "player.h"
#include "spawn.h"
#include "traffic.h"
#include "vehicle.h"
#include "world.h"

static void follow_player(void)
{
    const player_t *player = player_get();

    world_center(player->x, player->y);
    spawn_set_center(player->x, player->y);
}

void game_init(void)
{
    world_init();
    spawn_init();
    vehicle_init();
    player_init();
    follow_player();
    traffic_init();
    npc_init();
}

void game_step(const controls_t *controls)
{
    player_step(controls);
    follow_player();
    vehicle_step_empty();
    traffic_step();
    npc_step();
}

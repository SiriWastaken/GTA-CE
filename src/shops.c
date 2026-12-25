#include "shops.h"

#include <stdlib.h>

#include "config.h"
#include "message.h"
#include "player.h"
#include "vehicle.h"
#include "wanted.h"
#include "world.h"

#define PARKED_SPEED 60

static bool pay(unsigned price)
{
    player_t *player = player_get();
    if (player->money < price) {
        message_show("NOT ENOUGH MONEY");
        return false;
    }
    player->money -= price;
    return true;
}

static void sell(vehicle_t *v)
{
    static const uint8_t hundreds[VEHICLE_KINDS] = {
        [SEDAN] = 3, [SPORTS] = 10, [TAXI] = 2, [POLICE] = 6, [VAN] = 4,
    };

    if (v->special) {
        return;
    }
    /* A wreck sells for less. */
    player_reward(hundreds[v->kind] * (unsigned)(BROKEN - v->damage));
    v->driver = DRIVER_FREE;
    player_get()->vehicle = VEHICLE_NONE;
    message_show("CAR SOLD");
}

void shops_step(void)
{
    const player_t *player = player_get();
    if (player->vehicle == VEHICLE_NONE) {
        return;
    }
    vehicle_t *v = vehicle_get(player->vehicle);
    if (abs(v->speed) > PARKED_SPEED || v->damage >= BROKEN) {
        return;
    }
    switch (world_tile_at(v->x / UNITS_PER_PIXEL, v->y / UNITS_PER_PIXEL)) {
        case TILE_SPRAY_SHOP:
            if ((wanted_level() || v->damage) && pay(SPRAY_PRICE)) {
                wanted_clear();
                v->damage = 0;
                message_show("FIXED AND RESPRAYED. NOBODY KNOWS YOU");
            }
            break;
        case TILE_BOMB_SHOP:
            if (!v->bomb && !v->fuse && pay(BOMB_PRICE)) {
                v->bomb = true;
                message_show("BOMB FITTED. ALPHA ARMS IT");
            }
            break;
        case TILE_SELL_SHOP:
            sell(v);
            break;
    }
}

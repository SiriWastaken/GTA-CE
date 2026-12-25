#include "npc.h"

#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "spawn.h"
#include "vehicle.h"
#include "world.h"

#define WALK 256 /* 1/256 pixel per step; TILE_UNITS must be a multiple */
#define FLEE_STEPS 75
#define DOWN_STEPS 120

static npc_t npcs[NPC_COUNT];
static uint8_t turn; /* counts steps, to spread work over several of them */

const npc_t *npc_get(uint8_t index)
{
    return &npcs[index];
}

static bool within(const npc_t *n, int x, int y, uint8_t range)
{
    int limit = range * UNITS_PER_PIXEL;
    return abs(n->x - x) < limit && abs(n->y - y) < limit;
}

bool npc_near(int x, int y, uint8_t range)
{
    for (uint8_t i = 0; i < NPC_COUNT; i++) {
        if (npcs[i].state != NPC_FREE && within(&npcs[i], x, y, range)) {
            return true;
        }
    }
    return false;
}

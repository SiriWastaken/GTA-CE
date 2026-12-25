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

static void flee(npc_t *n, int x, int y)
{
    int dx = n->x - x, dy = n->y - y;

    n->state = NPC_FLEE;
    n->timer = FLEE_STEPS;
    if (abs(dx) > abs(dy)) {
        n->direction = dx > 0 ? 1 : 3;
    } else {
        n->direction = dy > 0 ? 2 : 0;
    }
}

void npc_scare(int x, int y, uint8_t range)
{
    for (uint8_t i = 0; i < NPC_COUNT; i++) {
        npc_t *n = &npcs[i];
        if ((n->state == NPC_WALK || n->state == NPC_WAIT) && within(n, x, y, range)) {
            flee(n, x, y);
        }
    }
}

uint8_t npc_knock(int x, int y, uint8_t range)
{
    uint8_t hit = 0;

    for (uint8_t i = 0; i < NPC_COUNT; i++) {
        npc_t *n = &npcs[i];
        if (n->state != NPC_FREE && n->state != NPC_DOWN && within(n, x, y, range)) {
            n->state = NPC_DOWN;
            n->timer = DOWN_STEPS;
            hit++;
        }
    }
    return hit;
}
